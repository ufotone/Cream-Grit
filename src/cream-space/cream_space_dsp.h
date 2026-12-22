#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include "../cream-grit/sync_echo.h"
#include "../cream-grit/cream_simd.h"
#include "../cream-grit/chorus.h"
#include "reverb.h"

namespace creamspace {
enum { kChorus,kEcho,kNote,kFeedback,kReverb,kDecay,kDamp,kLevel,kRate,kDepth,kCount };
static const int kMin[kCount]={0,0,0,0,0,3,0,-24,1,0};
static const int kMax[kCount]={100,100,8,85,100,80,100,6,30,100};
// Actual v0.7 hardware Wide Space settings, including its fixed chorus controls.
static const int kWide[kCount]={30,25,5,30,18,18,60,0,8,50};
class DSP {
 public:
  static constexpr uint32_t kAudioBytes=cream::SyncEcho::kBytes+cream::SimpleChorus::kBytes+cream::SimpleReverb::kBytes;
  DSP(){set(kWide);reset();}
  void set(const int* params){
    int p[kCount];for(int i=0;i<kCount;++i)p[i]=std::max(kMin[i],std::min(kMax[i],params[i]));
    for(int i=0;i<kCount;++i)target_[i]=p[i]*.01f;
    beats_=cream::SyncEcho::noteBeats(p[kNote]);
    target_[kDecay]=p[kDecay]*.1f;target_[kLevel]=std::pow(10.f,p[kLevel]/20.f);target_[kRate]=p[kRate]*.1f;
    reverb_.configure(target_[kDecay],target_[kDamp]);
  }
  void setTempo(float bpm){if(bpm>0.f)bpm_=std::max(30.f,std::min(300.f,bpm));}
  void reset(){for(int i=0;i<kCount;++i)smooth_[i]=target_[i];chorus_.reset();reverb_.reset();echo_.setTiming(bpm_,beats_);echo_.reset();}
  void process(const float* in,float* out,std::size_t frames){
    echo_.setTiming(bpm_,beats_);
    for(std::size_t n=0;n<frames;++n){
      cream::smoothParameters(smooth_,target_,kCount,.0020811647f);
      float wet[2]={in[2*n],in[2*n+1]},mod[2],chorusWet[2],space[2];
      chorus_.tick(wet,mod,smooth_[kRate],smooth_[kDepth],target_[kChorus]>0.f||smooth_[kChorus]>1.e-6f);
      for(int c=0;c<2;++c){chorusWet[c]=.35f*smooth_[kChorus]*chorus_.readiness()*mod[c];wet[c]+=chorusWet[c];}
      const float repeats=echo_.tick((wet[0]+wet[1])*.5f,smooth_[kFeedback],target_[kEcho]>0.f||smooth_[kEcho]>1.e-6f);
      reverb_.tick(wet,space,target_[kReverb]>0.f||smooth_[kReverb]>1.e-6f);
      // Send/return unit: do not duplicate the main dry signal.
      for(int c=0;c<2;++c)out[2*n+c]=ceiling(smooth_[kLevel]*(chorusWet[c]+smooth_[kEcho]*repeats+smooth_[kReverb]*space[c]));
    }
  }
 private:
  static float ceiling(float x){const float a=std::fabs(x);if(a<=.85f)return x;const float d=a-.85f;const float y=.85f+.15f*d/(.15f+d);return x<0.f?-y:y;}
  float target_[kCount]={},smooth_[kCount]={},bpm_=120.f,beats_=.5f;
  cream::SyncEcho echo_;
  cream::SimpleChorus chorus_;
  cream::SimpleReverb reverb_;
};
}
