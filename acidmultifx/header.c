/*
 *  File: header.c  -  ACID MULTIFX (15-in-1 acid FX collection, NTS-3 kaoss pad kit)
 */
#include "unit_genericfx.h"

const __unit_header genericfx_unit_header_t unit_header = {
  .common = {
    .header_size = sizeof(genericfx_unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_genericfx,
    .api = UNIT_API_VERSION,
    .dev_id = 0x444E4D58U,
    .unit_id = 0x10U,
    .version = 0x00010000U,
    .name = "ACID MULTIFX",
    .num_params = 8,
    .params = {
      {0, 14, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"MODE"}},
      {0, 1023, 0, 300, k_unit_param_type_none, 0, 0, 0, {"CTRL1"}},
      {0, 1023, 0, 500, k_unit_param_type_none, 0, 0, 0, {"CTRL2"}},
      {-1000, 1000, 0, 0, k_unit_param_type_drywet, 1, 1, 0, {"MIX"}},
      {0, 1023, 0, 300, k_unit_param_type_none, 0, 0, 0, {"CTRL3"}},
      {0, 1023, 0, 500, k_unit_param_type_none, 0, 0, 0, {"CTRL4"}},
      {0, 1023, 0, 500, k_unit_param_type_none, 0, 0, 0, {"CTRL5"}},
      {0, 1023, 0, 500, k_unit_param_type_none, 0, 0, 0, {"CTRL6"}},
    },
  },
  .default_mappings = {
    {k_genericfx_param_assign_none, k_genericfx_curve_toggle, k_genericfx_curve_unipolar, 0, 14, 0},
    {k_genericfx_param_assign_x, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 300},
    {k_genericfx_param_assign_y, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 500},
    {k_genericfx_param_assign_depth, k_genericfx_curve_linear, k_genericfx_curve_bipolar, -1000, 1000, 0},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 300},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 500},
    {k_genericfx_param_assign_none, k_genericfx_curve_linear, k_genericfx_curve_unipolar, 0, 1023, 500},
  }
};