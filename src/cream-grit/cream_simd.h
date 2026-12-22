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

}
