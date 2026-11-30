#pragma once
#include <atomic>
#include "unit.h"
#include "cream_space_dsp.h"

class Space {
 public:
  Space(){for(int i=0;i<creamspace::kCount;++i)params_[i].store(creamspace::kWide[i]);}
  int8_t Init(const unit_runtime_desc_t* d){
    if(d->samplerate!=48000)return k_unit_err_samplerate;
    if(d->input_channels!=2||d->output_channels!=2)return k_unit_err_geometry;
    Reset();return k_unit_err_none;
  }
  void Teardown(){}
  void Reset(){sync();dsp_.reset();}
  void Resume(){Reset();}
  void Suspend(){}
  void Process(const float* in,float* out,size_t frames){sync();dsp_.process(in,out,frames);}
  void setParameter(uint8_t i,int32_t v){if(i<creamspace::kCount)params_[i].store(std::max(creamspace::kMin[i],std::min(creamspace::kMax[i],int(v))),std::memory_order_relaxed);}
  int32_t getParameterValue(uint8_t i)const{return i<creamspace::kCount?params_[i].load(std::memory_order_relaxed):0;}
  void SetTempo(uint32_t t){if(t)tempo_.store(t,std::memory_order_relaxed);}
  const char* getParameterStrValue(uint8_t i,int32_t v)const{return i==creamspace::kNote?cream::SyncEcho::noteName(v):nullptr;}
  const uint8_t* getParameterBmpValue(uint8_t,int32_t)const{return nullptr;}
  void LoadPreset(uint8_t i){if(i)return;for(int k=0;k<creamspace::kCount;++k)params_[k].store(creamspace::kWide[k],std::memory_order_relaxed);}
  uint8_t getPresetIndex()const{return 0;}
  static const char* getPresetName(uint8_t i){return i==0?"Wide Space":nullptr;}
 private:
  void sync(){
    int p[creamspace::kCount];bool changed=!configured_;
    for(int i=0;i<creamspace::kCount;++i){p[i]=params_[i].load(std::memory_order_relaxed);changed|=p[i]!=cached_[i];cached_[i]=p[i];}
    if(changed){dsp_.set(p);configured_=true;}
    const uint32_t t=tempo_.load(std::memory_order_relaxed);if(t!=cachedTempo_){dsp_.setTempo(t*(1.f/65536.f));cachedTempo_=t;}
  }
  std::atomic<int32_t> params_[creamspace::kCount];
  std::atomic<uint32_t> tempo_{120u<<16};
  int cached_[creamspace::kCount]={};uint32_t cachedTempo_=0;bool configured_=false;
  creamspace::DSP dsp_;
};
