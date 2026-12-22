#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "space_simd.h"

namespace cream {
template<uint32_t N> class SpaceLine {
 public:
  void reset(){pos_=valid_=0;}
  float read()const{return valid_==N?data_[pos_]:0.f;}
  void write(float v){data_[pos_]=std::fabs(v)<1.e-15f?0.f:v;if(++pos_==N)pos_=0;if(valid_<N)++valid_;}
  float allpass(float in){const float y=read()-.5f*in;write(in+.5f*y);return y;}
 private:
  float data_[N];
  uint32_t pos_=0,valid_=0;
};

class SimpleReverb {
 public:
  static constexpr uint32_t kBytes=(719+887+1061+1277+149+211)*sizeof(float);
  void configure(float seconds,float damp){
    if(seconds!=decay_){
      const float lengths[4]={719,887,1061,1277};
      for(int i=0;i<4;++i)gainTarget_[i]=std::pow(.001f,lengths[i]/(24000.f*seconds));
      decay_=seconds;
    }
    if(damp!=damp_){
      const float cutoff=1200.f*std::pow(8500.f/1200.f,1.f-damp);
      filterTarget_=1.f-std::exp(-6.28318530718f*cutoff/24000.f);damp_=damp;
    }
  }
  void reset(){
    a_.reset();b_.reset();c_.reset();d_.reset();apL_.reset();apR_.reset();
    for(int i=0;i<4;++i){feedback_[i]=0;gain_[i]=gainTarget_[i];}
    for(int c=0;c<2;++c){highpass_[c]=0;pre_[c][0]=pre_[c][1]=0;previous_[c]=current_[c]=0;}
    filter_=filterTarget_;odd_=false;idle_=true;
  }
  void tick(const float* input,float* out,bool enabled){
    if(!enabled){if(!idle_)reset();out[0]=out[1]=0;return;}
    idle_=false;
    float in[2];
    for(int c=0;c<2;++c){
      const float hp=input[c]-lp(input[c],highpass_[c],.018158f);
      in[c]=lp(lp(hp,pre_[c][0],.544062f),pre_[c][1],.544062f);
    }
    if(!odd_){
      filter_+=.004158f*(filterTarget_-filter_);
      const float read[4]={a_.read(),b_.read(),c_.read(),d_.read()};
      for(int i=0;i<4;++i){lp(read[i],feedback_[i],filter_);gain_[i]+=.004158f*(gainTarget_[i]-gain_[i]);}
    const float x=feedback_[0],y=feedback_[1],z=feedback_[2],w=feedback_[3];
    float mixed[4];mixFeedback4(feedback_,gain_,mixed);
      const float l=apL_.allpass(in[0]),r=apR_.allpass(in[1]);
      a_.write(.35f*l+mixed[0]);
      b_.write(.35f*r+mixed[1]);
      c_.write(.247487f*(l+r)+mixed[2]);
      d_.write(.247487f*(l-r)+mixed[3]);
      previous_[0]=current_[0];previous_[1]=current_[1];
      current_[0]=.35f*(x+z-y);current_[1]=.35f*(y+w-z);
    }
    for(int c=0;c<2;++c)out[c]=odd_?.5f*(previous_[c]+current_[c]):previous_[c];
    odd_=!odd_;
  }
 private:
  static float lp(float x,float& state,float a){state+=a*(x-state);if(std::fabs(state)<1.e-20f)state=0;return state;}
  SpaceLine<719>a_;SpaceLine<887>b_;SpaceLine<1061>c_;SpaceLine<1277>d_;
  SpaceLine<149>apL_;SpaceLine<211>apR_;
  float feedback_[4]={},gain_[4]={},gainTarget_[4]={.8f,.8f,.8f,.8f};
  float highpass_[2]={},pre_[2][2]={},previous_[2]={},current_[2]={};
  float decay_=-1,damp_=-1,filter_=.5f,filterTarget_=.5f;
  bool odd_=false,idle_=true;
};
}
