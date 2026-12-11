#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Protocol.h"
#include "NativeSettingsAdapter.h"
#include <atomic>
// In-process adapter for state compatibility with 0.1. No worker, DLL loader,
// shared-memory mapping, event, Windows handle or child process is used.
class FL8Bridge {
public:
 struct NoOp{template<typename T>void operator()(T&)const{}};
 FL8Bridge():shared(std::make_unique<fl8::Shared>()){synchronize();}
 bool start(juce::File={}){alive=true;return true;}
 void stop(){alive=false;}
 bool isAlive()const{return alive.load();}
 static constexpr bool isNative(){return true;}
 juce::String getError()const{return {};}
 int getValue(int i)const{return values[i].load();}
 int getLatency()const{return latency.load();}
 const fl8native::Engine::Display& getDisplay()const{return engine.getDisplay();}
 template<typename Before=NoOp,typename After=NoOp>bool call(fl8::Command command,Before before={},After after={}){
  const juce::ScopedLock guard(lock);if(!alive)return false;before(*shared);uint32_t mask=shared->mask;shared->mask=0;
  if(mask){auto raw=coefficients.raw;for(int i=0;i<18;i++)if(mask&(1u<<i))raw[i]=fl8native::fromNormalized(i,shared->desired[i]);coefficients.update(rate,raw);engine.update(fl8native::toDspSettings(coefficients),rate,(mask&((1u<<3)|(1u<<4)|(1u<<7)|(1u<<14)))!=0,coefficients.gateReset);synchronize();}
  shared->status=1;
  switch(command){
  case fl8::Prepare:rate=static_cast<int>(shared->sampleRate);coefficients.update(rate,coefficients.raw);engine.configure(fl8native::toDspSettings(coefficients),rate);synchronize();break;
  case fl8::Render:if(shared->frames>fl8::maxFrames)return false;engine.process(&shared->input[0][0],&shared->output[0][0],int(shared->frames));break;
  case fl8::Flush:engine.reset();break;
  case fl8::GetState:{uint32_t magic=0x4e38464c;memcpy(shared->state,&magic,4);memcpy(shared->state+4,coefficients.raw.data(),72);shared->stateSize=76;break;}
  case fl8::SetState:if(shared->stateSize>=76){uint32_t marker;memcpy(&marker,shared->state,4);if(marker==0x4e38464c||marker==5){std::array<int,18>raw{};memcpy(raw.data(),shared->state+4,72);coefficients.update(rate,raw);engine.configure(fl8native::toDspSettings(coefficients),rate);synchronize();}}break;
  default:break;
  }
  after(*shared);return true;
 }
private:
 void synchronize(){for(int i=0;i<18;i++){shared->native[i]=coefficients.raw[i];shared->actual[i]=fl8native::toNormalized(i,coefficients.raw[i]);values[i]=shared->actual[i];}shared->latency=coefficients.delaySamples;latency=coefficients.delaySamples;}
 juce::CriticalSection lock;std::unique_ptr<fl8::Shared>shared;
 fl8native::NativeSettings coefficients;fl8native::Engine engine;int rate=48000;
 std::atomic<bool>alive{false};std::atomic<int>latency{96};std::atomic<int>values[18]{};
};
