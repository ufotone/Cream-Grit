#include "unit.h"
#include <cstdio>
#include <cstring>
int main(){
  int failures=0;auto check=[&](bool ok,const char* name){std::printf("%s %s\n",ok?"PASS":"FAIL",name);failures+=!ok;};
  check(unit_header.target==(UNIT_TARGET_PLATFORM|k_unit_module_revfx)&&unit_header.unit_id==0x43525350U,"Cream Space has unique REVERB unit identity");
  check(unit_header.num_params==10&&unit_header.num_presets==1&&!std::strcmp(unit_get_preset_name(0),"Wide Space"),"firmware header exposes ten controls and Wide Space preset");
  unit_runtime_desc_t d={};d.target=unit_header.target;d.api=UNIT_API_VERSION;d.samplerate=48000;d.input_channels=d.output_channels=2;
  check(unit_init(nullptr)==k_unit_err_undef,"null runtime rejected");auto bad=d;bad.target=UNIT_TARGET_PLATFORM|k_unit_module_masterfx;check(unit_init(&bad)==k_unit_err_target,"MASTER slot rejected");check(unit_init(&d)==0,"REVERB runtime initializes");
  bool defaults=true;for(uint8_t i=0;i<unit_header.num_params;++i)defaults&=unit_get_param_value(i)==unit_header.params[i].init;check(defaults,"ABI parameter defaults match header");
  unit_set_param_value(0,0);unit_set_param_value(1,0);unit_set_param_value(4,0);unit_reset();float audio[128];for(float& x:audio)x=.2f;unit_render(audio,audio,64);bool silent=true;for(float x:audio)silent&=x==0;check(silent,"ABI render is wet-only and in-place safe");
  unit_load_preset(0);check(unit_get_param_value(0)==30&&unit_get_param_value(1)==25&&unit_get_param_value(4)==18,"Wide Space restores chorus/echo/reverb mix");
  unit_set_param_value(255,100);check(unit_get_param_value(255)==0&&unit_get_param_str_value(2,5)&&!std::strcmp(unit_get_param_str_value(2,5),"1/8"),"invalid index and note formatting are safe");
  unit_teardown();return failures?1:0;
}
