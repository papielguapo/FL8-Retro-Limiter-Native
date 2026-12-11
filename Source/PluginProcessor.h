#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Bridge.h"
#include "FLResamplingEngine.h"
#include "AnalyzerData.h"
class RetroProcessor:public juce::AudioProcessor,private juce::AudioProcessorValueTreeState::Listener {
public:
 RetroProcessor();~RetroProcessor()override;
 void prepareToPlay(double,int)override;void releaseResources()override{}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&)override;
 bool isBusesLayoutSupported(const BusesLayout&)const override;
 juce::AudioProcessorEditor* createEditor()override;bool hasEditor()const override{return true;}
 const juce::String getName()const override{return "FL8 Retro Limiter Native";}
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}double getTailLengthSeconds()const override{return .6;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const juce::String getProgramName(int)override{return "Basic with limiter +5.46 dB";}void changeProgramName(int,const juce::String&)override{}
 void getStateInformation(juce::MemoryBlock&)override;void setStateInformation(const void*,int)override;
 bool ensureEngine();void syncControls();void showOriginal(void*);void hideOriginal();
 juce::AudioProcessorValueTreeState apvts;
 FL8Bridge bridge;
 std::atomic<double>rate{48000};
 std::atomic<float>level{0};
 std::atomic<float>editorScale{1.f};std::atomic<bool>compressorView{false};std::unique_ptr<juce::PropertiesFile>preferences;
 fl8ui::AnalyzerCapture analyzer;std::atomic<int>analyzerZoom{50},analyzerFlags{15};std::atomic<bool>analyzerPaused{false};std::atomic<bool>footerVisible{true};
private:
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
 void parameterChanged(const juce::String&,float)override;
 void sendChanges(fl8::Shared&);void updateLatency();
 std::atomic<uint32_t>dirty{(1u<<fl8::params)-1};
 std::atomic<int>desired[fl8::params]{};
 std::unique_ptr<FLResamplingEngine>resampler;
 int lastQuality=-1,lastBits=-1;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RetroProcessor)
};
