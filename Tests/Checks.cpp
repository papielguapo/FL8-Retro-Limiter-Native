#include "PluginProcessor.h"
#include "FL8NativeSkinData.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <chrono>
static int failures=0;
static void check(bool result,const std::string& name){std::cout<<(result?"PASS ":"FAIL ")<<name<<std::endl;if(!result)++failures;}
static std::vector<float> read(const std::string& name){std::ifstream f(name,std::ios::binary);std::vector<char>b((std::istreambuf_iterator<char>(f)),{});std::vector<float>v(b.size()/4);memcpy(v.data(),b.data(),v.size()*4);return v;}
static void set(RetroProcessor&p,const char*id,float v){auto*x=p.apvts.getParameter(id);x->setValueNotifyingHost(x->convertTo0to1(v));}
int main(int argc,char**argv){
 juce::ScopedJuceInitialiser_GUI gui;if(argc!=3){std::cerr<<"Usage: Checks native-dir fixtures-dir\n";return 2;}const juce::File native(juce::String::fromUTF8(argv[1]));const std::string fixtures=argv[2];
 RetroProcessor processor;check(processor.bridge.start(native),"native x64 engine starts without FL Studio or worker");if(!processor.bridge.isAlive()){std::cerr<<processor.bridge.getError()<<std::endl;return 1;}
 // Regression: the ratio atlas was captured with the LIMIT background instead of COMP.
 auto artwork=[](const char* name){int n=0;const char* bytes=FL8NativeSkinData::getNamedResource(name,n);return juce::ImageFileFormat::loadFrom(bytes,size_t(n));};
 auto ratio=artwork("Knob09_png"),compressor=artwork("CompressorSkin_png");
 int wrongPixels=0;
 for(int y=0;y<36;y++)for(int x=0;x<42;x++)if(ratio.getPixelAt(x,128*36+y)!=compressor.getPixelAt(166+x,196+y))++wrongPixels;
 check(wrongPixels==0,"ratio atlas neutral frame matches original COMP artwork");
 set(processor,"quality",0);set(processor,"bits",2);juce::MidiBuffer midi;
 for(int sr:{44100,48000,96000}){
  auto input=read(fixtures+"/input-"+std::to_string(sr)+".f32"),expected=read(fixtures+"/golden-"+std::to_string(sr)+".f32");check(input.size()>0&&input.size()==expected.size(),"reference fixture "+std::to_string(sr));if(input.empty()||input.size()!=expected.size())continue;
  processor.prepareToPlay(sr,128);double maxError=0;size_t mismatch=0;auto begin=std::chrono::steady_clock::now();
  for(size_t offset=0;offset<input.size();offset+=256){juce::AudioBuffer<float>block(2,128);for(int i=0;i<128;i++)for(int c=0;c<2;c++)block.setSample(c,i,input[offset+2*i+c]);processor.processBlock(block,midi);for(int i=0;i<128;i++)for(int c=0;c<2;c++){float got=block.getSample(c,i),want=expected[offset+2*i+c];if(got!=want)++mismatch;maxError=std::max(maxError,double(std::abs(got-want)));}}
  auto duration=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();std::cout<<"RATE "<<sr<<" mismatched="<<mismatch<<" maxError="<<maxError<<" renderSeconds="<<duration<<" audioSeconds="<<input.size()/2./sr<<" latency="<<processor.getLatencySamples()<<std::endl;
  check(mismatch==0,"bit-exact original limiter at "+std::to_string(sr)+" Hz");check(processor.getLatencySamples()>0,"limiter latency reported "+std::to_string(sr));
 }
 processor.editorScale=1.5f;juce::MemoryBlock state;processor.getStateInformation(state);check(state.getSize()>100,"original and VST state serialized");set(processor,"bits",0);processor.editorScale=1.f;processor.setStateInformation(state.getData(),int(state.getSize()));check(processor.apvts.getRawParameterValue("bits")->load()==2,"output depth restored");check(std::abs(processor.editorScale.load()-1.5f)<.001f,"editor scale restored with project state");
 for(int bits:{0,1}){set(processor,"bits",float(bits));set(processor,"quality",2);processor.prepareToPlay(48000,128);bool finite=true,grid=true;double scale=bits==0?32768.:8388608.;float maxPeak=0;for(int blockIndex=0;blockIndex<60;blockIndex++){juce::AudioBuffer<float>block(2,128);for(int i=0;i<128;i++)for(int c=0;c<2;c++)block.setSample(c,i,.4f*std::sin(float((blockIndex*128+i)*.19+c*.1)));processor.processBlock(block,midi);for(int i=0;i<128;i++)for(int c=0;c<2;c++){float v=block.getSample(c,i);finite&=std::isfinite(v);grid&=std::abs(v*scale-std::nearbyint(v*scale))<.00001;maxPeak=std::max(maxPeak,std::abs(v));}}check(finite&&grid&&maxPeak>0,"Hermite retro + "+std::to_string(bits==0?16:24)+"-bit quantization");}
 for(int q=1;q<=9;q++){set(processor,"quality",float(q));set(processor,"bits",2);processor.prepareToPlay(48000,128);bool finite=true;for(int k=0;k<8;k++){juce::AudioBuffer<float>b(2,128);b.clear();if(k==0)b.setSample(0,0,.2f);processor.processBlock(b,midi);for(int i=0;i<128;i++)finite&=std::isfinite(b.getSample(0,i));}check(finite,"resampling quality "+std::to_string(q));}
 processor.bridge.stop();check(!processor.bridge.isAlive(),"native engine stops");std::cout<<"Failures: "<<failures<<std::endl;return failures?1:0;
}
