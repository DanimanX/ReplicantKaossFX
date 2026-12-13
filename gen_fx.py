#!/usr/bin/env python3
# Generates 15 acid-music FX projects for the NTS-3 kaoss pad kit.
import os, shutil

ROOT = os.path.dirname(os.path.abspath(__file__))
FX = os.path.join(ROOT, "fx")

NONE="k_unit_param_type_none"; DRYWET="k_unit_param_type_drywet"; PERCENT="k_unit_param_type_percent"
HZ="k_unit_param_type_hertz"; MSEC="k_unit_param_type_msec"; STRINGS="k_unit_param_type_strings"; ONOFF="k_unit_param_type_onoff"
AX="k_genericfx_param_assign_x"; AY="k_genericfx_param_assign_y"; ADEPTH="k_genericfx_param_assign_depth"; ANONE="k_genericfx_param_assign_none"
LIN="k_genericfx_curve_linear"; EXP="k_genericfx_curve_exp"; LOG="k_genericfx_curve_log"; TOG="k_genericfx_curve_toggle"
UNI="k_genericfx_curve_unipolar"; BIP="k_genericfx_curve_bipolar"

def P(name, mn, mx, init, typ=NONE, assign=ANONE, curve=LIN, pol=UNI, frac=0, fmode=0):
    return dict(name=name, mn=mn, mx=mx, init=init, typ=typ, assign=assign, curve=curve, pol=pol, frac=frac, fmode=fmode)

HEADER_TMPL = '''/*
 *  File: header.c  -  @NAME@ (acid FX collection, NTS-3 kaoss pad kit)
 */
#include "unit_genericfx.h"

const __unit_header genericfx_unit_header_t unit_header = {
  .common = {
    .header_size = sizeof(genericfx_unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_genericfx,
    .api = UNIT_API_VERSION,
    .dev_id = 0x444E4D58U,
    .unit_id = @UNIT_ID@,
    .version = 0x00010000U,
    .name = "@NAME@",
    .num_params = @NUM_PARAMS@,
    .params = {
@PARAMS@
    },
  },
  .default_mappings = {
@MAPS@
  }
};
'''

CONFIG_TMPL = '''PROJECT := @PROJECT@
PROJECT_TYPE := genericfx
UCSRC = header.c
UCXXSRC = unit.cc
UASMSRC =
UASMXSRC =
UINCDIR  = ../fx_common
ULIBDIR =
ULIBS  = -lm
UDEFS =
'''

def gen_header_c(name, unit_id, params):
    pl = []
    for p in params:
        pl.append('      {%d, %d, 0, %d, %s, %d, %d, 0, {"%s"}},' %
                  (p['mn'], p['mx'], p['init'], p['typ'], p['frac'], p['fmode'], p['name']))
    ml = []
    for p in params:
        ml.append('    {%s, %s, %s, %d, %d, %d},' % (p['assign'], p['curve'], p['pol'], p['mn'], p['mx'], p['init']))
    return (HEADER_TMPL.replace("@NAME@", name).replace("@UNIT_ID@", unit_id)
            .replace("@NUM_PARAMS@", str(len(params)))
            .replace("@PARAMS@", "\n".join(pl)).replace("@MAPS@", "\n".join(ml)))

def build_project(defn):
    d = os.path.join(FX, defn['dir'])
    os.makedirs(d, exist_ok=True)
    for t in ("Makefile", "unit.cc", "wasm.cc"):
        shutil.copy(os.path.join(ROOT, t), os.path.join(d, t))
    open(os.path.join(d, "config.mk"), "w").write(CONFIG_TMPL.replace("@PROJECT@", defn['project']))
    open(os.path.join(d, "header.c"), "w").write(gen_header_c(defn['name'], defn['unit_id'], defn['params']))
    open(os.path.join(d, "effect.h"), "w").write(defn['effect_h'])
    print("generated", defn['dir'])

# Effects are appended by effects.py
if __name__ == "__main__":
    import effects
    for defn in effects.DEFS:
        build_project(defn)
    print("done:", len(effects.DEFS), "projects")