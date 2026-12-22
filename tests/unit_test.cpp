#include "unit.h"
#include "cream_unit.h"
#include <cstdio>
#include <cstring>
#include <cmath>
static int failures=0;
static void check(bool ok,const char* name){std::printf("%s %s\n",ok?"PASS":"FAIL",name);failures+=!ok;}
static uint8_t index(const char* name){for(uint8_t i=0;i<unit_header.num_params;++i)if(std::strcmp(unit_header.params[i].name,name)==0)return i;return 255;}
int main(){
 unit_runtime_desc_t d={};d.target=unit_header.target;d.api=UNIT_API_VERSION;d.samplerate=48000;d.frames_per_buffer=64;d.input_channels=d.output_channels=2;
 check(unit_init(nullptr)==k_unit_err_undef,"null descriptor rejected");auto bad=d;bad.target=0;check(unit_init(&bad)==k_unit_err_target,"wrong slot rejected");bad=d;bad.api=0;check(unit_init(&bad)==k_unit_err_api_version,"wrong API rejected");bad=d;bad.samplerate=44100;check(unit_init(&bad)==k_unit_err_samplerate,"wrong rate rejected");bad=d;bad.input_channels=1;check(unit_init(&bad)==k_unit_err_geometry,"wrong geometry rejected");
 check(unit_init(&d)==0,"48k stereo unit initializes");
 check(unit_header.num_params==cream::kUiCount,"metadata and UI parameter counts agree");
 bool defaults=true;for(uint8_t i=0;i<unit_header.num_params;++i)defaults&=unit_get_param_value(i)==unit_header.params[i].init;check(defaults,"all UI defaults match firmware header");
 unit_set_param_value(index("PITCH"),-100);unit_set_param_value(index("P-MIX"),200);check(unit_get_param_value(index("PITCH"))==-36&&unit_get_param_value(index("P-MIX"))==100,"pitch and mix ranges clamp");
 check(!std::strcmp(unit_get_param_str_value(index("P-MODE"),0),"DRUM")&&!std::strcmp(unit_get_param_str_value(index("P-MODE"),1),"SAMPLE"),"pitch labels valid");
#ifndef CREAM_GRIT_MASTER
 check(!std::strcmp(unit_get_param_str_value(index("RING"),0),"OFF")&&!std::strcmp(unit_get_param_str_value(index("RING"),1),"ON"),"RING toggle labels valid");
#else
 check(index("CHORUS")==255&&index("RING")==255&&unit_header.num_params==18,"MASTER omits CHORUS and RING controls");
#endif
 unit_load_preset(1);check(unit_get_param_value(index("CLOCK"))==-13&&unit_get_preset_index()==1,"Down Dirt loads expected settings");unit_load_preset(99);check(unit_get_preset_index()==1,"invalid preset ignored");
#ifdef CREAM_GRIT_MASTER
 check(index("ECHO")==255&&index("REVERB")==255&&index("R-DECAY")==255,"MASTER spatial controls moved to separate REVERB unit");
 unit_load_preset(2);check(!std::strcmp(unit_get_preset_name(2),"Worn Tape")&&unit_get_param_value(index("TAPE"))==55,"Worn Tape replaces moved Wide Space preset");
 unit_load_preset(3);check(unit_get_param_value(index("PAN"))==60,"Random Drift retains pan");
#else
 check(index("ECHO")!=255&&index("NOTE")!=255&&index("FEEDBACK")!=255,"DELAY retains tempo echo controls");
 check(!std::strcmp(unit_get_param_str_value(index("NOTE"),5),"1/8"),"delay note label valid");
#endif
 unit_set_param_value(255,123);check(unit_get_param_value(255)==0,"invalid parameter ignored");
 unit_load_preset(0);unit_resume();float audio[128]={};unit_render(audio,audio,64);bool zero=true;for(float v:audio)zero&=v==0;check(zero,"in-place silence is zero");
 for(int i=0;i<128;++i)audio[i]=.2f*std::sin(i*.31f);unit_render(audio,audio,64);bool finite=true;for(float v:audio)finite&=std::isfinite(v)&&std::fabs(v)<1;check(finite,"in-place audio remains bounded");
 unit_reset();std::memset(audio,0,sizeof(audio));unit_render(audio,audio,64);zero=true;for(float v:audio)zero&=v==0;check(zero,"unit reset clears audio state");
#ifndef CREAM_GRIT_MASTER
 unit_set_param_value(index("GRIT"),0);unit_set_param_value(index("BODY"),0);unit_set_param_value(index("RADIO"),0);unit_set_param_value(index("ECHO"),100);unit_set_param_value(index("NOTE"),5);unit_set_param_value(index("FEEDBACK"),0);unit_set_tempo((90u<<16)+32768u);unit_reset();
 int at=0;float peak=0;for(int n=0;n<17000;++n){float in[2]={n==0?.2f:0.f,n==0?.2f:0.f},out[2];unit_render(in,out,1);if(n>10&&out[0]>peak){peak=out[0];at=n;}}
 check(peak>.02f&&std::fabs(at-48000.f*30.f/90.5f)<2.f,"fractional Q16.16 tempo reaches retained DELAY echo");
#endif
 unit_suspend();unit_teardown();return failures?1:0;
}
