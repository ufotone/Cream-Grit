#pragma once
#include <cstdint>

namespace cream {

// Procedural record surface noise. Independent of the audio/RADIO generator and
// added after the effects, before LEVEL. No sample storage or dynamic allocation.
class VinylNoise {
 public:
  void reset() {
    random_=0x76696e79u;
    surface_=dc_=side_=0.f;
    for(int c=0;c<2;++c)click_[c]=clickLP_[c]=0.f;
    idle_=true;
  }
  void tick(float* out,float amount,bool enabled) {
    if(!enabled) {
      if(!idle_)reset();
      out[0]=out[1]=0.f;
      return;
    }
    idle_=false;
    const uint32_t a=next(),b=next();
    const float white=(a>>8)*(1.f/8388608.f)-1.f;
    const float stereo=(b>>8)*(1.f/8388608.f)-1.f;
    surface_+=.16f*(white-surface_);
    dc_+=.0013f*(surface_-dc_);
    side_+=.12f*(stereo-side_);
    // About 20 small dust events per second at 48 kHz. Stereo-related rather
    // than hard-panned; squared amplitude favors quiet clicks over loud pops.
    if((a&0xffffu)<28u) {
      const float event=stereo*(.02f+.10f*stereo*stereo);
      click_[0]+=event;
      click_[1]+=event*(.65f+.35f*white);
    }
    const float gain=amount*amount;
    const float bed=.025f*(surface_-dc_);
    for(int c=0;c<2;++c) {
      click_[c]*=.90f;
      clickLP_[c]+=.45f*(click_[c]-clickLP_[c]);
      if(click_[c]<1.e-20f&&click_[c]>-1.e-20f)click_[c]=0.f;
      if(clickLP_[c]<1.e-20f&&clickLP_[c]>-1.e-20f)clickLP_[c]=0.f;
      out[c]=gain*(bed+(c?-.004f:.004f)*side_+clickLP_[c]);
    }
  }
 private:
  uint32_t next(){random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;return random_;}
  uint32_t random_=0x76696e79u;
  float surface_=0.f,dc_=0.f,side_=0.f,click_[2]={},clickLP_[2]={};
  bool idle_=true;
};
}
