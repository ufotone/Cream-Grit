#include "../src/cream-grit/cream_unit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
using Audio=std::vector<float>;
static Audio render(const Audio& in,int amount,int block=64){
  auto d=std::unique_ptr<cream::DSP>(new cream::DSP);int p[cream::kCount];std::copy(cream::kDefault,cream::kDefault+cream::kCount,p);
  p[0]=p[2]=p[8]=0;p[cream::kTape]=amount;d->set(p);d->reset();Audio out(in.size());
  for(size_t n=0;n<in.size()/2;n+=block)d->process(&in[2*n],&out[2*n],std::min(size_t(block),in.size()/2-n));return out;
}
int main(){
  int failures=0;auto check=[&](bool ok,const char* s){std::printf("%s %s\n",ok?"PASS":"FAIL",s);failures+=!ok;};
  const int frames=48000*12;Audio in(frames*2),silence(in.size());
  for(int n=0;n<frames;++n)in[2*n]=in[2*n+1]=static_cast<float>(.2*std::sin(6.28318530718*1000*n/48000.));
  check(render(in,0)==in,"TAPE OFF is exact and adds no delay");
  check(render(silence,100)==silence,"TAPE does not generate sound on silence");
  auto full=render(in,100),half=render(in,50),light=render(in,10);
  check(full!=in&&full==render(in,100,37),"TAPE changes sound and is callback-size independent");
  check(full==render(in,100),"TAPE resets reproducibly");
  auto pitch=[&](const Audio& a){std::vector<double> cents;double last=-1;
    for(int n=48000*2;n<frames;++n)if(a[2*(n-1)]<=0&&a[2*n]>0){double before=a[2*(n-1)],after=a[2*n];double at=n-1-before/(after-before);if(last>0)cents.push_back(1200*std::log2(48./(at-last)));last=at;}return cents;};
  auto c=pitch(full),h=pitch(half);double power=0,halfPower=0,mean=0,peak=0;
  for(double x:c){power+=x*x;mean+=x;peak=std::max(peak,std::fabs(x));}for(double x:h)halfPower+=x*x;
  const double rms=std::sqrt(power/c.size()),halfRms=std::sqrt(halfPower/h.size());
  std::printf("TAPE pitch: rms %.3f cents, peak %.3f cents, mean %.3f cents; 50%% rms %.3f\n",rms,peak,mean/c.size(),halfRms);
  check(rms>23&&rms<27&&peak>40&&peak<55&&std::fabs(mean/c.size())<1,"full-depth wow/flutter produces strong pitch wander, not merely amplitude");
  check(halfRms>rms*.40&&halfRms<rms*.60,"TAPE amount controls pitch-wander depth");
  auto lightCents=pitch(light);double lightPower=0;for(double x:lightCents)lightPower+=x*x;
  const double lightRms=std::sqrt(lightPower/lightCents.size());
  std::printf("TAPE 10%% pitch RMS %.3f cents (previous 40%%: about 2.48 cents)\n",lightRms);
  check(lightRms>2.35&&lightRms<2.65&&lightRms/rms>.09&&lightRms/rms<.11,"new 10% matches previous 40% pitch-depth calibration");
  check(cream::TapeWow::kBytes==2048,"TAPE has 2KiB for full-depth delay excursion");
  bool stereo=true,finite=true;double energy=0,source=0;
  for(size_t n=0;n<full.size()/2;++n){stereo&=full[2*n]==full[2*n+1];finite&=std::isfinite(full[2*n]);if(n>48000){energy+=double(full[2*n])*full[2*n];source+=double(in[2*n])*in[2*n];}}
  check(stereo&&finite&&std::fabs(std::sqrt(energy/source)-1)<.015,"transport preserves mono image and mean signal level");
  auto d=std::unique_ptr<cream::DSP>(new cream::DSP);int p[cream::kCount];std::copy(cream::kDefault,cream::kDefault+cream::kCount,p);p[0]=p[2]=p[8]=0;p[cream::kTape]=100;d->set(p);d->reset();Audio a=in;d->process(a.data(),a.data(),frames);check(a==full,"TAPE supports in-place audio");
  p[cream::kTape]=0;d->set(p);d->process(in.data(),a.data(),frames);check(std::equal(a.end()-96000,a.end(),in.end()-96000),"TAPE fades back to exact bypass on disable");
  d->reset();d->process(silence.data(),a.data(),frames);check(a==silence,"reset invalidates tape buffer and stale audio");
  auto u=std::unique_ptr<Delay>(new Delay);int index=-1;for(uint8_t i=0;i<cream::kUiCount;++i)if(cream::kUiMap[i]==cream::kTape)index=i;
  check(index>=0&&u->getParameterValue(static_cast<uint8_t>(index))==0,"TAPE is exposed and initially OFF");
  std::printf("TAPE buffer: %u bytes, full DSP: %zu bytes\n",cream::TapeWow::kBytes,sizeof(cream::DSP));return failures?1:0;
}
