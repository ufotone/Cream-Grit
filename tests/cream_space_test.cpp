#include "../src/cream-space/space_unit.h"
#include "reference/src/cream-grit/cream_dsp.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
int main(){
  int failures=0;auto check=[&](bool ok,const char* s){std::printf("%s %s\n",ok?"PASS":"FAIL",s);failures+=!ok;};
  constexpr int frames=96000;std::vector<float> in(frames*2),out(in.size()),reference(in.size()),blocked(in.size());
  for(int n=0;n<frames;++n){in[2*n]=static_cast<float>(.1*std::sin(n*.057595865));in[2*n+1]=static_cast<float>(.08*std::cos(n*.0863938));}
  auto d=std::unique_ptr<creamspace::DSP>(new creamspace::DSP);d->setTempo(93.25f);d->reset();d->process(in.data(),out.data(),frames);
  // Reconstruct the old hardware Wide Space return before routing changes.
  auto old=std::unique_ptr<creamref::DSP>(new creamref::DSP);
  int p[creamref::kCount]={0,0,0,55,350,12,0,0,0,25,5,30,0,100,0,0,30,8,50,18,18,60,10,0};
  old->set(p);old->setTempo(93.25f);old->reset();old->process(in.data(),reference.data(),frames);
  double difference=0;for(size_t i=0;i<in.size();++i)difference=std::max(difference,std::fabs(double(reference[i])-in[i]-out[i]));
  std::printf("Wide Space return vs original: max error %.9g\n",difference);
  check(difference<1e-6,"separate unit preserves original Wide Space wet algorithms and mix");
  d->reset();for(int n=0;n<frames;n+=37)d->process(&in[2*n],&blocked[2*n],std::min(37,frames-n));check(out==blocked,"Cream Space is independent of callback length");
  d->reset();auto inplace=in;d->process(inplace.data(),inplace.data(),frames);check(inplace==out,"Cream Space supports in-place processing");
  int controls[creamspace::kCount];std::copy(creamspace::kWide,creamspace::kWide+creamspace::kCount,controls);controls[0]=controls[1]=controls[4]=0;d->set(controls);d->reset();d->process(in.data(),out.data(),frames);
  check(std::all_of(out.begin(),out.end(),[](float x){return x==0;}),"return is wet-only; all amounts zero produce silence, not duplicated dry");
  std::copy(creamspace::kWide,creamspace::kWide+creamspace::kCount,controls);d->set(controls);d->reset();std::fill(in.begin(),in.end(),0.f);in[0]=in[1]=.2f;d->process(in.data(),out.data(),frames);
  double tail=0;for(size_t i=4800;i<out.size();++i)tail+=double(out[i])*out[i];check(out[0]==0&&tail>1e-7,"Wide Space produces spatial tails without direct dry leakage");
  auto u=std::unique_ptr<Space>(new Space);unit_runtime_desc_t desc={};desc.samplerate=48000;desc.input_channels=desc.output_channels=2;check(u->Init(&desc)==0,"REVERB stereo geometry initializes");desc.input_channels=4;check(u->Init(&desc)==k_unit_err_geometry,"REVERB rejects MASTER four-input geometry");
  bool defaults=true;for(uint8_t i=0;i<creamspace::kCount;++i)defaults&=u->getParameterValue(i)==creamspace::kWide[i];check(defaults,"Wide Space preset matches unit parameter defaults");
  u->SetTempo((93u<<16)+16384u);u->Reset();u->Process(in.data(),reference.data(),frames);check(reference==out,"Q16.16 host tempo reaches Cream Space echo");
  for(int i=0;i<creamspace::kCount;++i)controls[i]=creamspace::kMax[i];d->set(controls);d->reset();for(float& x:in)x=4.f;d->process(in.data(),out.data(),frames);
  bool bounded=true;for(float x:out)bounded&=std::isfinite(x)&&std::fabs(x)<=1;check(bounded,"maximum spatial settings stay finite and bounded on hot input");
  std::printf("Cream Space: %u audio bytes, %zu total bytes\n",creamspace::DSP::kAudioBytes,sizeof(creamspace::DSP));return failures?1:0;
}
