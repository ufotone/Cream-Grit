#include "../src/cream-grit/cream_unit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

int main(){
  int failures=0;
  auto check=[&](bool ok,const char* name){std::printf("%s %s\n",ok?"PASS":"FAIL",name);failures+=!ok;};
#ifdef CREAM_GRIT_MASTER
  check(cream::kUiCount==18&&cream::DSP::kAudioBytes==34816,"MASTER has 18 controls and no chorus delay buffer");
  return failures?1:0;
#else
  static_assert(cream::kRingOnAmount==15&&cream::kRingOnHz==2,"slow subtle hardware preset");
  constexpr int frames=48000*10,window=480;
  std::vector<float> in(frames*2),out(in.size());
  for(int n=0;n<frames;++n)in[2*n]=in[2*n+1]=static_cast<float>(.2*std::sin(6.28318530718*1000*n/48000.));
  auto d=std::unique_ptr<cream::DSP>(new cream::DSP);
  int p[cream::kCount];std::copy(cream::kDefault,cream::kDefault+cream::kCount,p);
  p[0]=p[2]=p[8]=0;p[cream::kRing]=cream::kRingOnAmount;p[cream::kRingHz]=cream::kRingOnHz;
  d->set(p);d->reset();d->process(in.data(),out.data(),frames);
  double low=2,high=0,total=0;std::vector<double> envelope;
  for(int n=48000*4;n<frames;n+=window){
    double power=0;for(int i=0;i<window;++i)power+=double(out[2*(n+i)])*out[2*(n+i)];
    const double gain=std::sqrt(power/window)/(.2/std::sqrt(2.));
    envelope.push_back(gain);low=std::min(low,gain);high=std::max(high,gain);total+=gain;
  }
  const double mean=total/envelope.size(),depth=(high-low)/(high+low);
  auto modulation=[&](double hz){double re=0,im=0;for(size_t i=0;i<envelope.size();++i){double a=6.28318530718*hz*(i+.5)*.01;re+=(envelope[i]-mean)*std::cos(a);im-=(envelope[i]-mean)*std::sin(a);}return 2*std::sqrt(re*re+im*im)/envelope.size();};
  std::printf("RING: gain %.4f..%.4f, average %.4f, depth %.2f%%, 2Hz envelope %.4f\n",low,high,mean,depth*100,modulation(2));
  check(depth>.10&&depth<.18&&low>.80&&high<1.20,"RING stays gently modulated at about 15% depth");
  check(modulation(2)>.10&&modulation(2)>5*modulation(1)&&modulation(2)>5*modulation(4),"RING modulation cycle is 2Hz (half a second)");
  check(mean>.95&&mean<1.05,"slow loudness compensation keeps mean level near unity");
  auto unit=std::unique_ptr<Delay>(new Delay);uint8_t index=0;
  for(uint8_t i=0;i<cream::kUiCount;++i)if(cream::kUiMap[i]==cream::kRing)index=i;
  unit->LoadPreset(0);unit->setParameter(0,0);unit->setParameter(2,0);unit->setParameter(8,0);unit->setParameter(index,1);
  unit_runtime_desc_t desc={};desc.samplerate=48000;desc.input_channels=desc.output_channels=2;unit->Init(&desc);
  std::vector<float> actual(in.size());unit->Process(in.data(),actual.data(),frames);
  check(actual==out,"hardware RING toggle selects exactly 15% and 2Hz");
  p[cream::kRing]=p[cream::kRingHz]=0;d->set(p);d->reset();d->process(in.data(),out.data(),frames);
  check(in==out,"RING OFF preserves audio exactly");
  return failures?1:0;
#endif
}
