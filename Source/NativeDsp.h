#pragma once
#include <vector>
#include <array>
#include <cstdint>
namespace fl8native {
struct Stage {double attack=0,release=0,memory=0;int fixed=0;};
struct Settings {
 int delay=96,peakWindow=480,rmsWindow=48;
 float gain=1.8766472339630127f,ceiling=1,limiterCeiling=.975f,gateGain=1,gateThreshold=0,gateRelease=.9980834126472473f;
 bool compEnabled=false,softEnabled=false;
 float compThreshold=100,compThresholdDb=40,compRatio=1,compRatioMinusOne=0,knee=0,kneeMultiplier=0,kneeInverse=0,compMax=10000;
 int kneeSign=0;
 float saturationThreshold=0,saturationRange=0,saturationInverse=0;
 std::vector<Stage> releaseStages,compStages,smoothingStages;
};
class PeakDetector {
public:void prepare(int);void process(const float*,float*,int);
private:int length=1,position=0,shift=2,group=4,mask=3;std::vector<uint32_t>history,maxima;
};
class RmsDetector {
public:void prepare(int);void process(const float*,float*,int);
private:int length=1,position=0;double sum=0;float inverse=.5;std::vector<float>history;
};
class Engine {
public:
 Engine();void configure(const Settings&,double);void update(const Settings&,double,bool=false,bool=false);void reset();void process(const float*,float*,int);int getLatency()const{return settings.delay;}
 const Settings& getSettings()const{return settings;}
 struct Display {bool active=false;std::array<float,8192> input{},output{},gain{},rms{};};
 const Display& getDisplay()const{return display;}
private:Settings settings;double sampleRate=48000;PeakDetector peak;RmsDetector rms;std::vector<float>delay;size_t delayPos=0;float gateMemory=1;int tail=-0x3fffffff;
 Display display;
 alignas(16) std::array<float,8192>peaks{};
 alignas(16) std::array<float,8192>gain{};
 alignas(16) std::array<float,8192>scratch{};
 std::array<int,8192>indices{};
};
}
extern "C" void fl8Envelope(fl8native::Stage*,float*,int);
