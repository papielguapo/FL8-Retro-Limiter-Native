#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace fl8ui {
struct Trace {
 static constexpr int capacity=984;
 std::array<float,capacity> input{},output{},gain{},gainMin{},rms{},rmsMin{};
 int count=0;uint64_t sequence=0;int samplesPerColumn=1;double sampleRate=48000;
};
// FL8's plot mapping (0048a488), inverse, and time zoom (0048c90c).
inline float plotY(float amplitude,float height=145.f){const float ratio=float(std::log(1.+2.*std::max(0.f,amplitude))/std::log(3.));return float(double(height)-double(height)*ratio*.5-.5);}
inline float plotAmplitude(float y,float height=145.f){const float exponent=float((1.-(double(y)+.5)/height)*2.);const float raised=float(std::exp(std::log(3.)*exponent)-1.);return raised*.5f;}
inline int plotBucket(double rate,int zoom){return std::max(16,int(std::nearbyint(rate*(.0004125*(std::pow(601.,1.-std::clamp(zoom,0,100)*.01)-1.)+.0025))));}
class AnalyzerCapture {
 struct Column {std::atomic<float> input{0},output{0},gain{0},gainMin{1000},rms{0},rmsMin{1000};};
 std::array<Column,Trace::capacity> columns;
 std::atomic<uint64_t> published{0};std::atomic<int> bucketPublished{1};std::atomic<double> ratePublished{48000};
 uint64_t cursor=0;int remaining=1,bucket=1;double rate=48000;int zoom=-1;
 float in=0,out=0,hi=0,lo=1000,rhi=0,rlo=1000;
 void clearColumn(){in=out=hi=rhi=0;lo=rlo=1000;}
 void publish(){auto& c=columns[size_t(cursor%Trace::capacity)];c.input.store(in);c.output.store(out);c.gain.store(hi);c.gainMin.store(lo);c.rms.store(rhi);c.rmsMin.store(rlo);published.store(cursor+1,std::memory_order_release);}
public:
 void prepare(double sr,int z){rate=sr;zoom=z;bucket=remaining=plotBucket(sr,z);cursor=0;clearColumn();lo=rlo=0;published=0;bucketPublished=bucket;ratePublished=rate;}
 void setZoom(int z){if(z!=zoom){zoom=z;bucket=remaining=plotBucket(rate,z);bucketPublished=bucket;}}
 void push(float input,float output,float gain,float rms){in=std::max(in,input);out=std::max(out,output);hi=std::max(hi,gain);lo=std::min(lo,gain);rhi=std::max(rhi,rms);rlo=std::min(rlo,rms);if(--remaining==0){publish();++cursor;clearColumn();remaining=bucket;}}
 void finishBlock(){if(remaining!=bucket)publish();}
 void read(Trace& t)const {auto seq=published.load(std::memory_order_acquire);t.sequence=seq;t.count=int(std::min<uint64_t>(seq,Trace::capacity));t.samplesPerColumn=bucketPublished.load();t.sampleRate=ratePublished.load();for(int i=0;i<t.count;i++){auto&c=columns[size_t((seq-uint64_t(t.count)+uint64_t(i))%Trace::capacity)];t.input[size_t(i)]=c.input.load();t.output[size_t(i)]=c.output.load();t.gain[size_t(i)]=c.gain.load();t.gainMin[size_t(i)]=c.gainMin.load();t.rms[size_t(i)]=c.rms.load();t.rmsMin[size_t(i)]=c.rmsMin.load();}}
};
}
