#include "unit.h"
const __unit_header unit_header_t unit_header={
  .header_size=sizeof(unit_header_t),
  .target=UNIT_TARGET_PLATFORM|k_unit_module_revfx,
  .api=UNIT_API_VERSION,
  .dev_id=0x55344752U,
  .unit_id=0x43525350U,
  .version=0x00000101U,
  .name="Cream Space",
  .num_presets = 0, // Disable drumlogue PRESET page (firmware incompatibility).
  .num_params=10,
  .params={
    {0,100,0,30,k_unit_param_type_percent,0,0,0,{"CHORUS"}},
    {0,100,0,25,k_unit_param_type_percent,0,0,0,{"ECHO"}},
    {0,8,0,5,k_unit_param_type_strings,0,0,0,{"NOTE"}},
    {0,85,0,30,k_unit_param_type_percent,0,0,0,{"FEEDBACK"}},
    {0,100,0,18,k_unit_param_type_percent,0,0,0,{"REVERB"}},
    {3,80,3,18,k_unit_param_type_sec,1,1,0,{"R-DECAY"}},
    {0,100,0,60,k_unit_param_type_percent,0,0,0,{"R-DAMP"}},
    {-24,6,0,0,k_unit_param_type_db,0,0,0,{"LEVEL"}},
    {1,30,1,8,k_unit_param_type_hertz,1,1,0,{"C-RATE"}},
    {0,100,0,50,k_unit_param_type_percent,0,0,0,{"C-DEPTH"}}
  }
};
