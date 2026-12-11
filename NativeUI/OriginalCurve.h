#pragma once
#include "../Source/AnalyzerData.h"
#include "../Source/NativeCoefficients.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace fl8ui {
// Reconstructed from FL8 00489e9c (curve) and 00474e68 (segment history).
// The curve is shown only while hovering over the graph and COMP is active.
struct OriginalCurvePoint {float y=145.f;int opacity=256;};
struct OriginalCurveSegment {
 float previousLow=145.f,low=145.f,previousHigh=145.f,high=145.f;
 int opacity=256;
};
constexpr int originalCurveWidth=177;
constexpr uint32_t originalCurveColour=0x005e72; // RGB, additive.
inline float originalCurveMap(float amplitude){const float ratio=float(std::log(2.*std::max(0.f,amplitude)+1.)/std::log(3.));return float(145.-145.*ratio*.5-.5);}
inline float originalCurveInverse(float y){const float exponent=float((1.-(double(y)+.5)/145.)*2.);const float raised=float(std::exp(std::log(3.)*exponent)-1.);return raised*.5f;}

inline std::array<OriginalCurvePoint,originalCurveWidth> originalCurvePoints(int thresholdRaw,int ratioRaw,int kneeRaw){
 thresholdRaw=std::clamp(thresholdRaw,0,1000);ratioRaw=std::clamp(ratioRaw,-1000,1000);kneeRaw=std::clamp(kneeRaw,-1000,1000);
 const float thresholdDb=fl8native::fromBits(FL8ExactTables::compThreshold[thresholdRaw][1]);
 const float ratio=fl8native::fromBits(FL8ExactTables::ratio[ratioRaw+1000][0]);
 const float knee=fl8native::fromBits(FL8ExactTables::knee[kneeRaw+1000][0]);
 std::array<OriginalCurvePoint,originalCurveWidth> points{};
 for(int x=0;x<originalCurveWidth;x++){
  const float input=originalCurveInverse(float(144-x));
  const float inputDb=input>0?float(20.*std::log10(double(input))):-INFINITY;
  double outputDb=inputDb;
  if(outputDb>thresholdDb){
   double excess=std::min(double(float(outputDb-thresholdDb)),100.);
   if(kneeRaw>0){const float curved=float(std::log((excess+1.)*knee+1.)/std::log(double(knee)+1.));excess=double(curved)-1.;}
   else if(kneeRaw<0){const float curved=float(std::exp(std::log(double(knee)+1.)*(excess+1.))-1.);excess=double(curved)/knee-1.;}
   outputDb=excess*ratio+thresholdDb;
  }
  const float level=float(std::exp(outputDb*double(.1151292546497022842f)));
  points[size_t(x)]={originalCurveMap(level),256-std::max(0,(x-145)*8)};
 }
 return points;
}
inline std::array<OriginalCurveSegment,originalCurveWidth> originalCurveSegments(int thresholdRaw,int ratioRaw,int kneeRaw){
 const auto points=originalCurvePoints(thresholdRaw,ratioRaw,kneeRaw);
 std::array<OriginalCurveSegment,originalCurveWidth> segments{};
 float previousLow=145,previousHigh=145,previousRaw=145;
 for(size_t x=0;x<segments.size();x++){
  float low=std::min(previousRaw,points[x].y),high=std::max(previousRaw,points[x].y);
  segments[x]={previousLow,low,previousHigh,high,points[x].opacity};
  previousLow=low;previousHigh=high;previousRaw=points[x].y;
 }
 return segments;
}
}

