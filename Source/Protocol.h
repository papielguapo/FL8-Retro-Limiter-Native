#pragma once
#include <cstdint>
namespace fl8 {
constexpr int params=18,maxFrames=8192,maxState=65536;
constexpr uint32_t magic=0x384c4652;
enum Command:uint32_t { Poll=1,Prepare,Render,GetState,SetState,ShowEditor,HideEditor,Flush,Quit,Capture,Mouse,Describe,SetDisplay };
#pragma pack(push,8)
struct Shared {
 uint32_t signature=magic,command=0,status=0,frames=0,sampleRate=48000,mask=0,stateSize=0;
 int32_t desired[params]{},actual[params]{},native[params]{};
 uint64_t parent=0,editor=0;
 int32_t latency=0,width=558,height=321;
 int32_t rectangles[params][5]{};
 uint32_t mouseMessage=0,mouseFlags=0;int32_t mouseX=0,mouseY=0,editIndex=0;
 char editText[128]{};
 char error[512]{},hint[256]{};
 float input[maxFrames][2]{},output[maxFrames][2]{};
 uint8_t state[maxState]{};
 uint32_t pixels[558*321]{};
};
#pragma pack(pop)
inline constexpr int initial[params]={42189,65504,32752,7304,14044,32765,14044,18885,65504,32752,32752,0,43684,0,4257,65504,0,27437};
inline constexpr const char* names[params]={"Gain","Soft saturation","Limiter ceiling","Limiter attack","Limiter attack curve","Limiter release","Limiter release curve","Limiter lookahead","Compressor threshold","Compressor ratio","Compressor knee","Compressor attack","Compressor release","Compressor curve","Compressor RMS","Gate gain","Gate threshold","Gate release"};
}
