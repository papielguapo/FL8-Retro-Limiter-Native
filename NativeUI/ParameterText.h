#pragma once
#include <juce_core/juce_core.h>
#include "../Source/NativeCoefficients.h"
#include <charconv>
namespace fl8ui {
inline juce::String parameterValueText(int index,int normalized){

 if(index<0||index>=18)return {};
 const int raw=fl8native::fromNormalized(index,normalized);
 juce::String text;
 if(index==9){float slope=fl8native::fromBits(FL8ExactTables::ratio[raw+1000][0]);text=raw>0?juce::String(1./slope,1)+":1":"1:"+juce::String(slope,1);}
 else if(index==10)text=juce::String(raw*.1,1)+" %";
 else if(index==4||index==6||index==13)text=juce::String(raw);
 else if(index==3||index==5||index==7||index==11||index==12||index==14||index==17){double ms=fl8native::fromBits(FL8ExactTables::milliseconds[raw]);if(index==5||index==12||index==17)ms*=2;text=juce::String(ms,2)+" ms";}
 else {double amplitude=(index==1||index==2)?fl8native::ceiling(raw):fl8native::volume(raw);if(index==8)amplitude=std::max(.001,amplitude);double db=amplitude>0?20*std::log10(amplitude):-INFINITY;text=std::isfinite(db)?(db>.005?"+":"")+juce::String(db,2)+" dB":"-inf dB";}
 return text;
}
inline juce::String parameterReadout(int index,int normalized){
 static constexpr const char* names[]={"GAIN","SAT","CEIL","ATT","ATT CURVE","REL","REL CURVE","AHEAD","THRESH","RATIO","KNEE","ATT","REL","CURVE","RMS","GATE GAIN","GATE THRESH","GATE REL"};
 return index>=0&&index<18?juce::String(names[index])+"  "+parameterValueText(index,normalized):juce::String();
}
inline juce::String parameterCopyText(int index,int normalized){int raw=fl8native::fromNormalized(index,normalized);if(index==4||index==6||index==13)return juce::String(raw);if(index==10)return juce::String(raw*.1,1)+" %";if(index==9){double slope=fl8native::fromBits(FL8ExactTables::ratio[raw+1000][0]);return raw>0?juce::String(1/slope,9)+":1":"1:"+juce::String(slope,9);}if(index==3||index==5||index==7||index==11||index==12||index==14||index==17){double ms=fl8native::fromBits(FL8ExactTables::milliseconds[raw]);if(index==5||index==12||index==17)ms*=2;return juce::String(ms,9)+" ms";}double amplitude=(index==1||index==2)?fl8native::ceiling(raw):fl8native::volume(raw);if(index==8)amplitude=std::max(.001,amplitude);return amplitude>0?juce::String(20*std::log10(amplitude),9)+" dB":"-inf dB";}
inline bool parseParameterValue(int index,juce::String text,int& normalized){
 if(index<0||index>=18)return false;
 text=text.trim().toLowerCase().replace(",",".").replace(juce::String::charToString(0x2212),"-");
 if(text.contains("  ")&&text.upToFirstOccurrenceOf("  ",false,false).containsAnyOf("abcdefghijklmnopqrstuvwxyz"))text=text.fromFirstOccurrenceOf("  ",false,false).trim();
 const bool time=index==3||index==5||index==7||index==11||index==12||index==14||index==17;
 const bool seconds=time&&text.endsWith("s")&&!text.endsWith("ms");
 text=text.replace("db","").replace("ms","").replace("%","");if(time)text=text.replace("s","");text=text.trim();
 auto number=[](juce::String text,double& v){text=text.trim();if(text.startsWithChar('+'))text=text.substring(1);const char* start=text.toRawUTF8();const char* end=start+std::strlen(start);auto result=std::from_chars(start,end,v);return result.ec==std::errc()&&result.ptr==end&&start!=end&&std::isfinite(v);};
 double value=0,target=0;
 if(index==9){if(text.containsChar(':')){double left=0,right=0;if(!number(text.upToFirstOccurrenceOf(":",false,false),left)||!number(text.fromFirstOccurrenceOf(":",false,false),right)||left<=0||right<=0)return false;target=right/left;}else{if(!number(text,value)||value<=0)return false;target=1/value;}}
 else {if(text=="-inf"||text=="-infinity"){if(time||index==10||index==4||index==6||index==13)return false;normalized=fl8native::toNormalized(index,0);return true;}if(!number(text,value))return false;if(index==10){normalized=fl8native::toNormalized(index,int(std::nearbyint(std::clamp(value,-100.,100.)*10)));return true;}if(index==4||index==6||index==13){normalized=fl8native::toNormalized(index,int(std::nearbyint(std::clamp(value,1.,8.))));return true;}if(time){target=std::max(0.,value*(seconds?1000:1));}else target=std::pow(10.,std::clamp(value,-300.,100.)/20.);}
 int best=fl8native::rawMin[index];double error=INFINITY;
 for(int raw=fl8native::rawMin[index];raw<=fl8native::rawMax[index];raw++){double candidate;if(index==9)candidate=fl8native::fromBits(FL8ExactTables::ratio[raw+1000][0]);else if(time){candidate=fl8native::fromBits(FL8ExactTables::milliseconds[raw]);if(index==5||index==12||index==17)candidate*=2;}else{candidate=(index==1||index==2)?fl8native::ceiling(raw):fl8native::volume(raw);if(index==8)candidate=std::max(.001,candidate);}double difference=std::abs(candidate-target);if(difference<error){error=difference;best=raw;}}
 normalized=fl8native::toNormalized(index,best);return true;
}
}
