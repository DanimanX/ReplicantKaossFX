/*
 *  File: header.c  -  GRANULAR FREEZE (acid FX collection, NTS-3 kaoss pad kit)
 */
#include "unit_genericfx.h"

const __unit_header genericfx_unit_header_t unit_header = {
  .common = {
    .header_size = sizeof(genericfx_unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_genericfx,
    .api = UNIT_API_VERSION,
    .dev_id = 0x444E4D58U,
    .unit_id = 0x03U,
    .version = 0x00010000U,
    .name = "GRANULAR FREEZE",
    .num_params = 4,
    .params = {
      {0, 1023, 0, 400, k_unit_param_type_none, 0, 0, 0, {"GRAINS"}},
      {0, 1023, 0, 500, k_unit_param_type_none, 0, 0, 0, {"DENSITY"}},
      {-1000, 1000, 0, 0, k_unit_param_type_drywet, 1, 1, 0, {"MIX"}},
      {0, 1023, 0, 500, k_unit_param_type_none, 0, 0, 0, {"SIZE"}},
    },
  },
  .default_mappings = {
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 400},
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 500},
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_bipolar, -1000, 1000, 0},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 500},
  }
};
