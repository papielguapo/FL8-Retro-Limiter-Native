#pragma once
#include <immintrin.h>
#include <cstdint>
namespace fl8native {
inline void ippSqrt32(float*data,int count,int originalByteAlignment=-1){
 int i=0;
 const uintptr_t alignment=originalByteAlignment<0?(reinterpret_cast<uintptr_t>(data)&15u):uintptr_t(originalByteAlignment&15);
 while(i<count&&((alignment+uintptr_t(i)*4u)&15u)!=0){__m128 x=_mm_load_ss(data+i);_mm_store_ss(data+i,_mm_sqrt_ss(x));++i;}
 const __m128 three=_mm_set1_ps(3.f),half=_mm_set1_ps(.5f),minimum=_mm_castsi128_ps(_mm_set1_epi32(0x00800000));
 for(;i+8<=count;i+=8){
  __m128 x=_mm_loadu_ps(data+i),y=_mm_loadu_ps(data+i+4);
  __m128 ax=_mm_rsqrt_ps(x),ay=_mm_rsqrt_ps(y);
  __m128 sx=_mm_mul_ps(x,ax),sy=_mm_mul_ps(y,ay);
  __m128 correctionX=_mm_mul_ps(ax,sx),correctionY=_mm_mul_ps(ay,sy);
  const bool fallback=_mm_movemask_ps(_mm_cmplt_ps(_mm_min_ps(x,y),minimum))!=0||_mm_movemask_ps(_mm_cmpunord_ps(correctionX,correctionY))!=0;
  __m128 ox,oy;
  if(fallback){ox=_mm_sqrt_ps(x);oy=_mm_sqrt_ps(y);}else{
   __m128 tx=_mm_sub_ps(three,correctionX);sx=_mm_mul_ps(sx,half);sy=_mm_mul_ps(sy,half);ox=_mm_mul_ps(tx,sx);oy=_mm_mul_ps(_mm_sub_ps(three,correctionY),sy);
  }
  _mm_storeu_ps(data+i,ox);_mm_storeu_ps(data+i+4,oy);
 }
 if(i+4<=count){_mm_storeu_ps(data+i,_mm_sqrt_ps(_mm_loadu_ps(data+i)));i+=4;}
 for(;i<count;i++){__m128 x=_mm_load_ss(data+i);_mm_store_ss(data+i,_mm_sqrt_ss(x));}
}
}
