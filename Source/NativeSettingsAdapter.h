#pragma once
#include "NativeCoefficients.h"
#include "NativeDsp.h"
namespace fl8native {
inline Settings toDspSettings(const NativeSettings&s){
 Settings r;r.delay=s.delaySamples;r.peakWindow=s.peakWindow;r.rmsWindow=s.rmsWindow;r.gain=s.gain;r.ceiling=s.ceiling;r.limiterCeiling=s.limiterCeiling;r.gateGain=s.gateGain;r.gateThreshold=s.gateThreshold;r.gateRelease=s.gateCoeff;r.compEnabled=s.compEnabled;r.softEnabled=s.softEnabled;r.compThreshold=s.compThreshold;r.compThresholdDb=s.compThresholdDb;r.compRatio=s.compRatio;r.compRatioMinusOne=s.compRatioMinusOne;r.knee=s.kneeWidth;r.kneeMultiplier=s.kneeScale;r.kneeInverse=s.kneeInverse;r.compMax=s.compThresholdSquared;r.kneeSign=s.kneeSign;r.saturationThreshold=s.softSaturation[0];r.saturationRange=s.softSaturation[1];r.saturationInverse=s.softSaturation[2];
 const auto copy=[](const std::vector<EnvStage>&src,std::vector<Stage>&dst){dst.clear();dst.reserve(src.size());for(const auto&e:src){Stage d;d.attack=e.attack;d.release=e.release;d.memory=e.memory;d.fixed=e.flag;dst.push_back(d);}};
 copy(s.attackStages,r.releaseStages);copy(s.compressorStages,r.compStages);copy(s.smoothingStages,r.smoothingStages);return r;
}
}
