#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cream {
// Small variable-delay tape transport: 0.4 Hz wow and 7 Hz flutter change
// playback timing (pitch), not just amplitude. Fully bypassed at OFF.
class TapeWow {
 public:
  static constexpr uint32_t kFrames=512,kMask=kFrames-1,kBytes=kFrames*2*sizeof(int16_t);
  void reset(){write_=valid_=0;wow_=0.f;flutter_=.31f;mix_=0.f;idle_=true;}
  void tick(const float* in,float* out,float amount,bool enabled){
    if(!enabled&&(idle_||mix_<1.e-6f)){
      if(!idle_)reset();
      out[0]=in[0];out[1]=in[1];return;
    }
    idle_=false;
    for(int c=0;c<2;++c){
      const float v=std::max(-2.f,std::min(2.f,in[c]))*16383.5f;
      buffer_[write_*2+c]=static_cast<int16_t>(v+(v>=0.f?.5f:-.5f));
    }
    if(valid_<kFrames)++valid_;
    // 4x former pitch-wander depth: new 10% corresponds to former 40%.
    // Delay stays within 28.8..451.2 frames at full depth.
    const float depth=4.f*std::max(0.f,std::min(1.f,amount));
    const float delay=240.f+depth*(48.f*sine(wow_)+4.8f*sine(flutter_));
    const float goal=enabled&&valid_>=454?1.f:0.f;
    mix_+=.0020811647f*(goal-mix_);
    for(int c=0;c<2;++c)out[c]=in[c]+mix_*(read(delay,c)-in[c]);
    write_=(write_+1)&kMask;
    wow_+=.4f/48000.f;if(wow_>=1.f)wow_-=1.f;
    flutter_+=7.f/48000.f;if(flutter_>=1.f)flutter_-=1.f;
  }
 private:
  static float sine(float phase){
    float x=phase<.5f?phase:phase-1.f;
    if(x>.25f)x=.5f-x;
    if(x<-.25f)x=-.5f-x;
    x*=6.28318530718f;const float z=x*x;
    return x*(1.f+z*(-1.f/6.f+z*(1.f/120.f-z/5040.f)));
  }
  float sample(uint32_t i,int c)const{return valid_==kFrames||i<valid_?buffer_[i*2+c]*(2.f/32767.f):0.f;}
  float read(float delay,int c)const{
    float pos=static_cast<float>(write_)-delay;if(pos<0.f)pos+=kFrames;
    const uint32_t i=static_cast<uint32_t>(pos);const float f=pos-i,a=sample(i,c);
    return a+f*(sample((i+1)&kMask,c)-a);
  }
  int16_t buffer_[kFrames*2];
  uint32_t write_=0,valid_=0;
  float wow_=0.f,flutter_=.31f,mix_=0.f;
  bool idle_=true;
};
}
