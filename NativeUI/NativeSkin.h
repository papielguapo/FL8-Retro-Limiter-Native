#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <functional>
#include "../Source/AnalyzerData.h"

namespace fl8ui {
struct Callbacks {
 // Parameters use the same normalized 0..65536 range as the original FL SDK.
 std::function<int(int)> getParameter;
 std::function<void(int,int)> setParameter;
 std::function<void(int)> beginGesture,endGesture;
 std::function<int()> getQuality,getBits;
 std::function<void(int)> setQuality,setBits;
 std::function<double()> getSampleRate;
 std::function<int()> getLatency;
 std::function<float()> getScale;
 std::function<void(float)> setScale;
 std::function<bool()> getCompressorView;
 std::function<void(bool)> setCompressorView;
 std::function<void(Trace&)> readTrace;
 std::function<int()> getZoom,getDisplayFlags;
 std::function<void(int)> setZoom,setDisplayFlags;
 std::function<bool()> getPaused;
 std::function<void(bool)> setPaused;
 std::function<juce::String(int)> valueText;
 std::function<bool()> getFooterVisible;
 std::function<void(bool)> setFooterVisible;
};

class NativeSkin final:public juce::Component,private juce::Timer {
public:
 static constexpr int logicalWidth=558,logicalHeight=397;
 explicit NativeSkin(Callbacks);
 ~NativeSkin()override;
 void paint(juce::Graphics&)override;
 void resized()override;
 void mouseDown(const juce::MouseEvent&)override;
 void mouseUp(const juce::MouseEvent&)override;
 void mouseDrag(const juce::MouseEvent&)override;
 void mouseDoubleClick(const juce::MouseEvent&)override;
 void mouseMove(const juce::MouseEvent&)override;
 void mouseExit(const juce::MouseEvent&)override;
 void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&)override;
 bool assetsLoaded()const;
 void setCompressorView(bool);
 bool getCompressorView()const{return compressorView;}
 bool isPaused()const{return paused;}
 int getDisplayFlags()const{return displayFlags;}
 int getZoom()const{return zoom;}
 bool isFooterVisible()const{return footerVisible;}
 void setFooterVisible(bool);
 std::function<void(bool)> onFooterVisibilityChanged;
 juce::String getReadout()const;
 bool applyValueText(int,const juce::String&);
 bool isTransferCurveVisible()const;
 static const std::array<int,18> defaults;
private:
 void timerCallback()override;
 int parameterAt(juce::Point<float>)const;
 bool shown(int)const;
 void set(int,int);void reset(int);void resetZero(int);void begin(int);void end(int);
 int value(int)const;
 void drawTrace(juce::Graphics&);
 void showCurveMenu(int);
 void changeZoom(int);
 void showValue(int);
 juce::Rectangle<float> valueBox()const;
 void showParameterMenu(int);
 void editValue(int);
 void requestEdit(int);
 void finishInlineEdit(bool commit,bool focusLost=false);
 void positionValueEditor();
 Callbacks callbacks;
 juce::Component footer;
 juce::ComboBox quality,bits;
 juce::Label qualityLabel,bitsLabel,rateLabel,statusLabel;
 struct InlineValueEditor final:juce::TextEditor {
  bool keyPressed(const juce::KeyPress& key)override {
   if(key.isKeyCode(juce::KeyPress::returnKey)){if(onReturnKey)onReturnKey();return true;}
   if(key.isKeyCode(juce::KeyPress::escapeKey)){if(onEscapeKey)onEscapeKey();return true;}
   return juce::TextEditor::keyPressed(key);
  }
 } valueEditor;
 int editingKnob=-1;
 juce::String editInitialText;
 double curveAdjustUntil=0;
 juce::Image limiterSkin,compressorSkin,cleanSkin;
 std::array<juce::Image,18> knobs;std::array<juce::Image,6> analyzerControls;int curveMenuGeneration=0;
 Trace trace;
 int zoom=50,displayFlags=15,zoomDragValue=50;
 bool paused=false,zoomDragging=false,graphHover=false;
 juce::Point<float> graphMouse;
 int dragging=-1,dragValue=0;
 float dragY=0,scale=1;
 bool compressorView=false,syncing=false;
 bool footerVisible=true;
 int readoutKnob=-1,hoveredKnob=-1;
 double readoutUntil=0;
 double lastRightTime=0;int lastRightKnob=-1;
};

// Optional ready-to-use AudioProcessorEditor. It owns no DSP, worker, DLL,
// shared memory, native child window or original plugin instance.
class NativeEditor final:public juce::AudioProcessorEditor {
public:
 NativeEditor(juce::AudioProcessor&,Callbacks);
 void resized()override;
 void paint(juce::Graphics& g)override{g.fillAll(juce::Colour(0xff353e40));}
 NativeSkin& getSkin(){return skin;}
private:
 void updateFooterSize(bool);
 NativeSkin skin;
};
}
