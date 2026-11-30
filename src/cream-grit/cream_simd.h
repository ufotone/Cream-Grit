#pragma once
#include <cstddef>
#if (defined(__ARM_NEON) || defined(__ARM_NEON__)) && !defined(CREAM_FORCE_SCALAR)
#include <arm_neon.h>
#define CREAM_HAS_NEON 1
#else
#define CREAM_HAS_NEON 0
#endif

namespace cream {
inline void smoothParameters(float* state,const float* target,std::size_t count,float slew){
  std::size_t i=0;
#if CREAM_HAS_NEON
  const float32x4_t a=vdupq_n_f32(slew);
  for(;i+4<=count;i+=4){
    const float32x4_t s=vld1q_f32(state+i);
    vst1q_f32(state+i,vaddq_f32(s,vmulq_f32(a,vsubq_f32(vld1q_f32(target+i),s))));
  }
#endif
  for(;i<count;++i)state[i]+=slew*(target[i]-state[i]);
}

// Four independent rows of the reverb's Hadamard feedback mix. Each row keeps
// the scalar addition order; only the independent lines are parallelized.
inline void mixFeedback4(const float* in,const float* gain,float* out){
  const float x=in[0],y=in[1],z=in[2],w=in[3];
#if CREAM_HAS_NEON
  static const float sy[4]={1,-1,1,-1},sz[4]={1,1,-1,-1},sw[4]={1,-1,-1,1};
  float32x4_t v=vaddq_f32(vdupq_n_f32(x),vmulq_f32(vdupq_n_f32(y),vld1q_f32(sy)));
  v=vaddq_f32(v,vmulq_f32(vdupq_n_f32(z),vld1q_f32(sz)));
  v=vaddq_f32(v,vmulq_f32(vdupq_n_f32(w),vld1q_f32(sw)));
  vst1q_f32(out,vmulq_f32(vmulq_f32(v,vdupq_n_f32(.5f)),vld1q_f32(gain)));
#else
  out[0]=.5f*(x+y+z+w)*gain[0];out[1]=.5f*(x-y+z-w)*gain[1];
  out[2]=.5f*(x+y-z-w)*gain[2];out[3]=.5f*(x-y-z+w)*gain[3];
#endif
}
}
