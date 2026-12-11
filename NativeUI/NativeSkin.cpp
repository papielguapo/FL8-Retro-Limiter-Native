#include "NativeSkin.h"
#include "FL8NativeSkinData.h"
#include <cmath>
#include "OriginalRaster.h"
#include "ParameterText.h"
#include "OriginalCurve.h"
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
 setOpaque(true);footerVisible=!callbacks.getFooterVisible||callbacks.getFooterVisible();limiterSkin=load("LimiterSkin_png");compressorSkin=load("CompressorSkin_png");cleanSkin=load("CleanSkin_png");
 for(int i=0;i<18;i++)knobs[size_t(i)]=load(juce::String::formatted("Knob%02d_png",i));
 const char* controls[]={"Input","Output","Envelope","Levels","Pause","Zoom"};for(int i=0;i<6;i++)analyzerControls[size_t(i)]=load("Analyzer"+juce::String(controls[i])+"_png");
 addAndMakeVisible(footer);footer.setVisible(footerVisible);footer.setInterceptsMouseClicks(false,true);footer.setBounds(0,0,558,397);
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
bool NativeSkin::assetsLoaded()const{if(!limiterSkin.isValid()||!compressorSkin.isValid()||!cleanSkin.isValid())return false;for(auto&i:knobs)if(!i.isValid())return false;for(auto&i:analyzerControls)if(!i.isValid())return false;return true;}
int NativeSkin::value(int i)const{return juce::jlimit(0,65536,callbacks.getParameter?callbacks.getParameter(i):defaults[size_t(i)]);}
bool NativeSkin::shown(int i)const{if(i==0||i==1||i>=15)return true;return compressorView?(i>=8&&i<=14):(i>=2&&i<=7);}
void NativeSkin::paint(juce::Graphics&g){g.fillAll(juce::Colour(0xff353e40));g.saveState();g.addTransform(juce::AffineTransform::scale(scale));g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImageAt(compressorView?compressorSkin:limiterSkin,0,0);
 drawTrace(g);
 for(int bit=0;bit<4;bit++){const int state=(displayFlags>>bit)&1;g.drawImage(analyzerControls[size_t(bit)],7,42+13*bit,14,12,0,state*12,14,12);}
 g.drawImage(analyzerControls[4],5,21,18,18,0,(paused?1:0)*18,18,18);
 g.drawImage(analyzerControls[5],7,97,14,28,0,zoom*28,14,28);
 for(int i=0;i<18;i++)if(shown(i)&&value(i)!=defaults[size_t(i)]){auto r=bounds[size_t(i)];int frame=juce::jlimit(0,256,juce::roundToInt(value(i)*(256.f/65536.f)));g.drawImage(knobs[size_t(i)],r.getX(),r.getY(),r.getWidth(),r.getHeight(),0,frame*r.getHeight(),r.getWidth(),r.getHeight());}
 if(!footerVisible){auto button=limiterSkin.getClippedImage({490,284,24,24});g.drawImageTransformed(button,juce::AffineTransform::scale(1.f,-1.f).translated(490.f,308.f));}
 if(footerVisible){juce::ColourGradient gradient(juce::Colour(0xff596164),0,321,juce::Colour(0xff2e383a),0,397,false);g.setGradientFill(gradient);g.fillRect(0,321,558,76);g.setColour(juce::Colour(0xff87918e));g.drawHorizontalLine(321,0,558);}
 if(readoutKnob>=0&&(dragging>=0||hoveredKnob==readoutKnob||juce::Time::getMillisecondCounterHiRes()<readoutUntil)){auto box=valueBox();g.setColour(juce::Colour(0xf0182021));g.fillRoundedRectangle(box,3);g.setColour(juce::Colour(0xffe3e9de));g.setFont(juce::Font(juce::FontOptions(11.5f)));g.drawText(parameterValueText(readoutKnob,value(readoutKnob)),box,juce::Justification::centred);}
 g.restoreState();}
void NativeSkin::drawTrace(juce::Graphics&g){
 constexpr int width=492,height=145,left=33,top=25;
 if(!compressorView&&trace.count==0&&displayFlags==15&&value(0)==defaults[0]&&value(1)==defaults[1]&&value(2)==defaults[2]&&value(8)==defaults[8]&&value(16)==defaults[16])return;
 auto image=cleanSkin.getClippedImage({left,top,width,height}).createCopy();
 {juce::Image::BitmapData pixels(image,juce::Image::BitmapData::readWrite);OriginalRaster raster(pixels);
 auto raw=[&](int i){return fl8native::fromNormalized(i,value(i));};const int first=trace.count-width-2;
 auto waveform=[&](const auto& data,unsigned colour){for(int x=width-1;x>=0;x--){int i=first+x;if(i>=trace.count)continue;float here=plotY(i>=0?data[size_t(i)]:0.f)+.5f,newer=i+1>=0&&i+1<trace.count?plotY(data[size_t(i+1)])+.5f:here;raster.fill(x,newer,here,colour);}};
 if(displayFlags&1)waveform(trace.input,0x321a4d);
 if(displayFlags&2)waveform(trace.output,0x2d4812);
 if(displayFlags&8){if(raw(16)>0){float threshold=fl8native::volume(raw(16)),gain=fl8native::volume(raw(15));raster.levelRange(plotY(threshold),plotY(threshold*gain),0x221802);}if(raw(1)<1000)raster.levelRange(plotY(1),plotY(fl8native::ceiling(raw(1))),0x220202);raster.level(plotY(fl8native::ceiling(raw(2))),0x397200);if(compressorView||raw(8)<1000)raster.level(plotY(raw(8)<1000?fl8native::fromBits(FL8ExactTables::compThreshold[raw(8)][0]):fl8native::volume(raw(8))),0x005e72);raster.level(plotY(fl8native::volume(raw(0))),0x3e0977);}
 auto envelope=[&](const auto& high,const auto& low,unsigned colour,int alpha,bool additive){for(int x=width-1;x>=0;x--){int i=first+x;if(i>=trace.count)continue;int next=std::min(i+1,trace.count-1);raster.band(x,plotY(next>=0?low[size_t(next)]:0),plotY(i>=0?low[size_t(i)]:0),plotY(next>=0?high[size_t(next)]:0),plotY(i>=0?high[size_t(i)]:0),colour,alpha,additive);}};
 if(compressorView||(graphHover&&raw(8)<1000)){const auto curve=originalCurveSegments(raw(8),raw(9),raw(10));for(int x=0;x<originalCurveWidth;x++){const auto& c=curve[size_t(x)];raster.band(x,c.previousHigh,c.high,c.previousLow,c.low,originalCurveColour,c.opacity,true,2);}}
 if((displayFlags&4)&&raw(8)<1000)envelope(trace.rms,trace.rmsMin,0x133f48,256,true);
 if(displayFlags&4)envelope(trace.gain,trace.gainMin,0xffffff,200,false);
 }
 g.drawImageAt(image,left,top);

}
void NativeSkin::changeZoom(int z){zoom=juce::jlimit(0,100,z);if(callbacks.setZoom)callbacks.setZoom(zoom);repaint();}
void NativeSkin::resized(){scale=float(getWidth())/558.f;footer.setTransform(juce::AffineTransform::scale(scale));if(callbacks.setScale)callbacks.setScale(scale);}
void NativeSkin::timerCallback(){syncing=true;if(callbacks.getFooterVisible&&callbacks.getFooterVisible()!=footerVisible)setFooterVisible(callbacks.getFooterVisible());if(callbacks.getZoom)zoom=callbacks.getZoom();if(callbacks.getDisplayFlags)displayFlags=callbacks.getDisplayFlags();if(callbacks.getQuality)quality.setSelectedItemIndex(callbacks.getQuality(),juce::dontSendNotification);if(callbacks.getBits)bits.setSelectedItemIndex(callbacks.getBits(),juce::dontSendNotification);if(callbacks.getCompressorView)compressorView=callbacks.getCompressorView();if(!paused&&callbacks.readTrace){callbacks.readTrace(trace);trace.count=juce::jlimit(0,Trace::capacity,trace.count);}syncing=false;
 rateLabel.setText("DAW: "+juce::String(callbacks.getSampleRate?callbacks.getSampleRate():48000.,0)+" Hz",juce::dontSendNotification);if(!graphHover&&!(readoutKnob>=0&&(dragging>=0||hoveredKnob==readoutKnob||juce::Time::getMillisecondCounterHiRes()<readoutUntil)))statusLabel.setText("Fruity Loops Resampling  |  "+juce::String(callbacks.getLatency?callbacks.getLatency():0)+" muestras",juce::dontSendNotification);repaint();}
void NativeSkin::setFooterVisible(bool visible){if(footerVisible==visible)return;footerVisible=visible;footer.setVisible(visible);if(callbacks.setFooterVisible)callbacks.setFooterVisible(visible);if(onFooterVisibilityChanged)onFooterVisibilityChanged(visible);repaint();}
void NativeSkin::showValue(int i){if(i<0)return;readoutKnob=i;readoutUntil=juce::Time::getMillisecondCounterHiRes()+2000;statusLabel.setText(getReadout(),juce::dontSendNotification);repaint();}
juce::String NativeSkin::getReadout()const{return readoutKnob<0?juce::String():parameterValueText(readoutKnob,value(readoutKnob));}
juce::Rectangle<float> NativeSkin::valueBox()const{if(readoutKnob<0)return {};auto r=bounds[size_t(readoutKnob)];juce::Font font(juce::FontOptions(11.5f));float width=juce::jlimit(50.f,110.f,juce::GlyphArrangement::getStringWidth(font,parameterValueText(readoutKnob,value(readoutKnob)))+14.f);return {juce::jlimit(5.f,553.f-width,r.getCentreX()-width*.5f),float(r.getBottom()+2),width,18};}
int NativeSkin::parameterAt(juce::Point<float>position)const{if(readoutKnob>=0&&(dragging>=0||hoveredKnob==readoutKnob||juce::Time::getMillisecondCounterHiRes()<readoutUntil)&&valueBox().contains(position/scale))return readoutKnob;auto point=(position/scale).roundToInt();for(int i=0;i<18;i++)if(shown(i)&&bounds[size_t(i)].expanded(3).contains(point))return i;return -1;}
void NativeSkin::set(int i,int v){if(callbacks.setParameter)callbacks.setParameter(i,juce::jlimit(0,65536,v));showValue(i);repaint();}
void NativeSkin::begin(int i){if(callbacks.beginGesture)callbacks.beginGesture(i);}void NativeSkin::end(int i){if(callbacks.endGesture)callbacks.endGesture(i);}
void NativeSkin::reset(int i){begin(i);set(i,defaults[size_t(i)]);end(i);}
void NativeSkin::resetZero(int i){if(dragging==i){end(i);dragging=-1;}const int zeroRaw=(i==0||i==1||i==2||i==8||i==15||i==16)?1000:(i==4||i==6||i==13)?1:0;begin(i);set(i,fl8native::toNormalized(i,zeroRaw));end(i);}
void NativeSkin::setCompressorView(bool active){compressorView=active;if(callbacks.setCompressorView)callbacks.setCompressorView(active);repaint();}
void NativeSkin::showCurveMenu(int index){juce::PopupMenu menu;const int selected=juce::jlimit(0,7,juce::roundToInt(value(index)*(7.f/65536.f)));for(int choice=0;choice<8;choice++)menu.addItem(choice+1,juce::String(choice+1),true,choice==selected);const auto&r=bounds[size_t(index)];const juce::Rectangle<int> anchor(juce::roundToInt(r.getX()*scale),juce::roundToInt(r.getY()*scale),juce::roundToInt(r.getWidth()*scale),juce::roundToInt(r.getHeight()*scale));juce::Component::SafePointer<NativeSkin> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(anchor)).withMinimumWidth(juce::roundToInt(70*scale)),[safe,index](int result){if(safe&&result>=1&&result<=8){safe->begin(index);safe->set(index,juce::roundToInt((result-1)*(65536.0/7.0)));safe->end(index);}});}
bool NativeSkin::applyValueText(int i,const juce::String& text){int normalized=0;if(!parseParameterValue(i,text,normalized))return false;begin(i);set(i,normalized);end(i);return true;}
void NativeSkin::requestEdit(int i){if(dragging>=0){end(dragging);dragging=-1;}showValue(i);if(callbacks.editValueRequested)callbacks.editValueRequested(i);else editValue(i);}
void NativeSkin::editValue(int i){auto* dialog=new juce::AlertWindow("Edit value",juce::String(),juce::MessageBoxIconType::NoIcon,this);auto initial=parameterValueText(i,value(i)).upToFirstOccurrenceOf(" ",false,false);dialog->setColour(juce::AlertWindow::backgroundColourId,juce::Colour(0xff353e40));dialog->setColour(juce::AlertWindow::textColourId,juce::Colour(0xffdce6de));dialog->addTextEditor("value",initial);dialog->getTextEditor("value")->setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff202728));dialog->getTextEditor("value")->setColour(juce::TextEditor::textColourId,juce::Colour(0xffe3e9de));dialog->addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));juce::Component::SafePointer<NativeSkin> safe(this);juce::Component::SafePointer<juce::AlertWindow> window(dialog);dialog->enterModalState(true,juce::ModalCallbackFunction::create([safe,window,i](int result){if(result==1&&safe&&window){if(!safe->applyValueText(i,window->getTextEditorContents("value")))safe->statusLabel.setText("Valor no válido",juce::dontSendNotification);}}),true);}
void NativeSkin::showParameterMenu(int i){showValue(i);juce::PopupMenu menu;menu.addItem(1,"Reset");menu.addItem(2,"Copy value");menu.addItem(3,"Paste value");menu.addSeparator();menu.addItem(4,"Edit value...");menu.addItem(5,"Reset to template default");juce::Component::SafePointer<NativeSkin> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(bounds[size_t(i)].toFloat().transformedBy(juce::AffineTransform::scale(scale)).toNearestInt())),[safe,i](int result){if(!safe)return;if(result==1)safe->resetZero(i);else if(result==2)juce::SystemClipboard::copyTextToClipboard(parameterCopyText(i,safe->value(i)));else if(result==3){if(!safe->applyValueText(i,juce::SystemClipboard::getTextFromClipboard()))safe->statusLabel.setText("Valor no válido",juce::dontSendNotification);}else if(result==4)safe->requestEdit(i);else if(result==5)safe->reset(i);});}
void NativeSkin::mouseDown(const juce::MouseEvent&e){++curveMenuGeneration;auto point=e.position/scale;if(e.mods.isMiddleButtonDown()&&juce::Rectangle<float>(5,21,520,149).contains(point)){changeZoom(50);return;}if(e.mods.isLeftButtonDown()){
 if(juce::Rectangle<float>(5,21,18,18).contains(point)){displayFlags&=~1;if(callbacks.setDisplayFlags)callbacks.setDisplayFlags(displayFlags);repaint();return;}
 if(juce::Rectangle<float>(490,284,24,24).contains(point)){setFooterVisible(!footerVisible);return;}
 if(juce::Rectangle<float>(33,25,492,145).contains(point)){paused=!paused;if(callbacks.setPaused)callbacks.setPaused(paused);repaint();return;}
 for(int bit=0;bit<4;bit++)if(juce::Rectangle<float>(7,42.f+13*bit,14,12).contains(point)){displayFlags^=1<<bit;if(callbacks.setDisplayFlags)callbacks.setDisplayFlags(displayFlags);repaint();return;}
 if(juce::Rectangle<float>(7,97,14,28).contains(point)){zoomDragging=true;zoomDragValue=zoom;dragY=point.y;return;}}
 int i=parameterAt(e.position);if(e.mods.isMiddleButtonDown()){if(i>=0)resetZero(i);return;}if(e.mods.isRightButtonDown()){auto now=juce::Time::getMillisecondCounterHiRes();if(i>=0&&lastRightKnob==i&&now-lastRightTime<juce::MouseEvent::getDoubleClickTimeout()){resetZero(i);lastRightKnob=-1;}else{lastRightKnob=i;lastRightTime=now;if(i>=0){const int generation=curveMenuGeneration;juce::Component::SafePointer<NativeSkin> safe(this);juce::Timer::callAfterDelay(juce::MouseEvent::getDoubleClickTimeout()+20,[safe,i,generation]{if(safe&&safe->curveMenuGeneration==generation)safe->showParameterMenu(i);});}}return;}if(i==4||i==6||i==13){if(e.getNumberOfClicks()<2){const int generation=curveMenuGeneration;juce::Component::SafePointer<NativeSkin> safe(this);juce::Timer::callAfterDelay(juce::MouseEvent::getDoubleClickTimeout()+20,[safe,i,generation]{if(safe&&safe->curveMenuGeneration==generation)safe->showCurveMenu(i);});}return;}if(i>=0){graphHover=false;dragging=i;dragValue=value(i);dragY=e.position.y/scale;begin(i);showValue(i);}else{if(juce::Rectangle<float>(340,267,55,47).contains(point))setCompressorView(point.y>=291);}}
void NativeSkin::mouseDrag(const juce::MouseEvent&e){if(zoomDragging){changeZoom(zoomDragValue+juce::roundToInt((dragY-e.position.y/scale)*3));return;}if(dragging>=0)set(dragging,dragValue+juce::roundToInt((dragY-e.position.y/scale)*(e.mods.isShiftDown()?40.f:400.f)));}
void NativeSkin::mouseUp(const juce::MouseEvent&){zoomDragging=false;if(dragging>=0){end(dragging);dragging=-1;}}
void NativeSkin::mouseDoubleClick(const juce::MouseEvent&e){++curveMenuGeneration;int i=parameterAt(e.position);if(i>=0){if(e.mods.isRightButtonDown()||e.mods.isMiddleButtonDown())resetZero(i);else if(e.mods.isLeftButtonDown())requestEdit(i);}}
void NativeSkin::mouseExit(const juce::MouseEvent&){graphHover=false;hoveredKnob=-1;repaint();}
void NativeSkin::mouseMove(const juce::MouseEvent&e){hoveredKnob=-1;graphMouse=e.position/scale;graphHover=juce::Rectangle<float>(33,25,492,145).contains(graphMouse);if(graphHover){float amplitude=std::max(0.f,plotAmplitude(graphMouse.y-25));statusLabel.setText((amplitude>0?juce::String(20*std::log10(amplitude),1)+" dB":"-inf dB")+"  "+juce::String(amplitude,2),juce::dontSendNotification);repaint();return;}int i=parameterAt(e.position);hoveredKnob=i;if(i>=0)showValue(i);}
void NativeSkin::mouseWheelMove(const juce::MouseEvent&e,const juce::MouseWheelDetails&w){auto point=e.position/scale;if(juce::Rectangle<float>(7,25,518,145).contains(point)&&!juce::approximatelyEqual(w.deltaY,0.f)){changeZoom(zoom+(w.deltaY>0?5:-5));return;}int i=parameterAt(e.position);if(i>=0){if(i==4||i==6||i==13){if(juce::approximatelyEqual(w.deltaY,0.f))return;int current=juce::jlimit(0,7,juce::roundToInt(value(i)*(7.f/65536.f)));int next=juce::jlimit(0,7,current+(w.deltaY>0?1:-1));if(next!=current){begin(i);set(i,juce::roundToInt(next*(65536.0/7.0)));end(i);}return;}begin(i);set(i,value(i)+juce::roundToInt(w.deltaY*(e.mods.isShiftDown()?500.f:5000.f)));end(i);}}
NativeEditor::NativeEditor(juce::AudioProcessor&p,Callbacks c):AudioProcessorEditor(p),skin(c){setOpaque(true);const float initialScale=juce::jlimit(.6f,2.f,c.getScale?c.getScale():1.f);addAndMakeVisible(skin);setResizable(true,true);skin.onFooterVisibilityChanged=[this](bool visible){updateFooterSize(visible);};const int h=skin.isFooterVisible()?397:321;setResizeLimits(335,juce::roundToInt(335.*h/558),1116,2*h);getConstrainer()->setFixedAspectRatio(558./h);setSize(juce::roundToInt(558*initialScale),juce::roundToInt(h*initialScale));}
void NativeEditor::updateFooterSize(bool visible){const int h=visible?397:321;const int width=getWidth();setResizeLimits(335,juce::roundToInt(335.*h/558),1116,2*h);getConstrainer()->setFixedAspectRatio(558./h);setSize(width,juce::roundToInt(width*h/558.));}
void NativeEditor::resized(){skin.setBounds(getLocalBounds());}
}
