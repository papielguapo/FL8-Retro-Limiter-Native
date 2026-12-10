#pragma once
#include "ExactParameterTables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
extern "C" float fl8_native_time_samples(float milliseconds,int sampleRate);
extern "C" double fl8_native_exp_ratio(double numerator,double denominator);
extern "C" double fl8_native_scaled_release(double sampleTime,int stages);
extern "C" double fl8_native_scaled_smoothing(int delaySamples,int stages);
extern "C" double fl8_native_comp_factor(int stages);
extern "C" double fl8_native_comp_time(double sampleTime,double factor,int release);
extern "C" float fl8_native_gate(double sampleTime);
namespace fl8native {
inline float fromBits(uint32_t value){float result;std::memcpy(&result,&value,4);return result;}
inline constexpr std::array<int,18> defaultRaw={1288,1000,1000,1115,3,5000,3,2882,1000,0,0,0,6666,1,650,1000,0,4187};
inline constexpr std::array<int,18> rawMin={0,0,0,0,1,0,1,0,0,-1000,-1000,0,0,1,0,0,0,0};
inline constexpr std::array<int,18> rawMax={2000,1000,2000,10000,8,10000,8,10000,1000,1000,1000,10000,10000,8,10000,1000,1000,10000};
inline int fromNormalized(int index,int value){value=std::clamp(value,0,65536);return int(std::nearbyint(double(rawMax[index]-rawMin[index])*double(value)/65536.))+rawMin[index];}
inline int toNormalized(int index,int value){int lo=0,hi=65536;while(lo<hi){int mid=(lo+hi)/2;if(fromNormalized(index,mid)<value)lo=mid+1;else hi=mid;}return lo;}
inline float volume(int raw){return fromBits(FL8ExactTables::volume[std::clamp(raw,0,2000)]);}
inline float ceiling(int raw){return fromBits(FL8ExactTables::ceiling[std::clamp(raw,0,2000)]);}
inline float timeSamples(int raw,int sampleRate){return fl8_native_time_samples(fromBits(FL8ExactTables::milliseconds[std::clamp(raw,0,10000)]),sampleRate);}
struct EnvStage{double attack=0,release=0,memory=0;int flag=0;};
static_assert(sizeof(EnvStage)==32,"Native x64 envelope stage layout");
inline double coefficient(double time){if(time<=0)return 0;uint64_t bits=0xc0126bb1bbb55516ULL;double numerator;std::memcpy(&numerator,&bits,8);return fl8_native_exp_ratio(numerator,std::max(time,1.));}
inline void configureStages(std::vector<EnvStage>&stages,int count,double attackTime,double releaseTime,double initialMemory){
 if(int(stages.size())!=count)stages.assign(size_t(count),EnvStage{0,0,initialMemory,0});
 const double attack=coefficient(attackTime),release=coefficient(releaseTime);for(auto&s:stages){s.attack=attack;s.release=release;s.flag=attack==release;}
}
struct NativeSettings {
 std::array<int,18>raw=defaultRaw;
 int sampleRate=48000,delaySamples=96,peakWindow=480,rmsWindow=48,tailSamples=72096;
 float gain=1,ceiling=1,limiterCeiling=.975f,gateGain=1,gateThreshold=0,gateThresholdCapped=0,gateCoeff=0;
 float compThreshold=100,compThresholdDb=40,compThresholdSquared=10000,compRatio=1,compRatioMinusOne=0,kneeWidth=0,kneeScale=0,kneeInverse=INFINITY;
 int kneeSign=0;bool compEnabled=false,softEnabled=false,gateReset=true;
 std::array<float,3>softSaturation{};
 std::vector<EnvStage>attackStages,compressorStages,smoothingStages;
 bool initialized=false;
 NativeSettings(){update(48000,defaultRaw);}
 void update(int rate,const std::array<int,18>&values){
  gateReset=!initialized||rate!=sampleRate;for(int i:{3,4,5,6,7,11,12,13,14,17})gateReset|=raw[i]!=values[i];
  sampleRate=std::clamp(rate,1,768000);raw=values;for(int i=0;i<18;i++)raw[i]=std::clamp(raw[i],rawMin[i],rawMax[i]);
  gain=volume(raw[0]);ceiling=fl8native::ceiling(raw[2]);limiterCeiling=fromBits(FL8ExactTables::limiterCeiling[raw[2]]);
  gateGain=volume(raw[15]);gateThreshold=volume(raw[16]);gateThresholdCapped=std::min(limiterCeiling,gateThreshold);gateCoeff=fl8_native_gate(timeSamples(raw[17],sampleRate));
  delaySamples=int(std::nearbyint(timeSamples(raw[3],sampleRate)));peakWindow=std::max({1,delaySamples,int(std::nearbyint(timeSamples(raw[7],sampleRate)))});rmsWindow=std::max(1,int(std::nearbyint(timeSamples(raw[14],sampleRate))));tailSamples=(int64_t(sampleRate)*1500)/1000+delaySamples;
  configureStages(smoothingStages,delaySamples>0?raw[4]:0,fl8_native_scaled_smoothing(delaySamples,raw[4]),fl8_native_scaled_smoothing(delaySamples,raw[4]),1.);
  const double releaseTime=timeSamples(raw[5],sampleRate);configureStages(attackStages,releaseTime>0?raw[6]:0,0.,fl8_native_scaled_release(releaseTime,raw[6]),0.);
  const double factor=fl8_native_comp_factor(raw[13]);configureStages(compressorStages,raw[13],fl8_native_comp_time(timeSamples(raw[11],sampleRate),factor,0),fl8_native_comp_time(timeSamples(raw[12],sampleRate),factor,1),0.);
  compEnabled=raw[8]<1000;compThreshold=fromBits(FL8ExactTables::compThreshold[raw[8]][0]);compThresholdDb=fromBits(FL8ExactTables::compThreshold[raw[8]][1]);compThresholdSquared=fromBits(FL8ExactTables::compThreshold[raw[8]][2]);
  compRatio=fromBits(FL8ExactTables::ratio[raw[9]+1000][0]);compRatioMinusOne=fromBits(FL8ExactTables::ratio[raw[9]+1000][1]);kneeWidth=fromBits(FL8ExactTables::knee[raw[10]+1000][0]);kneeScale=fromBits(FL8ExactTables::knee[raw[10]+1000][1]);kneeInverse=fromBits(FL8ExactTables::knee[raw[10]+1000][2]);kneeSign=(raw[10]>0)-(raw[10]<0);
  const float threshold=fl8native::ceiling(raw[1]);softEnabled=threshold<1.f;if(softEnabled){softSaturation[0]=threshold;float width=std::min(ceiling,1.f)-threshold;if(width<=0)width=1.f/65536.f;softSaturation[1]=width;softSaturation[2]=1.f/width;}
  initialized=true;
 }
};
}
