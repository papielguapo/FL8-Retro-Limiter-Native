#pragma once
#include "IppA24Tables.h"
#include <immintrin.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <limits>
namespace fl8native {namespace ippA24Detail {
inline uint32_t bits(float x){uint32_t r;std::memcpy(&r,&x,4);return r;}
inline float value(uint32_t x){float r;std::memcpy(&r,&x,4);return r;}
inline float expC(int offset){return value(expTable[offset/4]);}
inline float logC(int offset){return value(logTable[offset/4]);}
inline float add(float a,float b){return _mm_cvtss_f32(_mm_add_ss(_mm_set_ss(a),_mm_set_ss(b)));}
inline float sub(float a,float b){return _mm_cvtss_f32(_mm_sub_ss(_mm_set_ss(a),_mm_set_ss(b)));}
inline float mul(float a,float b){return _mm_cvtss_f32(_mm_mul_ss(_mm_set_ss(a),_mm_set_ss(b)));}
inline float expScalar(float x){
 uint32_t input=bits(x),abs=input&0x7fffffffu;
 if(abs>=0x7f800000u)return std::exp(x);
 if(x<=-87.3365478515625f)return float(std::exp(double(x)));
 if(x>=88.72283935546875f)return std::numeric_limits<float>::infinity();
 float magic=expC(0x30),n=add(mul(x,expC(0)),magic);
 uint32_t nb=bits(n),index=nb&127u;
 float delta=sub(n,magic);
 float remainder=sub(sub(x,mul(delta,expC(0x10))),mul(delta,expC(0x20)));
 float high=value(expTable[0x100/4+index*2]),low=value(expTable[0x100/4+index*2+1]);
 float polynomial=add(mul(mul(remainder,remainder),expC(0x50)),add(low,remainder));
 float result=add(mul(polynomial,high),high);
 uint32_t scale=((nb>>7)+expTable[0x70/4])<<23;
 if(scale>0x7f000000u)return mul(mul(result,value(0x7f000000u)),2.f);
 return mul(result,value(scale));
}
inline float log10Scalar(float x){
 uint32_t input=bits(x);if(!(x>0.f)||!std::isfinite(x)||(input&0x7f800000u)==0)return std::log10(x);
 uint32_t index=(((input&0x007f8000u)+0x8000u)&0x00ff0000u)>>12;
 float mantissa=value((input&logTable[0x8b0/4])|logTable[0x8d0/4]);
 int exponent=int32_t(input-logTable[0x8c0/4])>>23;
 float e=sub(value(uint32_t(exponent)+logTable[0x900/4]),logC(0x900));
 float highMantissa=value(bits(mantissa)&logTable[0x8f0/4]);
 float lowMantissa=sub(mantissa,highMantissa),reciprocal=logC(index);
 float product=mul(highMantissa,reciprocal),small=mul(lowMantissa,reciprocal);
 float high=add(mul(logC(0x890),e),logC(index+8));
 float low=add(mul(e,logC(0x8a0)),logC(index+12));
 product=sub(product,logC(0x880));
 float r=add(small,product);high=add(product,high);
 float smallRemainder=small;if(low==0.f){high=add(high,small);smallRemainder=0.f;}
 float polynomial=add(mul(logC(0x840),r),logC(0x850));
 polynomial=add(mul(polynomial,r),logC(0x860));
 polynomial=add(mul(polynomial,r),logC(0x870));
 return add(add(add(mul(r,polynomial),low),smallRemainder),high);
}
}}
namespace fl8native {
inline void ippExpA24(float*data,int count){for(int i=0;i<count;i++)data[i]=ippA24Detail::expScalar(data[i]);}
inline void ippLog10A24(float*data,int count){for(int i=0;i<count;i++)data[i]=ippA24Detail::log10Scalar(data[i]);}
}
