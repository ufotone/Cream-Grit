#pragma once
#include <cstdint>

namespace cream {

// Procedural record surface noise. Independent of the audio/RADIO generator and
// added after the effects, before LEVEL. No sample storage or dynamic allocation.
class VinylNoise {
 public:
  // One virtual revolution = four quarter notes. The FX API supplies BPM,
  // not transport phase, so this follows tempo without claiming bar-head lock.
  void setTempo(float bpm) {
    if(bpm<30.f)bpm=30.f;
    if(bpm>300.f)bpm=300.f;
    phaseInc_=static_cast<uint32_t>(4294967296.0*bpm/(48000.0*60.0*4.0)+.5);
  }
  void reset() {
    random_=0x76696e79u;
    eventRandom_=0x6c703333u;phase_=0;schedule();
    surface_=dc_=side_=0.f;
    for(int c=0;c<2;++c)click_[c]=clickLP_[c]=0.f;
    idle_=true;
  }
  // Reports actual dust impulses, useful for measuring event density.
  bool tick(float* out,float amount,bool enabled) {
    if(!enabled) {
      if(!idle_)reset();
      out[0]=out[1]=0.f;
      return false;
    }
    idle_=false;
    const uint32_t a=next(),b=next();
    const float white=(a>>8)*(1.f/8388608.f)-1.f;
    const float stereo=(b>>8)*(1.f/8388608.f)-1.f;
    surface_+=.16f*(white-surface_);
    dc_+=.0013f*(surface_-dc_);
    side_+=.12f*(stereo-side_);
    const uint32_t before=phase_;phase_+=phaseInc_;
    if(phase_<before)schedule();
    bool eventNow=false;
    for(int i=0;i<2;++i)
      eventNow|=eventOn_[i]&&before<eventAt_[i]&&phase_>=eventAt_[i];
    // At most two opportunities per four-beat turn, 75% chance each, with
    // bounded timing jitter and at least 1.5 beats between adjacent events.
    if(eventNow) {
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
    return eventNow;
  }
 private:
  void schedule() {
    for(int i=0;i<2;++i){
      eventRandom_^=eventRandom_<<13;eventRandom_^=eventRandom_>>17;eventRandom_^=eventRandom_<<5;
      eventOn_[i]=(eventRandom_>>24)<192u;
      eventAt_[i]=(i?0x90000000u:0x10000000u)+((eventRandom_&0xffffffu)<<5);
    }
  }
  uint32_t next(){random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;return random_;}
  uint32_t random_=0x76696e79u;
  uint32_t eventRandom_=0x6c703333u,phase_=0,phaseInc_=44739u,eventAt_[2]={};
  bool eventOn_[2]={};
  float surface_=0.f,dc_=0.f,side_=0.f,click_[2]={},clickLP_[2]={};
  bool idle_=true;
};
}
