#include "PluginProcessor.h"
#include "FL8NativeSkinData.h"
#include "NativeSkin.h"
#include <windows.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <chrono>
static int failures=0;
static void check(bool result,const std::string& name){std::cout<<(result?"PASS ":"FAIL ")<<name<<std::endl;if(!result)++failures;}
static std::vector<float> read(const std::string& name){std::ifstream f(name,std::ios::binary);std::vector<char>b((std::istreambuf_iterator<char>(f)),{});std::vector<float>v(b.size()/4);memcpy(v.data(),b.data(),v.size()*4);return v;}
static void set(RetroProcessor&p,const char*id,float v){auto*x=p.apvts.getParameter(id);x->setValueNotifyingHost(x->convertTo0to1(v));}
static juce::MouseEvent mouse(juce::Component& c,float x,float y){return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),{x,y},juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&c,&c,juce::Time::getCurrentTime(),{x,y},juce::Time::getCurrentTime(),1,false);}
static void pumpTimers(){auto deadline=juce::Time::getMillisecondCounter()+300;while(juce::Time::getMillisecondCounter()<deadline){MSG message;while(PeekMessage(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessage(&message);}juce::Timer::callPendingTimersSynchronously();juce::Thread::sleep(5);}}
static void checkView(const juce::File& root){
 check(std::abs(fl8ui::plotY(1)-72.f)<.00001f&&std::abs(fl8ui::plotY(4)+.5f)<.00001f,"original nonlinear display scale, unity and +12 dB");
 check(std::abs(fl8ui::plotAmplitude(fl8ui::plotY(.25f))-.25f)<.000001f,"display cursor uses inverse original scale");
 check(fl8ui::plotBucket(44100,50)==538&&fl8ui::plotBucket(44100,0)==11025,"original temporal zoom mapping");
 fl8ui::AnalyzerCapture capture;capture.prepare(48000,50);int bucket=fl8ui::plotBucket(48000,50);for(int i=0;i<bucket*2;i++)capture.push(i%bucket==10?.8f:0.f,.2f,i%bucket==15?.4f:1.8f,.1f);fl8ui::Trace accumulated;capture.read(accumulated);check(accumulated.count==2&&accumulated.input[1]==.8f&&accumulated.gainMin[0]==0&&accumulated.gainMin[1]==.4f,"sample capture preserves transients and true gain extrema");
 fl8ui::Trace fixture;fixture.count=492;fixture.sequence=456;fixture.samplesPerColumn=538;fixture.sampleRate=44100;
 std::ifstream input(root.getChildFile("Tests/fixtures/analyzer-reference.bin").getFullPathName().toStdString(),std::ios::binary);std::array<std::array<float,6>,984> ring{};input.read(reinterpret_cast<char*>(ring.data()),sizeof(ring));check(bool(input),"original analyzer reference data loads");
 fl8native::Engine engine;fl8native::NativeSettings settings;engine.configure(fl8native::toDspSettings(settings),48000);fl8ui::AnalyzerCapture measured;measured.prepare(44100,50);float samples[2048]{},output[2048]{};
 for(int block=0;block<240;block++){for(int j=0;j<1024;j++){double t=(block*1024+j)/48000.;double phase=std::fmod(t,.4);float x=phase<.12?float(.8*std::exp(-phase*24)*std::sin(t*900)):0.f;samples[2*j]=samples[2*j+1]=x;}engine.process(samples,output,1024);const auto& d=engine.getDisplay();for(int j=0;j<1024;j++)measured.push(d.input[j],d.output[j],d.gain[j],d.rms[j]);measured.finishBlock();}
 fl8ui::Trace observed;measured.read(observed);float traceError=0;for(int i=0;i<observed.count;i++){auto& want=ring[size_t((983+i)%984)];traceError=std::max({traceError,std::abs(observed.input[size_t(i)]-want[0]),std::abs(observed.output[size_t(i)]-want[1]),std::abs(observed.gain[size_t(i)]-want[2]),std::abs(observed.gainMin[size_t(i)]-want[3])});}std::cout<<"Analyzer reference maxError="<<traceError<<" columns="<<observed.count<<std::endl;check(traceError<.00001f,"input/output and true gain history agree with original FL8 analyzer");
 for(int i=0;i<492;i++){auto& p=ring[size_t((455-491+i+984)%984)];fixture.input[size_t(i)]=p[0];fixture.output[size_t(i)]=p[1];fixture.gain[size_t(i)]=p[2];fixture.gainMin[size_t(i)]=p[3];fixture.rms[size_t(i)]=p[4];fixture.rmsMin[size_t(i)]=p[5];}
 int reads=0,flags=15,zoom=50;fl8ui::Callbacks cb;cb.readTrace=[&](fl8ui::Trace& t){++reads;t=fixture;};cb.getLatency=[]{return 649;};cb.getZoom=[&]{return zoom;};cb.setZoom=[&](int z){zoom=z;};cb.getDisplayFlags=[&]{return flags;};cb.setDisplayFlags=[&](int f){flags=f;};
 fl8ui::NativeSkin view(cb);view.setSize(558,397);auto rendered=view.createComponentSnapshot(view.getLocalBounds());auto background=juce::ImageFileFormat::loadFrom(root.getChildFile("NativeUI/Assets/CleanSkin.png"));int changed=0;for(int y=25;y<170;y++)for(int x=33;x<525;x++)if(rendered.getPixelAt(x,y)!=background.getPixelAt(x,y))++changed;check(changed>2000,"rendered analyzer contains visible waveforms and level lines");juce::FileOutputStream stream(root.getChildFile("docs/images/analyzer.png"));stream.setPosition(0);stream.truncate();juce::PNGImageFormat png;png.writeImageToStream(rendered,stream);
 view.mouseDown(mouse(view,14,48));check(flags==14&&view.getDisplayFlags()==14,"input display switch changes its stored flag");view.mouseDown(mouse(view,14,48));
 view.mouseDown(mouse(view,14,28));check(view.isPaused(),"analyzer pause control freezes the display");int previousReads=reads;pumpTimers();check(previousReads==reads,"paused display does not consume new traces");view.mouseDown(mouse(view,14,28));pumpTimers();check(!view.isPaused()&&reads>previousReads,"analyzer resumes reading audio history");
 juce::MouseWheelDetails wheel;wheel.deltaY=.1f;view.mouseWheelMove(mouse(view,200,100),wheel);check(zoom==55&&view.getZoom()==55,"graph wheel changes temporal zoom");
 view.mouseDown(mouse(view,14,108));view.mouseDrag(mouse(view,14,103));view.mouseUp(mouse(view,14,103));check(zoom==70,"original sidebar zoom control responds to dragging");
}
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
 processor.editorScale=1.5f;processor.analyzerZoom=65;processor.analyzerFlags=5;juce::MemoryBlock state;processor.getStateInformation(state);check(state.getSize()>100,"original and VST state serialized");set(processor,"bits",0);processor.editorScale=1.f;processor.analyzerZoom=50;processor.analyzerFlags=15;processor.setStateInformation(state.getData(),int(state.getSize()));check(processor.apvts.getRawParameterValue("bits")->load()==2,"output depth restored");check(std::abs(processor.editorScale.load()-1.5f)<.001f,"editor scale restored with project state");
 check(processor.analyzerZoom.load()==65&&processor.analyzerFlags.load()==5,"analyzer zoom and visibility restored with project state");
 for(int bits:{0,1}){set(processor,"bits",float(bits));set(processor,"quality",2);processor.prepareToPlay(48000,128);bool finite=true,grid=true;double scale=bits==0?32768.:8388608.;float maxPeak=0;for(int blockIndex=0;blockIndex<60;blockIndex++){juce::AudioBuffer<float>block(2,128);for(int i=0;i<128;i++)for(int c=0;c<2;c++)block.setSample(c,i,.4f*std::sin(float((blockIndex*128+i)*.19+c*.1)));processor.processBlock(block,midi);for(int i=0;i<128;i++)for(int c=0;c<2;c++){float v=block.getSample(c,i);finite&=std::isfinite(v);grid&=std::abs(v*scale-std::nearbyint(v*scale))<.00001;maxPeak=std::max(maxPeak,std::abs(v));}}check(finite&&grid&&maxPeak>0,"Hermite retro + "+std::to_string(bits==0?16:24)+"-bit quantization");}
 for(int q=1;q<=9;q++){set(processor,"quality",float(q));set(processor,"bits",2);processor.prepareToPlay(48000,128);bool finite=true;for(int k=0;k<8;k++){juce::AudioBuffer<float>b(2,128);b.clear();if(k==0)b.setSample(0,0,.2f);processor.processBlock(b,midi);for(int i=0;i<128;i++)finite&=std::isfinite(b.getSample(0,i));}check(finite,"resampling quality "+std::to_string(q));}
 processor.bridge.stop();check(!processor.bridge.isAlive(),"native engine stops");checkView(native);std::cout<<"Failures: "<<failures<<std::endl;return failures?1:0;
}
