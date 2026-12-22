#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cream {
class SimpleChorus {
 public:
  static constexpr uint32_t kFrames=1024,kMask=kFrames-1,kBytes=kFrames*2*sizeof(int16_t);
  void reset(){write_=valid_=0;phase_=ready_=0;idle_=true;}
  float readiness()const{return ready_;}
  void tick(const float* in,float* out,float rate,float depth,bool enabled){
    if(!enabled){if(!idle_)reset();out[0]=out[1]=0;return;}
    idle_=false;
    for(int c=0;c<2;++c){
      const float s=std::max(-2.f,std::min(2.f,in[c]))*16383.5f;
      buffer_[write_*2+c]=static_cast<int16_t>(s+(s>=0?.5f:-.5f));
    }
    if(valid_<kFrames)++valid_;
    for(int c=0;c<2;++c){
      float p=phase_+.25f*c;if(p>=1)p-=1;
      if(p>=.5f)p-=1;
      const float t=4*p,mod=t*(2-std::fabs(t));
      const float delay=576.f+336.f*depth*mod;
      float pos=static_cast<float>(write_)-delay;if(pos<0)pos+=kFrames;
      if(pos>=kFrames)pos-=kFrames;
      const uint32_t i=static_cast<uint32_t>(pos);const float f=pos-i,a=sample(i,c);
      out[c]=a+f*(sample((i+1)&kMask,c)-a);
    }
    write_=(write_+1)&kMask;
    phase_+=rate/48000.f;if(phase_>=1)phase_-=1;
    if(valid_>=915)ready_+=.0020811647f*(1-ready_);
  }
 private:
  float sample(uint32_t i,int c)const{return valid_==kFrames||i<valid_?buffer_[i*2+c]*(2.f/32767.f):0.f;}
  int16_t buffer_[kFrames*2];
  uint32_t write_=0,valid_=0;
  float phase_=0,ready_=0;
  bool idle_=true;
};
}
