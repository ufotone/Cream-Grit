#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "sync_echo.h"
#include "pitch_shift.h"
#include "vinyl_noise.h"
#include "tape_wow.h"
#include "cream_simd.h"
#ifdef CREAM_GRIT_MASTER
#include "../cream-grit-master/master_space.h"
#include "../cream-grit-master/random_pan.h"
#endif
namespace cream {
constexpr float kFs = 48000.f;
#ifdef CREAM_GRIT_MASTER
constexpr int kOrigCount = 24;
#else
constexpr int kOrigCount = 15;
#endif

constexpr int kCount=kOrigCount+6;
constexpr int kComp=kOrigCount, kPMode=kOrigCount+1, kRing=kOrigCount+2, kRingHz=kOrigCount+3, kVinyl=kOrigCount+4, kTape=kOrigCount+5;

static const int kMin[kCount] = {0,-24,0,0,150,6,0,-24,0,0,0,0,-36,0,0
#ifdef CREAM_GRIT_MASTER
,0,0,1,0,0,3,0,1,0
#endif
,0,0,0,0,0,0
};
static const int kMax[kCount] = {100,0,100,100,1200,16,100,6,100,100,8,85,24,100,1
#ifdef CREAM_GRIT_MASTER
,100,100,30,100,100,80,100,80,1
#endif
,100,1,50,230,100,100
};
static const int kDefault[kCount] = {65,0,40,55,350,12,30,0,10,0,5,25,0,100,1
#ifdef CREAM_GRIT_MASTER
,0,0,8,40,0,18,60,10,0
#endif
,0,0,0,0,0,0
};
static const int kDown[kCount] = {80,-13,40,50,350,12,35,0,10,0,5,25,0,100,1
#ifdef CREAM_GRIT_MASTER
,0,0,8,40,0,18,60,10,0
#endif
,0,0,0,0,0,0
};
#ifdef CREAM_GRIT_MASTER
static const int kWide[kCount]={45,-7,30,65,350,12,30,0,10,25,5,30,0,100,1,0,20,8,35,18,18,60,10,0,0,0,0,0,0,0};
static const int kWornTape[kCount]={45,-7,30,65,350,12,30,0,10,0,5,25,0,100,0,0,0,8,50,0,18,60,10,0,0,0,0,0,0,55};
static const int kDrift[kCount]={45,-7,30,65,350,12,30,0,10,25,5,30,0,100,1,60,20,8,35,18,18,60,10,0,0,0,0,0,0,0};
#endif
inline float pole(float hz) { return 1.f - std::exp(-6.28318530718f * hz / kFs); }
inline float saturate(float x) {
  x = std::max(-3.f, std::min(3.f, x));
  const float x2 = x*x;
  return x*(27.f+x2)/(27.f+9.f*x2);
}
inline float ceiling(float x) {
  const float a = std::fabs(x);
  if (a <= .85f) return x;
  const float d = a-.85f;
  const float y = .85f + .15f*d/(.15f+d);
  return x < 0.f ? -y : y;
}
struct Channel {
  float low[2] = {}, inputLP[2] = {}, outputLP[2] = {};
  float residualLP[4] = {};
  float previous = 0.f, held = 0.f;
  float noiseEnv = 0.f;
  float pitchHP[4]={};
};
class DSP {
 public:
  static constexpr uint32_t kAudioBytes=PitchShift::kBytes+TapeWow::kBytes
#ifdef CREAM_GRIT_MASTER
    +SimpleChorus::kBytes;
#else
    +SyncEcho::kBytes;
#endif
  DSP() { set(kDefault); reset(); }
  void set(const int* p) {
    int v[kCount];
    for (int i=0;i<kCount;++i) v[i]=std::max(kMin[i],std::min(kMax[i],p[i]));
    target_[0]=v[0]*.01f;
    target_[1]=(26040.f/kFs)*std::pow(2.f,v[1]/12.f);
    target_[2]=v[2]*.01f;
    target_[3]=pole(2200.f*std::pow(6.f,v[3]*.01f));
    target_[4]=pole(static_cast<float>(v[4]));
    target_[5]=std::pow(2.f,static_cast<float>(v[5]-1));
    target_[6]=1.f+4.f*v[6]*.01f;
    target_[7]=std::pow(10.f,v[7]/20.f);
    target_[8]=v[8]*.01f;
    target_[9]=v[9]*.01f;
    target_[10]=SyncEcho::noteBeats(v[10]);
    target_[11]=v[11]*.01f;
    target_[12]=std::pow(2.f,v[12]/12.f);
    target_[13]=v[13]*.01f;
    target_[14]=static_cast<float>(v[14]);
    pitch_.setRatio(target_[12]);
    target_[kComp]=v[kComp]*.01f;
    target_[kPMode]=static_cast<float>(v[kPMode]);
    target_[kRing]=v[kRingHz]>0?v[kRing]*.01f:0.f;  // RM-FREQ 0 = off
    target_[kRingHz]=static_cast<float>(v[kRingHz]);
    target_[kVinyl]=v[kVinyl]*.01f;
    target_[kTape]=v[kTape]*.01f;

#ifdef CREAM_GRIT_MASTER
    target_[15]=v[15]*.01f;
    target_[16]=v[16]*.01f;target_[17]=v[17]*.1f;target_[18]=v[18]*.01f;
    target_[19]=v[19]*.01f;target_[20]=v[20]*.1f;target_[21]=v[21]*.01f;
    // MASTER spatial returns live in the separate Cream Space unit.
    target_[22]=v[22]*.1f;target_[23]=static_cast<float>(v[23]);
#endif
  }
  void setTempo(float bpm) {
    if(bpm>0.f){bpm_=std::max(30.f,std::min(300.f,bpm));vinyl_.setTempo(bpm_);}
  }
  void reset() {
    for (auto &c: ch_) c=Channel{};
    phase_=0.f; envelope_=0.f;
    random_=0x2241200u;
    for(float &v:noiseFilter_) v=0.f;
    compEnv_=0.f;compGain_=1.f;compCounter_=0;ringPhase_=0.f;ringPowIn_=ringPowOut_=0.f;ringGain_=1.f;
    for(int i=0;i<kCount;++i) smooth_[i]=target_[i];
#ifndef CREAM_GRIT_MASTER
    echo_.setTiming(bpm_,target_[10]);echo_.reset();
#endif
    vinyl_.reset();tape_.reset();
    pitch_.reset();pitchActive_=target_[12]!=1.f&&target_[13]>0.f?1.f:0.f;
#ifdef CREAM_GRIT_MASTER
    chorus_.reset();pan_.reset();
#endif
  }
  void process(const float* in, float* out, std::size_t frames, std::size_t inputStride=2) {
    constexpr float slew = .0020811647f;
    const float attack=pole(1.f/(6.28318530718f*.012f));
    const float release=pole(1.f/(6.28318530718f*.140f));
    const float pre=pole(14000.f);
    const float fmHP=pole(2400.f), fmLP=pole(11500.f);
    const float noiseRelease=pole(1.f/(6.28318530718f*.080f));
    const float compAttack=pole(1.f/(6.28318530718f*.002f));
    const float compRelease=pole(1.f/(6.28318530718f*.090f));
    // Slow carriers need slow loudness tracking: an 8 ms tracker would cancel
    // the intended gentle tremolo at 2 Hz. Keep the VST/original fast path.
    const float ringSeconds=target_[kRingHz]<=10.f?.5f:.008f;
    const float ringPow=pole(1.f/(6.28318530718f*ringSeconds));
    const float ringGlide=pole(1.f/(6.28318530718f*.002f));
#ifndef CREAM_GRIT_MASTER
    echo_.setTiming(bpm_,target_[10]);
#endif
    for(std::size_t n=0;n<frames;++n) {
      smoothParameters(smooth_,target_,kCount,slew);
      const float grit=smooth_[0], inc=smooth_[1], body=smooth_[2];
      const float tone=smooth_[3], cross=smooth_[4], q=smooth_[5];
      const float drive=smooth_[6], gain=smooth_[7];
      float x[2]={in[inputStride*n],in[inputStride*n+1]}, lo[2], high[2];
      float wet[2];
      float pitchIn[2],air[2];
      for(int c=0;c<2;++c) {
        lo[c]=lp(lp(x[c],ch_[c].low[0],cross),ch_[c].low[1],cross);
        high[c]=x[c]-lo[c];
      }
      const float peak=std::max(std::fabs(lo[0]),std::fabs(lo[1]));
      envelope_+=(peak>envelope_?attack:release)*(peak-envelope_);
      const float over=std::max(0.f,envelope_-.18f);
      const float reduction=1.f/(1.f+3.f*over);
      const float lowGain=1.f+body*(1.28f*reduction-1.f);
      phase_+=inc;
      const bool tick=phase_>=1.f;
      if(tick) phase_-=1.f;
      const float fraction=tick?std::max(0.f,std::min(1.f,1.f-phase_/inc)):0.f;
      const float norm=.2f/saturate(.2f*drive);
      random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;
      const float white=(random_>>8)*(1.f/8388608.f)-1.f;
      const float radio=lp(white-lp(white,noiseFilter_[0],fmHP),noiseFilter_[1],fmLP);
      for(int c=0;c<2;++c) {
        Channel &s=ch_[c];
        const float limited=saturate(high[c]*drive)*norm;

        const float acquisition=lp(lp(limited,s.inputLP[0],pre),s.inputLP[1],pre);
        if(tick) {
          const float sample=s.previous+fraction*(acquisition-s.previous);
          s.held=std::floor(sample*q+.5f)/q;
        }
        s.previous=acquisition;
        const float dirty=lp(lp(s.held,s.outputLP[0],tone),s.outputLP[1],tone);

        float delta=dirty-high[c];
        for(int k=0;k<4;++k) delta-=lp(delta,s.residualLP[k],cross);
        const float level=std::fabs(x[c]);
        s.noiseEnv+=(level>s.noiseEnv?attack:noiseRelease)*(level-s.noiseEnv);
        if(s.noiseEnv<1.e-6f) s.noiseEnv=0.f;
        air[c]=.12f*smooth_[8]*s.noiseEnv*radio;
        const float y=x[c]+(lowGain-1.f)*lo[c]+grit*delta;
        wet[c]=y;
        const float hi=high[c]+grit*delta;
        pitchIn[c]=hi+smooth_[14]*(y-hi);
      }
      const float pitchGoal=target_[12]!=1.f&&target_[13]>0.f?1.f:0.f;
      pitchActive_+=slew*(pitchGoal-pitchActive_);
      if(pitchGoal==0.f&&pitchActive_<1.e-6f)pitchActive_=0.f;
      const bool pitchOn=pitchActive_>0.f;
      float shifted[2];pitch_.tick(pitchIn,shifted,smooth_[12],pitchOn, target_[kPMode]>.5f, inc);
      const float pitchMix=smooth_[13]*pitchActive_*pitch_.readiness();
      for(int c=0;c<2;++c) {
        float delta=shifted[c]-pitchIn[c],hiDelta=delta;
        if(pitchOn)for(float &s:ch_[c].pitchHP)hiDelta-=lp(hiDelta,s,cross);
        else for(float &s:ch_[c].pitchHP)s=0.f;
        wet[c]+=pitchMix*(hiDelta+smooth_[14]*(delta-hiDelta));
        wet[c]+=air[c];
      }
      if(target_[kComp]>0.f||smooth_[kComp]>1.e-6f) compress(wet,smooth_[kComp],compAttack,compRelease);
      if(target_[kRing]>0.f||smooth_[kRing]>1.e-6f) {
        // Ring-modulated copy added on top: wet *= 1 + m*carrier (m <= .5, never reaches silence).
        ringPhase_+=smooth_[kRingHz]/kFs;if(ringPhase_>=1.f)ringPhase_-=1.f;
        const float carrier=ringSine(ringPhase_);
        const float m=smooth_[kRing];
        float dry2=0.f,out2=0.f;
        for(int c=0;c<2;++c){dry2+=wet[c]*wet[c];wet[c]+=m*wet[c]*carrier;out2+=wet[c]*wet[c];}
        // Loudness compensation: the carrier makes the level pump at RM-FREQ (a tremolo).
        // Track average input/output power (500 ms for slow carriers, 8 ms
        // otherwise), preserving the slow movement while controlling mean level.
        ringPowIn_+=ringPow*(dry2-ringPowIn_);
        ringPowOut_+=ringPow*(out2-ringPowOut_);
        const float want=std::sqrt((ringPowIn_+1.e-9f)/(ringPowOut_+1.e-9f));
        ringGain_+=ringGlide*(std::max(.25f,std::min(4.f,want))-ringGain_);
        for(int c=0;c<2;++c)wet[c]*=ringGain_;
      } else {ringPowIn_=ringPowOut_=0.f;ringGain_=1.f;}
      if(target_[kVinyl]==0.f&&smooth_[kVinyl]<1.e-6f)smooth_[kVinyl]=0.f;
      float record[2];
      vinyl_.tick(record,smooth_[kVinyl],target_[kVinyl]>0.f||smooth_[kVinyl]>0.f);
#ifndef CREAM_GRIT_MASTER
      const bool enabled=target_[9]>0.f || smooth_[9]>1.e-6f;
#endif
#ifdef CREAM_GRIT_MASTER
      float mod[2],panned[2];
      const bool chorusOn=target_[16]>0.f||smooth_[16]>1.e-6f;
      chorus_.tick(wet,mod,smooth_[17],smooth_[18],chorusOn);
      for(int c=0;c<2;++c)wet[c]+=.35f*smooth_[16]*chorus_.readiness()*mod[c];

      pan_.tick(wet,panned,smooth_[15],smooth_[22],target_[23]>.5f,target_[15]>0.f||smooth_[15]>1.e-6f);
      float transport[2],transportOut[2];
      for(int c=0;c<2;++c)transport[c]=panned[c];
#else
      const float repeats=echo_.tick((wet[0]+wet[1])*.5f,smooth_[11],enabled);
      float transport[2],transportOut[2];
      for(int c=0;c<2;++c)transport[c]=wet[c]+smooth_[9]*repeats;
#endif
      tape_.tick(transport,transportOut,smooth_[kTape],target_[kTape]>0.f);
      for(int c=0;c<2;++c)out[2*n+c]=ceiling(gain*(transportOut[c]+record[c]));
    }
  }
 private:
  // Full-band, stereo-linked sampler-style squash: peak detector, threshold falls and
  // ratio rises with amount, auto makeup, then a soft saturation for punch.
  void compress(float* w,float amount,float attack,float release) {
    const float level=std::max(std::fabs(w[0]),std::fabs(w[1]));
    compEnv_+=(level>compEnv_?attack:release)*(level-compEnv_);
    // Envelope runs at 48 kHz; log/pow gain calculation runs at 12 kHz.
    if(compCounter_++ == 0) {
      const float db=20.f*std::log10(compEnv_+1.e-9f);
      const float threshold=-4.f-26.f*amount, slope=1.f-1.f/(1.f+11.f*amount), knee=6.f;
      const float over=db-threshold;
      float reduction=0.f;
      if(over>knee*.5f) reduction=over*slope;
      else if(over>-knee*.5f){const float t=over+knee*.5f;reduction=slope*t*t/(2.f*knee);}
      const float makeup=-threshold*slope*.55f;
      compGain_=std::pow(10.f,(makeup-reduction)*.05f);
    }
    compCounter_ &= 3;
    const float g=compGain_;
    const float drive=1.f+1.5f*amount;
    for(int c=0;c<2;++c){
      const float y=w[c]*g;
      w[c]=y+amount*(saturate(y*drive)/drive*1.15f-y);
    }
  }
  float compEnv_=0.f,ringPhase_=0.f,ringPowIn_=0.f,ringPowOut_=0.f,ringGain_=1.f;
  unsigned compCounter_=0;
  float compGain_=1.f;
  // Odd polynomial sine on [-pi/2,pi/2], max absolute error < 0.00016.
  static float ringSine(float phase) {
    float x=phase<.5f?phase:phase-1.f;
    if(x>.25f)x=.5f-x;
    if(x<-.25f)x=-.5f-x;
    x*=6.28318530718f;
    const float z=x*x;
    return x*(1.f+z*(-1.f/6.f+z*(1.f/120.f-z/5040.f)));
  }
  static float lp(float x,float &state,float a) {
    state+=a*(x-state);
    if(std::fabs(state)<1.e-20f) state=0.f;
    return state;
  }
  Channel ch_[2];
  float target_[kCount]={},smooth_[kCount]={};
  float phase_=0.f,envelope_=0.f;
  uint32_t random_=0x2241200u;
  float noiseFilter_[2]={};
  float bpm_=120.f;
#ifndef CREAM_GRIT_MASTER
  SyncEcho echo_;
#endif
#ifdef CREAM_GRIT_MASTER
  SimpleChorus chorus_;
  RandomPan pan_;
#endif
  PitchShift pitch_;
  VinylNoise vinyl_;
  TapeWow tape_;
  float pitchActive_=0.f;
};
}
