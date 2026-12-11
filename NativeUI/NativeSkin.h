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
};

class NativeSkin final:public juce::Component,private juce::Timer {
public:
 static constexpr int logicalWidth=558,logicalHeight=397;
 explicit NativeSkin(Callbacks);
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
 static const std::array<int,18> defaults;
private:
 void timerCallback()override;
 int parameterAt(juce::Point<float>)const;
 bool shown(int)const;
 void set(int,int);void reset(int);void begin(int);void end(int);
 int value(int)const;
 void drawTrace(juce::Graphics&);
 void showCurveMenu(int);
 void changeZoom(int);
 Callbacks callbacks;
 juce::Component footer;
 juce::ComboBox quality,bits;
 juce::Label qualityLabel,bitsLabel,rateLabel,statusLabel;
 juce::Image limiterSkin,compressorSkin,cleanSkin;
 std::array<juce::Image,18> knobs;
 Trace trace;
 int zoom=50,displayFlags=15,zoomDragValue=50;
 bool paused=false,zoomDragging=false,graphHover=false;
 juce::Point<float> graphMouse;
 int dragging=-1,dragValue=0;
 float dragY=0,scale=1;
 bool compressorView=false,syncing=false;
 double lastRightTime=0;int lastRightKnob=-1;
};

// Optional ready-to-use AudioProcessorEditor. It owns no DSP, worker, DLL,
// shared memory, native child window or original plugin instance.
class NativeEditor final:public juce::AudioProcessorEditor {
public:
 NativeEditor(juce::AudioProcessor&,Callbacks);
 void resized()override;
 NativeSkin& getSkin(){return skin;}
private:
 NativeSkin skin;
};
}
