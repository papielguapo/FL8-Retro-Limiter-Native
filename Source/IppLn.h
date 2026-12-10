#pragma once
#include <immintrin.h>
#include <cstdint>
#include <cstring>
#include <algorithm>
// Reconstructed SSE2 CPU4 path of FL8 dsp_ipp ippsLn_32f_I.
// Evaluation order, including paired reciprocal in the >=32-sample kernel,
// is part of the numeric behavior. Call once on the selected block.
namespace fl8native {
namespace ippLnDetail {
inline __m128 constant(uint32_t bits){return _mm_castsi128_ps(_mm_set1_epi32(int(bits)));}
struct Reduced{__m128 mantissa;__m128i exponent;};
inline Reduced reduce(__m128 x){
 auto mantissa=_mm_and_si128(_mm_castps_si128(x),_mm_set1_epi32(0x007fffff));
 auto exponent=_mm_sub_epi32(_mm_and_si128(_mm_castps_si128(x),_mm_set1_epi32(int(0xff800000u))),_mm_set1_epi32(0x3f000000));
 auto mask=_mm_cmpgt_epi32(_mm_set1_epi32(0x003504f2),mantissa);
 exponent=_mm_add_epi32(_mm_srai_epi32(exponent,23),mask);
 auto base=_mm_add_epi32(_mm_and_si128(mask,_mm_set1_epi32(0x00800000)),_mm_set1_epi32(0x3f000000));
 return {_mm_castsi128_ps(_mm_or_si128(mantissa,base)),exponent};
}
inline __m128 finish(__m128 z,__m128i exponent){
 const __m128 square=_mm_mul_ps(z,z);
 __m128 p=_mm_mul_ps(constant(0x3e7353da),square);
 p=_mm_add_ps(p,constant(0x3e920cca));
 p=_mm_add_ps(_mm_mul_ps(p,square),constant(0x3ecccd95));
 p=_mm_add_ps(_mm_mul_ps(p,square),constant(0x3f2aaaaa));
 p=_mm_add_ps(_mm_mul_ps(p,square),constant(0x40000000));
 p=_mm_mul_ps(p,z);
 return _mm_add_ps(p,_mm_mul_ps(_mm_cvtepi32_ps(exponent),constant(0x3f317218)));
}
inline void single4(float*data,int count){
 alignas(16)float input[4];for(int i=0;i<4;i++)input[i]=data[i%count];
 auto reduced=reduce(_mm_load_ps(input));auto one=constant(0x3f800000);
 auto z=_mm_div_ps(_mm_sub_ps(reduced.mantissa,one),_mm_add_ps(reduced.mantissa,one));
 alignas(16)float result[4];_mm_store_ps(result,finish(z,reduced.exponent));for(int i=0;i<count;i++)data[i]=result[i];
}
inline void paired8(float*data){
 auto a=reduce(_mm_loadu_ps(data)),b=reduce(_mm_loadu_ps(data+4));auto one=constant(0x3f800000);
 auto denominatorA=_mm_add_ps(a.mantissa,one),denominatorB=_mm_add_ps(b.mantissa,one);
 auto numeratorA=_mm_sub_ps(a.mantissa,one),numeratorB=_mm_sub_ps(b.mantissa,one);
 numeratorB=_mm_mul_ps(numeratorB,denominatorA);
 denominatorA=_mm_mul_ps(denominatorA,denominatorB);
 numeratorA=_mm_mul_ps(numeratorA,denominatorB);
 auto reciprocal=_mm_div_ps(one,denominatorA);
 auto zA=_mm_mul_ps(numeratorA,reciprocal),zB=_mm_mul_ps(numeratorB,reciprocal);
 _mm_storeu_ps(data,finish(zA,a.exponent));_mm_storeu_ps(data+4,finish(zB,b.exponent));
}
inline void kernel(float*data,int count,int originalByteAlignment){
 if(count>=32){
  auto remainder=originalByteAlignment<0?(reinterpret_cast<uintptr_t>(data)&15u):uintptr_t(originalByteAlignment&15);
  if((remainder&3u)==0){if(remainder){int first=int((16u-remainder)/4u);single4(data,first);data+=first;count-=first;}int bulk=count&~7;for(int i=0;i<bulk;i+=8)paired8(data+i);data+=bulk;count-=bulk;}
 }
 while(count>0){int n=std::min(count,4);single4(data,n);data+=n;count-=n;}
}
}
inline void ippLn32(float*data,int count,int originalByteAlignment=-1){for(int offset=0;offset<count;offset+=256)ippLnDetail::kernel(data+offset,std::min(256,count-offset),originalByteAlignment);}
}
