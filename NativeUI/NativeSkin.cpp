#include "NativeSkin.h"
#include "FL8NativeSkinData.h"
#include <cmath>
#include "../Source/NativeCoefficients.h"

namespace fl8ui {
namespace {
const std::array<juce::Rectangle<int>,18> bounds{{
 {38,196,42,36},{40,257,38,34},{108,196,42,36},{234,196,42,36},
 {243,273,24,9},{292,196,42,36},{301,273,24,9},{350,196,42,36},
 {108,196,42,36},{166,196,42,36},{139,257,38,34},{234,196,42,36},
 {292,196,42,36},{243,273,24,9},{350,196,42,36},{420,196,42,36},
 {478,196,42,36},{422,257,38,34}
}};
juce::Image load(const juce::String& name){int n=0;auto*p=FL8NativeSkinData::getNamedResource(name.toRawUTF8(),n);return p?juce::ImageFileFormat::loadFrom(p,size_t(n)):juce::Image();}
void label(juce::Label& l,const char* text){l.setText(text,juce::dontSendNotification);l.setColour(juce::Label::textColourId,juce::Colour(0xffc2cbc7));l.setFont(juce::Font(juce::FontOptions(11.f)));}
}
const std::array<int,18> NativeSkin::defaults{{42189,65504,32752,7304,14044,32765,14044,18885,65504,32752,32752,0,43684,0,4257,65504,0,27437}};
NativeSkin::NativeSkin(Callbacks c):callbacks(std::move(c)){
 setOpaque(true);limiterSkin=load("LimiterSkin_png");compressorSkin=load("CompressorSkin_png");cleanSkin=load("CleanSkin_png");
 for(int i=0;i<18;i++)knobs[size_t(i)]=load(juce::String::formatted("Knob%02d_png",i));
 addAndMakeVisible(footer);footer.setInterceptsMouseClicks(false,true);footer.setBounds(0,0,558,397);
 quality.addItemList({"Off","2-point linear","6-point Hermite","16-point sinc","24-point sinc","32-point sinc","64-point sinc","128-point sinc","256-point sinc","512-point sinc"},1);
 bits.addItemList({"16 bit","24 bit","32-bit float"},1);
 for(auto* box:{&quality,&bits}){footer.addAndMakeVisible(box);box->setScrollWheelEnabled(true);box->setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff242b2c));box->setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff151a1b));box->setColour(juce::ComboBox::textColourId,juce::Colour(0xffc7d1cd));}
 for(auto*l:{&qualityLabel,&bitsLabel,&rateLabel,&statusLabel})footer.addAndMakeVisible(l);
 label(qualityLabel,"RESAMPLING QUALITY");label(bitsLabel,"OUTPUT / STEREO");label(rateLabel,"DAW: -- Hz");label(statusLabel,"Fruity Loops Resampling");
 qualityLabel.setBounds(12,327,195,14);quality.setBounds(12,343,206,25);bitsLabel.setBounds(232,327,130,14);bits.setBounds(232,343,133,25);rateLabel.setBounds(378,345,170,22);statusLabel.setBounds(10,374,530,17);
 quality.setSelectedItemIndex(callbacks.getQuality?callbacks.getQuality():2,juce::dontSendNotification);bits.setSelectedItemIndex(callbacks.getBits?callbacks.getBits():2,juce::dontSendNotification);
 quality.onChange=[this]{if(!syncing&&callbacks.setQuality)callbacks.setQuality(quality.getSelectedItemIndex());};bits.onChange=[this]{if(!syncing&&callbacks.setBits)callbacks.setBits(bits.getSelectedItemIndex());};
 compressorView=callbacks.getCompressorView&&callbacks.getCompressorView();paused=callbacks.getPaused&&callbacks.getPaused();zoom=callbacks.getZoom?callbacks.getZoom():50;displayFlags=callbacks.getDisplayFlags?callbacks.getDisplayFlags():15;timerCallback();startTimerHz(25);
}
bool NativeSkin::assetsLoaded()const{if(!limiterSkin.isValid()||!compressorSkin.isValid()||!cleanSkin.isValid())return false;for(auto&i:knobs)if(!i.isValid())return false;return true;}
int NativeSkin::value(int i)const{return juce::jlimit(0,65536,callbacks.getParameter?callbacks.getParameter(i):defaults[size_t(i)]);}
bool NativeSkin::shown(int i)const{if(i==0||i==1||i>=15)return true;return compressorView?(i>=8&&i<=14):(i>=2&&i<=7);}
void NativeSkin::paint(juce::Graphics&g){g.fillAll(juce::Colour(0xff353e40));g.saveState();g.addTransform(juce::AffineTransform::scale(scale));g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImageAt(compressorView?compressorSkin:limiterSkin,0,0);
 drawTrace(g);
 for(int bit=0;bit<4;bit++)if(!(displayFlags&(1<<bit))){g.setColour(juce::Colours::black.withAlpha(.7f));g.fillRect(7,42+13*bit,14,12);}
 if(paused){g.drawImage(cleanSkin,7,23,14,14,7,23,14,14);g.setColour(juce::Colour(0xffc2cbc7));g.fillRect(10,26,2,7);g.fillRect(15,26,2,7);}
 // The original zoom control is a vertical thumb, not a decorative bitmap.
 if(zoom!=50){g.drawImage(cleanSkin,7,97,14,28,7,97,14,28);g.setColour(juce::Colour(0xff71817f));g.fillRect(8,98+juce::roundToInt((100-zoom)*.19f),12,5);}
 for(int i=0;i<18;i++)if(shown(i)&&value(i)!=defaults[size_t(i)]){auto r=bounds[size_t(i)];int frame=juce::jlimit(0,256,juce::roundToInt(value(i)*(256.f/65536.f)));g.drawImage(knobs[size_t(i)],r.getX(),r.getY(),r.getWidth(),r.getHeight(),0,frame*r.getHeight(),r.getWidth(),r.getHeight());}
 juce::ColourGradient gradient(juce::Colour(0xff596164),0,321,juce::Colour(0xff2e383a),0,397,false);g.setGradientFill(gradient);g.fillRect(0,321,558,76);g.setColour(juce::Colour(0xff87918e));g.drawHorizontalLine(321,0,558);g.restoreState();}
void NativeSkin::drawTrace(juce::Graphics&g){
 constexpr int width=492,height=145,left=33,top=25;
 if(trace.count==0&&displayFlags==15&&value(0)==defaults[0]&&value(1)==defaults[1]&&value(2)==defaults[2]&&value(8)==defaults[8]&&value(16)==defaults[16])return;
 auto image=cleanSkin.getClippedImage({left,top,width,height}).createCopy();
 {juce::Image::BitmapData pixels(image,juce::Image::BitmapData::readWrite);
 auto add=[&](int x,int y,int red,int green,int blue,float coverage){if(x<0||x>=width||y<0||y>=height||coverage<=0)return;auto c=pixels.getPixelColour(x,y);pixels.setPixelColour(x,y,juce::Colour(juce::uint8(std::min(255,c.getRed()+int(std::nearbyint(red*coverage)))),juce::uint8(std::min(255,c.getGreen()+int(std::nearbyint(green*coverage)))),juce::uint8(std::min(255,c.getBlue()+int(std::nearbyint(blue*coverage))))));};
 auto span=[&](int x,float a,float b,int r,int gr,int bl,float opacity=1.f){if(a>b)std::swap(a,b);a=std::max(-1.f,a);b=std::min(float(height),b);if(!std::isfinite(a)||!std::isfinite(b))return;for(int y=std::max(0,int(std::floor(a)));y<std::min(height,int(std::ceil(b)));y++)add(x,y,r,gr,bl,juce::jlimit(0.f,1.f,std::min(b,float(y+1))-std::max(a,float(y)))*opacity);};
 auto raw=[&](int i){return fl8native::fromNormalized(i,value(i));};
 const float gain=fl8native::volume(raw(0)),ceil=fl8native::ceiling(raw(2));
 auto line=[&](float level,int r,int gr,int b){const float y=plotY(level);for(int x=0;x<width;x++)span(x,y-.2f,y+1.2f,r,gr,b);};
 const int first=trace.count-width;
 auto fill=[&](const auto& values,int r,int gr,int b){for(int x=0;x<width;x++){int i=first+x;if(i<0||i>=trace.count)continue;const float here=plotY(values[size_t(i)])+.5f,previous=i>0?plotY(values[size_t(i-1)])+.5f:here;
  for(int y=std::max(0,int(std::floor(std::min(here,previous))));y<height;y++){float coverage;if(std::abs(here-previous)<.0001f)coverage=juce::jlimit(0.f,1.f,y+1.f-here);else{auto integral=[&](float h){double a=std::max(0.,double(h-previous)),b=std::max(0.,double(h-here));return (a*a-b*b)/(2.*(here-previous));};coverage=juce::jlimit(0.f,1.f,float(integral(float(y+1))-integral(float(y))));}add(x,y,r,gr,b,coverage);}
 }};
 if(displayFlags&1)fill(trace.input,50,26,77);
 if(displayFlags&2)fill(trace.output,45,72,18);
 if(displayFlags&8){line(ceil,57,114,0);if(raw(16)>0)line(fl8native::volume(raw(16)),114,94,0);if(raw(1)<1000)line(fl8native::ceiling(raw(1)),34,2,2);line(gain,62,9,119);
  if(raw(8)<1000)line(fl8native::fromBits(FL8ExactTables::compThreshold[raw(8)][0]),2,24,34);
 }
 if((displayFlags&4)&&raw(8)<1000){for(int x=0;x<width;x++){int i=first+x;if(i<0||i>=trace.count)continue;span(x,plotY(trace.rms[size_t(i)]),plotY(trace.rmsMin[size_t(i)])+1.f,19,63,72);}}
 if(displayFlags&4){for(int x=0;x<width;x++){int i=first+x;if(i<0||i>=trace.count)continue;const float a=plotY(trace.gain[size_t(i)]),b=plotY(trace.gainMin[size_t(i)])+1.f;const float previous=i>0?plotY(trace.gainMin[size_t(i-1)])+1.f:b;
  for(int y=std::max(0,int(std::floor(std::min(a,previous-1.f))));y<std::min(height,int(std::ceil(std::max(b,previous))));y++){float coverage=0;for(int sub=0;sub<4;sub++){float edge=previous+(b-previous)*(sub+.5f)*.25f;coverage+=juce::jlimit(0.f,1.f,std::min(edge,float(y+1))-std::max(std::min(a,edge-1.f),float(y)))*.25f;}float opacity=coverage*(200.f/256.f);auto c=pixels.getPixelColour(x,y);pixels.setPixelColour(x,y,c.interpolatedWith(juce::Colours::white,opacity));}
 }}

 }
 g.drawImageAt(image,left,top);
 if(graphHover){g.setColour(juce::Colour(0xffafbfba).withAlpha(.35f));g.drawVerticalLine(juce::roundToInt(graphMouse.x),float(top),float(top+height));g.drawHorizontalLine(juce::roundToInt(graphMouse.y),float(left),float(left+width));}
}
void NativeSkin::changeZoom(int z){zoom=juce::jlimit(0,100,z);if(callbacks.setZoom)callbacks.setZoom(zoom);repaint();}
void NativeSkin::resized(){scale=float(getWidth())/558.f;footer.setTransform(juce::AffineTransform::scale(scale));if(callbacks.setScale)callbacks.setScale(scale);}
void NativeSkin::timerCallback(){syncing=true;if(callbacks.getQuality)quality.setSelectedItemIndex(callbacks.getQuality(),juce::dontSendNotification);if(callbacks.getBits)bits.setSelectedItemIndex(callbacks.getBits(),juce::dontSendNotification);if(callbacks.getCompressorView)compressorView=callbacks.getCompressorView();if(!paused&&callbacks.readTrace){callbacks.readTrace(trace);trace.count=juce::jlimit(0,Trace::capacity,trace.count);}syncing=false;
 rateLabel.setText("DAW: "+juce::String(callbacks.getSampleRate?callbacks.getSampleRate():48000.,0)+" Hz",juce::dontSendNotification);if(!graphHover)statusLabel.setText("Fruity Loops Resampling  |  "+juce::String(callbacks.getLatency?callbacks.getLatency():0)+" muestras",juce::dontSendNotification);repaint();}
int NativeSkin::parameterAt(juce::Point<float>position)const{auto point=(position/scale).roundToInt();for(int i=0;i<18;i++)if(shown(i)&&bounds[size_t(i)].expanded(3).contains(point))return i;return -1;}
void NativeSkin::set(int i,int v){if(callbacks.setParameter)callbacks.setParameter(i,juce::jlimit(0,65536,v));repaint();}
void NativeSkin::begin(int i){if(callbacks.beginGesture)callbacks.beginGesture(i);}void NativeSkin::end(int i){if(callbacks.endGesture)callbacks.endGesture(i);}
void NativeSkin::reset(int i){begin(i);set(i,defaults[size_t(i)]);end(i);}
void NativeSkin::setCompressorView(bool active){compressorView=active;if(callbacks.setCompressorView)callbacks.setCompressorView(active);repaint();}
void NativeSkin::showCurveMenu(int index){juce::PopupMenu menu;const int selected=juce::jlimit(0,7,juce::roundToInt(value(index)*(7.f/65536.f)));for(int choice=0;choice<8;choice++)menu.addItem(choice+1,juce::String(choice+1),true,choice==selected);const auto&r=bounds[size_t(index)];const juce::Rectangle<int> anchor(juce::roundToInt(r.getX()*scale),juce::roundToInt(r.getY()*scale),juce::roundToInt(r.getWidth()*scale),juce::roundToInt(r.getHeight()*scale));juce::Component::SafePointer<NativeSkin> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(anchor)).withMinimumWidth(juce::roundToInt(70*scale)),[safe,index](int result){if(safe&&result>=1&&result<=8){safe->begin(index);safe->set(index,juce::roundToInt((result-1)*(65536.0/7.0)));safe->end(index);}});}
void NativeSkin::mouseDown(const juce::MouseEvent&e){auto point=e.position/scale;if(e.mods.isLeftButtonDown()){
 if(juce::Rectangle<float>(5,21,18,18).contains(point)){paused=!paused;if(callbacks.setPaused)callbacks.setPaused(paused);repaint();return;}
 for(int bit=0;bit<4;bit++)if(juce::Rectangle<float>(7,42.f+13*bit,14,12).contains(point)){displayFlags^=1<<bit;if(callbacks.setDisplayFlags)callbacks.setDisplayFlags(displayFlags);repaint();return;}
 if(juce::Rectangle<float>(7,97,14,28).contains(point)){zoomDragging=true;zoomDragValue=zoom;dragY=point.y;return;}}
 int i=parameterAt(e.position);if(e.mods.isRightButtonDown()){auto now=juce::Time::getMillisecondCounterHiRes();if(i>=0&&lastRightKnob==i&&now-lastRightTime<500){reset(i);lastRightKnob=-1;}else{lastRightKnob=i;lastRightTime=now;}return;}if(i==4||i==6||i==13){showCurveMenu(i);return;}if(i>=0){dragging=i;dragValue=value(i);dragY=e.position.y/scale;begin(i);}else{if(juce::Rectangle<float>(340,267,55,47).contains(point))setCompressorView(point.y>=291);}}
void NativeSkin::mouseDrag(const juce::MouseEvent&e){if(zoomDragging){changeZoom(zoomDragValue+juce::roundToInt((dragY-e.position.y/scale)*3));return;}if(dragging>=0)set(dragging,dragValue+juce::roundToInt((dragY-e.position.y/scale)*(e.mods.isShiftDown()?40.f:400.f)));}
void NativeSkin::mouseUp(const juce::MouseEvent&){zoomDragging=false;if(dragging>=0){end(dragging);dragging=-1;}}
void NativeSkin::mouseDoubleClick(const juce::MouseEvent&e){int i=parameterAt(e.position);if(i>=0&&e.mods.isRightButtonDown())reset(i);}
void NativeSkin::mouseExit(const juce::MouseEvent&){graphHover=false;repaint();}
void NativeSkin::mouseMove(const juce::MouseEvent&e){graphMouse=e.position/scale;graphHover=juce::Rectangle<float>(33,25,492,145).contains(graphMouse);if(graphHover){float amplitude=std::max(0.f,plotAmplitude(graphMouse.y-25));double seconds=(525-graphMouse.x)*trace.samplesPerColumn/std::max(1.,trace.sampleRate);statusLabel.setText((amplitude>0?juce::String(20*std::log10(amplitude),2)+" dB":"-inf dB")+"  |  -"+juce::String(seconds,3)+" s",juce::dontSendNotification);repaint();return;}int i=parameterAt(e.position);if(i>=0&&callbacks.valueText)statusLabel.setText(callbacks.valueText(i),juce::dontSendNotification);}
void NativeSkin::mouseWheelMove(const juce::MouseEvent&e,const juce::MouseWheelDetails&w){auto point=e.position/scale;if(juce::Rectangle<float>(7,25,518,145).contains(point)&&!juce::approximatelyEqual(w.deltaY,0.f)){changeZoom(zoom+(w.deltaY>0?5:-5));return;}int i=parameterAt(e.position);if(i>=0){if(i==4||i==6||i==13){if(juce::approximatelyEqual(w.deltaY,0.f))return;int current=juce::jlimit(0,7,juce::roundToInt(value(i)*(7.f/65536.f)));int next=juce::jlimit(0,7,current+(w.deltaY>0?1:-1));if(next!=current){begin(i);set(i,juce::roundToInt(next*(65536.0/7.0)));end(i);}return;}begin(i);set(i,value(i)+juce::roundToInt(w.deltaY*(e.mods.isShiftDown()?500.f:5000.f)));end(i);}}
NativeEditor::NativeEditor(juce::AudioProcessor&p,Callbacks c):AudioProcessorEditor(p),skin(c){const float initialScale=juce::jlimit(.6f,2.f,c.getScale?c.getScale():1.f);addAndMakeVisible(skin);setResizable(true,true);setResizeLimits(335,238,1116,794);getConstrainer()->setFixedAspectRatio(558./397.);setSize(juce::roundToInt(558*initialScale),juce::roundToInt(397*initialScale));}
void NativeEditor::resized(){skin.setBounds(getLocalBounds());}
}
