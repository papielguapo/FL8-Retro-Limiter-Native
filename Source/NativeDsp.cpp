#include "NativeDsp.h"
#include "IppLn.h"
#include "IppSqrt.h"
#include "IppA24.h"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace fl8native {
static uint32_t bits(float x){uint32_t u;memcpy(&u,&x,4);return u;}
static float value(uint32_t u){float x;memcpy(&x,&u,4);return x;}
void PeakDetector::prepare(int count){length=std::max(1,count);shift=2;int target=int(std::nearbyint(std::sqrt(double(length))));while((1<<shift)<target)++shift;group=1<<shift;mask=group-1;position=0;history.assign(length,0);maxima.assign((length+mask)>>shift,0);}
void PeakDetector::process(const float* in,float*out,int n){for(int i=0;i<n;i++){uint32_t x=std::max(bits(in[2*i])&0x7fffffff,bits(in[2*i+1])&0x7fffffff);if(++position>=length)position=0;history[position]=x;int bucket=position>>shift;if((position&mask)==0)maxima[bucket]=x;else maxima[bucket]=std::max(maxima[bucket],x);uint32_t maximum=0;for(auto u:maxima)maximum=std::max(maximum,u);int end=std::min(length,(position&~mask)+group);for(int j=position+1;j<end;j++)maximum=std::max(maximum,history[j]);out[i]=value(maximum);}}
void RmsDetector::prepare(int count){length=std::max(1,count);position=0;sum=0;inverse=.5f/float(length);history.assign(length,0);}
void RmsDetector::process(const float*in,float*out,int n){for(int i=0;i<n;i++){float l=in[2*i],r=in[2*i+1];if(++position>=length)position=0;sum=double(r)*r+double(l)*l+(sum-history[position]);history[position]=float(double(r)*r+double(l)*l);float mean=float(sum*double(inverse));out[i]=std::max(mean,0.f);}ippSqrt32(out,n,0);}
Engine::Engine(){Stage release;release.release=.9980590515530989;settings.releaseStages.assign(3,release);Stage smoothing;smoothing.attack=smoothing.release=.9013521732957869;smoothing.fixed=1;smoothing.memory=1;settings.smoothingStages.assign(3,smoothing);configure(settings,48000);}
void Engine::configure(const Settings&s,double sr){settings=s;sampleRate=sr;peak.prepare(settings.peakWindow);rms.prepare(settings.rmsWindow);delay.assign(size_t(std::max(0,settings.delay))*2,0);reset();}
void Engine::update(const Settings&s,double sr,bool detectorReset,bool gateReset){
 if(sr!=sampleRate){configure(s,sr);return;}
 if(detectorReset||s.peakWindow!=settings.peakWindow)peak.prepare(s.peakWindow);
 if(detectorReset||s.rmsWindow!=settings.rmsWindow)rms.prepare(s.rmsWindow);
 if(s.delay!=settings.delay){delay.assign(size_t(std::max(0,s.delay))*2,0);delayPos=0;}
 auto preserve=[](const std::vector<Stage>&old,std::vector<Stage>&next){if(old.size()==next.size())for(size_t i=0;i<old.size();i++)next[i].memory=old[i].memory;};
 Settings next=s;preserve(settings.releaseStages,next.releaseStages);preserve(settings.compStages,next.compStages);preserve(settings.smoothingStages,next.smoothingStages);settings=std::move(next);if(gateReset)gateMemory=1;
}
void Engine::reset(){std::fill(delay.begin(),delay.end(),0.f);delayPos=0;for(auto&stage:settings.releaseStages)stage.memory=0;for(auto&stage:settings.compStages)stage.memory=0;for(auto&stage:settings.smoothingStages)stage.memory=1;gateMemory=1;tail=-0x3fffffff;}
void Engine::process(const float*in,float*out,int n){
 display.active=false;if(n<=0)return;for(int i=0;i<n;i++){display.input[i]=display.output[i]=display.rms[i]=0;display.gain[i]=settings.gain;}memcpy(out,in,size_t(n)*8);bool silent=true;for(int i=0;i<n*2;i++)if(in[i]!=0.f){silent=false;break;}if(silent)tail-=n;else tail=int(sampleRate*1.5)+settings.delay;if(tail<=-n){if(tail>-0x3fffffff)reset();tail=-0x3fffffff;return;}
 display.active=true;peak.process(in,peaks.data(),n);std::fill(gain.begin(),gain.begin()+n,settings.gain);
 if(settings.compEnabled){rms.process(in,gain.data(),n);for(auto&stage:settings.compStages)fl8Envelope(&stage,gain.data(),n);for(int i=0;i<n;i++)display.rms[i]=gain[i];int count=0;for(int i=0;i<n;i++)if(gain[i]>settings.compThreshold){scratch[count]=std::min(gain[i],settings.compMax);indices[count++]=i;}
  for(int j=0;j<count;j++)gain[j]=scratch[j];ippLog10A24(gain.data(),count);for(int j=0;j<count;j++){gain[j]*=20.f;gain[j]-=settings.compThresholdDb;}
  if(settings.kneeSign!=0){for(int j=0;j<count;j++)scratch[j]=gain[j]+1.f;
   if(settings.kneeSign>0){for(int j=0;j<count;j++){scratch[j]*=settings.knee;scratch[j]+=1.f;}ippLn32(scratch.data(),count,0);for(int j=0;j<count;j++)scratch[j]*=settings.kneeMultiplier;}
   else{for(int j=0;j<count;j++){float k=scratch[j]*settings.kneeMultiplier;k=std::exp(k);k-=1.f;scratch[j]=k*settings.kneeInverse;}}
   for(int j=0;j<count;j++){scratch[j]-=1.f;scratch[j]*=settings.compRatio;scratch[j]-=gain[j];}
  }else for(int j=0;j<count;j++)scratch[j]=gain[j]*settings.compRatioMinusOne;
  for(int j=0;j<count;j++)scratch[j]*=.1151292546497022842f;ippExpA24(scratch.data(),count);for(int j=0;j<count;j++)scratch[j]*=settings.gain;
  std::fill(gain.begin(),gain.begin()+n,settings.gain);for(int j=0;j<count;j++)gain[indices[j]]=scratch[j];
 }
 if(!delay.empty())for(int i=0;i<n;i++){float l=delay[delayPos],r=delay[delayPos+1];delay[delayPos]=out[2*i];delay[delayPos+1]=out[2*i+1];out[2*i]=l;out[2*i+1]=r;delayPos+=2;if(delayPos>=delay.size())delayPos=0;}
 for(auto&stage:settings.releaseStages)fl8Envelope(&stage,peaks.data(),n);
 float gateCut=std::min(settings.limiterCeiling,settings.gateThreshold);
 for(int i=0;i<n;i++){float v=gain[i];float p=peaks[i];if(float(p*v)>settings.limiterCeiling)v=settings.limiterCeiling/p;if(p<gateCut)v=float((double(gateMemory)-settings.gateGain)*settings.gateRelease+settings.gateGain);gateMemory=v;peaks[i]=v;}
 for(auto&stage:settings.smoothingStages)fl8Envelope(&stage,peaks.data(),n);
 for(int i=0;i<n;i++){display.input[i]=std::max(std::abs(out[2*i]),std::abs(out[2*i+1]))*settings.gain;display.gain[i]=peaks[i];}
 for(int i=0;i<n;i++)for(int c=0;c<2;c++){float x=out[2*i+c]*peaks[i];if(settings.softEnabled&&std::abs(x)>settings.saturationThreshold){float a=float((1.-std::exp((double(settings.saturationThreshold)-std::abs(x))*settings.saturationInverse))*settings.saturationRange+settings.saturationThreshold);x=std::copysign(a,x);}else if(!settings.softEnabled)x=std::clamp(x,-settings.ceiling,settings.ceiling);out[2*i+c]=x;display.output[i]=std::max(display.output[i],std::abs(x));}
}
}
