#include "../src/cream-grit/cream_simd.h"
#include "../src/cream-space/space_simd.h"
#include <cmath>
#include <cstdio>
int main(){
  float state[31],reference[31],target[31];
  for(int i=0;i<31;++i){state[i]=reference[i]=(i-15)*.033f;target[i]=.7f-i*.021f;}
  double error=0;
  for(int n=0;n<1000;++n){cream::smoothParameters(state,target,31,.0020811647f);for(int i=0;i<31;++i){reference[i]+=.0020811647f*(target[i]-reference[i]);error=std::fmax(error,std::fabs(double(state[i])-reference[i]));}}
  for(int n=0;n<1000;++n){float x[4]={n*.001f,-.32f,.27f,-n*.0007f},g[4]={.7f,.8f,.9f,.95f},v[4];cream::mixFeedback4(x,g,v);
    float q[4]={.5f*(x[0]+x[1]+x[2]+x[3])*g[0],.5f*(x[0]-x[1]+x[2]-x[3])*g[1],.5f*(x[0]+x[1]-x[2]-x[3])*g[2],.5f*(x[0]-x[1]-x[2]+x[3])*g[3]};for(int i=0;i<4;++i)error=std::fmax(error,std::fabs(double(v[i])-q[i]));}
  std::printf("%s SIMD arithmetic, NEON=%d max error %.9g\n",error<1e-6?"PASS":"FAIL",CREAM_HAS_NEON,error);return error<1e-6?0:1;
}
