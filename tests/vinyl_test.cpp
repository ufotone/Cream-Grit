#include "../src/cream-grit/cream_unit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <vector>

using Audio=std::vector<float>;
static int failures=0;
static void check(bool ok,const char* name){std::printf("%s %s\n",ok?"PASS":"FAIL",name);failures+=!ok;}
static double rms(const Audio& a){double e=0;for(float v:a)e+=double(v)*v;return std::sqrt(e/a.size());}
static Audio render(int amount,const Audio& in,int block=64,int level=0){
  auto d=std::unique_ptr<cream::DSP>(new cream::DSP);
  int p[cream::kCount];std::copy(cream::kDefault,cream::kDefault+cream::kCount,p);
  p[0]=p[2]=p[8]=0;p[7]=level;p[cream::kVinyl]=amount;
  d->set(p);d->reset();Audio out(in.size());
  for(size_t n=0;n<in.size()/2;n+=block)d->process(&in[2*n],&out[2*n],std::min(size_t(block),in.size()/2-n));
  return out;
}
static void little(std::ofstream& f,unsigned v,int bytes){for(int i=0;i<bytes;++i)f.put(static_cast<char>((v>>(8*i))&255));}
static void wav(const char* path,const Audio& a){
  std::ofstream f(path,std::ios::binary);f.write("RIFF",4);little(f,36+unsigned(a.size()*2),4);f.write("WAVEfmt ",8);little(f,16,4);little(f,1,2);little(f,2,2);little(f,48000,4);little(f,192000,4);little(f,4,2);little(f,16,2);f.write("data",4);little(f,unsigned(a.size()*2),4);
  for(float v:a){int q=static_cast<int>(std::max(-1.f,std::min(1.f,v))*32767.f);little(f,static_cast<unsigned>(q),2);}
}
int main(int argc,char** argv){
  constexpr int frames=48000*4;
  Audio silence(frames*2),tone(frames*2);
  for(int n=0;n<frames;++n)tone[2*n]=tone[2*n+1]=.2f*std::sin(n*.057595865f);
  check(render(0,silence)==silence,"VINYL zero preserves digital silence");
  check(render(0,tone)==tone,"VINYL zero preserves unity audio exactly");
  auto low=render(25,silence),mid=render(50,silence),high=render(100,silence);
  std::printf("VINYL RMS 25/50/100: %.2f / %.2f / %.2f dBFS\n",20*std::log10(rms(low)),20*std::log10(rms(mid)),20*std::log10(rms(high)));
  check(rms(low)>1e-7&&rms(low)<rms(mid)&&rms(mid)<rms(high),"sparse clicks have nonzero energy and amount is monotonic");
  double mean=0,energyL=0,energyR=0,cross=0;float peak=0;bool finite=true;
  for(size_t n=0;n<high.size()/2;++n){float l=high[2*n],r=high[2*n+1];mean+=l;energyL+=l*l;energyR+=r*r;cross+=l*r;peak=std::max(peak,std::fabs(l));finite&=std::isfinite(l)&&std::isfinite(r);}
  mean/=frames;
  std::printf("VINYL max: RMS %.6f peak %.6f mean %.7f stereo correlation %.4f\n",rms(high),peak,mean,cross/std::sqrt(energyL*energyR));
  check(finite&&peak<.16f&&std::fabs(mean)<.0002,"noise stays finite, controlled and near zero DC");
  std::vector<double> referenceEvents;
  bool density=true,tempoScale=true;float longPeak=0.f;
  for(float bpm:{30.f,60.f,90.5f,120.f,180.f,300.f}){
    cream::VinylNoise noise;noise.setTempo(bpm);noise.reset();
    const double turn=48000.*240./bpm;
    std::vector<int> perTurn(32);std::vector<double> events;
    int previous=-10000000;
    for(int n=0;n<static_cast<int>(32*turn);++n){
      float v[2];const bool event=noise.tick(v,1.f,true);
      longPeak=std::max(longPeak,std::fabs(v[0]));
      if(event){
        const int bar=static_cast<int>(n/turn);if(bar<32)++perTurn[bar];
        density&=(n-previous)>=1.5*48000.*60./bpm-2;
        previous=n;events.push_back(n/turn);
      }
    }
    const int count=static_cast<int>(events.size());
    density&=count==64&&*std::min_element(perTurn.begin(),perTurn.end())==2&&*std::max_element(perTurn.begin(),perTurn.end())<=2;
    if(referenceEvents.empty())referenceEvents=events;
    else {
      tempoScale&=events.size()==referenceEvents.size();
      if(events.size()==referenceEvents.size())for(size_t i=0;i<events.size();++i)tempoScale&=std::fabs(events[i]-referenceEvents[i])<.003;
    }
    std::printf("VINYL %.1f BPM: %d events in 32 turns (%.3f/turn), max %d/turn\n",bpm,count,count/32.,*std::max_element(perTurn.begin(),perTurn.end()));
  }
  check(density,"each four-beat revolution has exactly two spaced light clicks");
  check(tempoScale,"event positions follow master BPM from 30 to 300 including fractional tempo");
  cream::VinylNoise changing;changing.reset();double musicalTurn=0.;std::vector<double> changedEvents;
  const float tempos[]={120.f,60.f,180.f,90.5f};
  for(int n=0;musicalTurn<32.;++n){
    const float bpm=tempos[(n/48000)%4];if(n%48000==0)changing.setTempo(bpm);
    float v[2];if(changing.tick(v,1.f,true))changedEvents.push_back(musicalTurn);
    musicalTurn+=bpm/(48000.*240.);
  }
  bool continuity=changedEvents.size()==referenceEvents.size();
  if(continuity)for(size_t i=0;i<changedEvents.size();++i)continuity&=std::fabs(changedEvents[i]-referenceEvents[i])<.003;
  check(continuity,"live tempo changes preserve revolution phase instead of restarting the cycle");
  check(longPeak>.02f,"sparse dust impulses retain controlled peaks");
  cream::VinylNoise isolated;isolated.reset();int sinceEvent=1000000;bool noBed=true;int silentFrames=0;
  for(int n=0;n<48000*8;++n){float v[2];if(isolated.tick(v,1.f,true))sinceEvent=0;else ++sinceEvent;if(sinceEvent>2400){noBed&=v[0]==0.f&&v[1]==0.f;++silentFrames;}}
  check(noBed&&silentFrames>48000,"VINYL has exact silence between click tails, no continuous hiss");
  check(energyR>0&&cross/std::sqrt(energyL*energyR)>.6&&high!=render(0,silence),"stereo clicks remain mostly centered");
  check(high==render(100,silence,1)&&high==render(100,silence,37),"noise is independent of callback block size");
  check(high==render(100,silence),"reset reproduces noise deterministically");
  auto quiet=render(100,silence,64,-12);double ratio=rms(quiet)/rms(high);
  check(std::fabs(ratio-std::pow(10.,-12./20.))<1e-5,"LEVEL controls vinyl noise together with audio");
  auto mixed=render(100,tone);double error=0;
  for(size_t i=0;i<mixed.size();++i)error=std::max(error,std::fabs(double(mixed[i])-tone[i]-high[i]));
  check(error<2e-8,"noise is independent of input and is added after audio processing");
  auto d=std::unique_ptr<cream::DSP>(new cream::DSP);int p[cream::kCount];std::copy(cream::kDefault,cream::kDefault+cream::kCount,p);p[0]=p[2]=p[8]=0;p[cream::kVinyl]=100;d->set(p);d->reset();
  Audio inplace=tone;d->process(inplace.data(),inplace.data(),frames);check(inplace==mixed,"vinyl supports in-place processing");
  p[cream::kVinyl]=0;d->set(p);Audio fade(frames*2);d->process(silence.data(),fade.data(),frames);
  check(std::all_of(fade.end()-96000,fade.end(),[](float x){return x==0.f;}),"turning VINYL off reaches exact zero and suspends generator");
  // RADIO's sequence and audio filters must not be changed by enabling VINYL.
  auto clean=std::unique_ptr<cream::DSP>(new cream::DSP);p[8]=80;p[cream::kVinyl]=100;d->set(p);d->reset();p[cream::kVinyl]=0;clean->set(p);clean->reset();Audio a(tone.size()),b(tone.size());
  d->process(tone.data(),a.data(),frames);clean->process(tone.data(),b.data(),frames);d->set(p);d->process(tone.data(),a.data(),frames);clean->process(tone.data(),b.data(),frames);
  check(std::equal(a.end()-96000,a.end(),b.end()-96000),"VINYL toggles do not disturb RADIO or other DSP state");
  auto unit=std::unique_ptr<Delay>(new Delay);uint8_t index=0;
  for(uint8_t i=0;i<cream::kUiCount;++i)if(cream::kUiMap[i]==cream::kVinyl)index=i;
  check(cream::kUiMap[index]==cream::kVinyl&&unit->getParameterValue(index)==0,"VINYL is exposed and initially off");
  unit->setParameter(index,10000);check(unit->getParameterValue(index)==100,"VINYL UI clamps maximum");unit->setParameter(index,-1);check(unit->getParameterValue(index)==0,"VINYL UI clamps minimum");
#ifdef CREAM_GRIT_MASTER
  const uint8_t presets=4;
#else
  const uint8_t presets=2;
#endif
  bool off=true;for(uint8_t i=0;i<presets;++i){unit->setParameter(index,100);unit->LoadPreset(i);off&=unit->getParameterValue(index)==0;}check(off,"existing presets leave VINYL off");
  unit->LoadPreset(0);unit->setParameter(index,100);unit->SetTempo((90u<<16)+32768u);
  unit_runtime_desc_t runtime={};runtime.samplerate=48000;runtime.input_channels=runtime.output_channels=2;
  unit->Init(&runtime);
  std::copy(cream::kDefault,cream::kDefault+cream::kCount,p);p[cream::kVinyl]=100;d->set(p);d->setTempo(90.5f);d->reset();
  d->process(silence.data(),a.data(),frames);unit->Process(silence.data(),b.data(),frames);
  check(a==b,"Q16.16 drumlogue master tempo reaches vinyl scheduler");
  if(argc>1){
    Audio preview;
    for(int v:{25,50,100}){auto section=render(v,silence);preview.insert(preview.end(),section.begin(),section.end());preview.insert(preview.end(),48000,0.f);}
    wav(argv[1],preview);std::printf("Preview: %s (noise only; 4 seconds each: 25, 50, 100; 0.5-second gaps; actual output level)\n",argv[1]);
  }
  std::printf("VINYL state: %zu bytes; complete DSP %zu bytes\n",sizeof(cream::VinylNoise),sizeof(cream::DSP));
  return failures?1:0;
}
