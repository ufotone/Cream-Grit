#include "unit.h"
const __unit_header unit_header_t unit_header = {
    .header_size = sizeof(unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_masterfx,
    .api = UNIT_API_VERSION,
    .dev_id = 0x55344752U,
    .unit_id = 0x43524732U,
    .version = 0x00000901U,
    .name = "Cream Grit M",
    .num_presets = 0, // Disable drumlogue PRESET page (firmware incompatibility).
    .num_params = 20,
    .params = {
        {0, 100, 0, 65, k_unit_param_type_percent, 0, 0, 0, {"GRIT"}},
        {-24, 0, 0, 0, k_unit_param_type_semi, 0, 0, 0, {"CLOCK"}},
        {0, 100, 0, 40, k_unit_param_type_percent, 0, 0, 0, {"BODY"}},
        {0, 100, 0, 55, k_unit_param_type_percent, 0, 0, 0, {"TONE"}},
        {150, 1200, 150, 350, k_unit_param_type_hertz, 0, 0, 0, {"SPLIT"}},
        {6, 16, 6, 12, k_unit_param_type_none, 0, 0, 0, {"BITS"}},
        {0, 100, 0, 30, k_unit_param_type_percent, 0, 0, 0, {"DRIVE"}},
        {-24, 6, 0, 0, k_unit_param_type_db, 0, 0, 0, {"LEVEL"}},
        {0, 100, 0, 10, k_unit_param_type_percent, 0, 0, 0, {"RADIO"}},
        {-36, 24, 0, 0, k_unit_param_type_semi, 0, 0, 0, {"PITCH"}},
        {0, 100, 0, 100, k_unit_param_type_percent, 0, 0, 0, {"P-MIX"}},
        {0,100,0,0,k_unit_param_type_percent,0,0,0,{"PAN"}},
        {0,1,0,0,k_unit_param_type_strings,0,0,0,{"CHORUS"}},
        {0,100,0,0,k_unit_param_type_percent,0,0,0,{"TAPE"}},
        {1,80,1,10,k_unit_param_type_hertz,1,1,0,{"P-RATE"}},
        {0,1,0,0,k_unit_param_type_strings,0,0,0,{"P-WAVE"}},
        {0,100,0,0,k_unit_param_type_percent,0,0,0,{"COMP"}},
        {0,1,0,0,k_unit_param_type_strings,0,0,0,{"P-MODE"}},
        {0,1,0,0,k_unit_param_type_strings,0,0,0,{"RING"}},
        {0,100,0,0,k_unit_param_type_percent,0,0,0,{"VINYL"}}
    }
};
