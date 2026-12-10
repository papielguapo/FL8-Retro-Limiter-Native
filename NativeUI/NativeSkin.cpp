#include "NativeSkin.h"
#include "FL8NativeSkinData.h"
#include <cmath>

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
 compressorView=callbacks.getCompressorView&&callbacks.getCompressorView();timerCallback();startTimerHz(25);
}
bool NativeSkin::assetsLoaded()const{if(!limiterSkin.isValid()||!compressorSkin.isValid()||!cleanSkin.isValid())return false;for(auto&i:knobs)if(!i.isValid())return false;return true;}
int NativeSkin::value(int i)const{return juce::jlimit(0,65536,callbacks.getParameter?callbacks.getParameter(i):defaults[size_t(i)]);}
bool NativeSkin::shown(int i)const{if(i==0||i==1||i>=15)return true;return compressorView?(i>=8&&i<=14):(i>=2&&i<=7);}
void NativeSkin::paint(juce::Graphics&g){g.fillAll(juce::Colour(0xff353e40));g.saveState();g.addTransform(juce::AffineTransform::scale(scale));g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImageAt(compressorView?compressorSkin:limiterSkin,0,0);
 // A zero-trace display is the exact exported FL8 idle skin. When the DSP supplies
 // trace data, clear only the graph area using the original clean background.
 if(trace.count>1){g.drawImage(cleanSkin,32,24,490,144,32,24,490,144);drawTrace(g);}
 for(int i=0;i<18;i++)if(shown(i)&&value(i)!=defaults[size_t(i)]){auto r=bounds[size_t(i)];int frame=juce::jlimit(0,256,juce::roundToInt(value(i)*(256.f/65536.f)));g.drawImage(knobs[size_t(i)],r.getX(),r.getY(),r.getWidth(),r.getHeight(),0,frame*r.getHeight(),r.getWidth(),r.getHeight());}
 juce::ColourGradient gradient(juce::Colour(0xff596164),0,321,juce::Colour(0xff2e383a),0,397,false);g.setGradientFill(gradient);g.fillRect(0,321,558,76);g.setColour(juce::Colour(0xff87918e));g.drawHorizontalLine(321,0,558);g.restoreState();}
void NativeSkin::drawTrace(juce::Graphics&g){auto draw=[&](const std::array<float,Trace::capacity>& values,juce::Colour colour){juce::Path p;for(int n=0;n<trace.count;n++){float db=20.f*std::log10(std::max(std::abs(values[size_t(n)]),.000001f));float x=32.f+490.f*n/float(trace.count-1),y=24.f+144.f*(12.f-juce::jlimit(-60.f,12.f,db))/72.f;if(n==0)p.startNewSubPath(x,y);else p.lineTo(x,y);}g.setColour(colour);g.strokePath(p,juce::PathStrokeType(1.f));};draw(trace.input,juce::Colour(0xffa581c8));draw(trace.output,juce::Colour(0xff9edb67));draw(trace.gain,juce::Colour(0xffd5a866));}
void NativeSkin::resized(){scale=float(getWidth())/558.f;footer.setTransform(juce::AffineTransform::scale(scale));if(callbacks.setScale)callbacks.setScale(scale);}
void NativeSkin::timerCallback(){syncing=true;if(callbacks.getQuality)quality.setSelectedItemIndex(callbacks.getQuality(),juce::dontSendNotification);if(callbacks.getBits)bits.setSelectedItemIndex(callbacks.getBits(),juce::dontSendNotification);if(callbacks.getCompressorView)compressorView=callbacks.getCompressorView();if(callbacks.readTrace){callbacks.readTrace(trace);trace.count=juce::jlimit(0,Trace::capacity,trace.count);}syncing=false;
 rateLabel.setText("DAW: "+juce::String(callbacks.getSampleRate?callbacks.getSampleRate():48000.,0)+" Hz",juce::dontSendNotification);statusLabel.setText("Fruity Loops Resampling  |  "+juce::String(callbacks.getLatency?callbacks.getLatency():0)+" muestras",juce::dontSendNotification);repaint();}
int NativeSkin::parameterAt(juce::Point<float>position)const{auto point=(position/scale).roundToInt();for(int i=0;i<18;i++)if(shown(i)&&bounds[size_t(i)].expanded(3).contains(point))return i;return -1;}
void NativeSkin::set(int i,int v){if(callbacks.setParameter)callbacks.setParameter(i,juce::jlimit(0,65536,v));repaint();}
void NativeSkin::begin(int i){if(callbacks.beginGesture)callbacks.beginGesture(i);}void NativeSkin::end(int i){if(callbacks.endGesture)callbacks.endGesture(i);}
void NativeSkin::reset(int i){begin(i);set(i,defaults[size_t(i)]);end(i);}
void NativeSkin::setCompressorView(bool active){compressorView=active;if(callbacks.setCompressorView)callbacks.setCompressorView(active);repaint();}
void NativeSkin::showCurveMenu(int index){juce::PopupMenu menu;const int selected=juce::jlimit(0,7,juce::roundToInt(value(index)*(7.f/65536.f)));for(int choice=0;choice<8;choice++)menu.addItem(choice+1,juce::String(choice+1),true,choice==selected);const auto&r=bounds[size_t(index)];const juce::Rectangle<int> anchor(juce::roundToInt(r.getX()*scale),juce::roundToInt(r.getY()*scale),juce::roundToInt(r.getWidth()*scale),juce::roundToInt(r.getHeight()*scale));juce::Component::SafePointer<NativeSkin> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(anchor)).withMinimumWidth(juce::roundToInt(70*scale)),[safe,index](int result){if(safe&&result>=1&&result<=8){safe->begin(index);safe->set(index,juce::roundToInt((result-1)*(65536.0/7.0)));safe->end(index);}});}
void NativeSkin::mouseDown(const juce::MouseEvent&e){int i=parameterAt(e.position);if(e.mods.isRightButtonDown()){auto now=juce::Time::getMillisecondCounterHiRes();if(i>=0&&lastRightKnob==i&&now-lastRightTime<500){reset(i);lastRightKnob=-1;}else{lastRightKnob=i;lastRightTime=now;}return;}if(i==4||i==6||i==13){showCurveMenu(i);return;}if(i>=0){dragging=i;dragValue=value(i);dragY=e.position.y/scale;begin(i);}else{auto point=e.position/scale;if(juce::Rectangle<float>(340,267,55,47).contains(point))setCompressorView(point.y>=291);}}
void NativeSkin::mouseDrag(const juce::MouseEvent&e){if(dragging>=0)set(dragging,dragValue+juce::roundToInt((dragY-e.position.y/scale)*(e.mods.isShiftDown()?40.f:400.f)));}
void NativeSkin::mouseUp(const juce::MouseEvent&){if(dragging>=0){end(dragging);dragging=-1;}}
void NativeSkin::mouseDoubleClick(const juce::MouseEvent&e){int i=parameterAt(e.position);if(i>=0&&e.mods.isRightButtonDown())reset(i);}
void NativeSkin::mouseMove(const juce::MouseEvent&e){int i=parameterAt(e.position);if(i>=0&&callbacks.valueText)statusLabel.setText(callbacks.valueText(i),juce::dontSendNotification);}
void NativeSkin::mouseWheelMove(const juce::MouseEvent&e,const juce::MouseWheelDetails&w){int i=parameterAt(e.position);if(i>=0){if(i==4||i==6||i==13){if(juce::approximatelyEqual(w.deltaY,0.f))return;int current=juce::jlimit(0,7,juce::roundToInt(value(i)*(7.f/65536.f)));int next=juce::jlimit(0,7,current+(w.deltaY>0?1:-1));if(next!=current){begin(i);set(i,juce::roundToInt(next*(65536.0/7.0)));end(i);}return;}begin(i);set(i,value(i)+juce::roundToInt(w.deltaY*(e.mods.isShiftDown()?500.f:5000.f)));end(i);}}
NativeEditor::NativeEditor(juce::AudioProcessor&p,Callbacks c):AudioProcessorEditor(p),skin(c){const float initialScale=juce::jlimit(.6f,2.f,c.getScale?c.getScale():1.f);addAndMakeVisible(skin);setResizable(true,true);setResizeLimits(335,238,1116,794);getConstrainer()->setFixedAspectRatio(558./397.);setSize(juce::roundToInt(558*initialScale),juce::roundToInt(397*initialScale));}
void NativeEditor::resized(){skin.setBounds(getLocalBounds());}
}
