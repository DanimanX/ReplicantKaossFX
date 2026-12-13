![REPLICANT banner](assets/banner.jpeg)

# ReplicantKaossFX — REPLICANT

Cyberpunk futuristic effect unit for the [Korg Nu:Tekt NTS-3 kaoss pad kit](https://www.korg.com/products/dj/nts_3), built with the [logue SDK](https://github.com/korginc/logue-sdk) (`platform/nts-3_kaoss`, genericfx module).

## The effect

A "data degradation" chain inspired by replicant voices and neon-drenched dystopia:

```
drive -> bitcrush (S&H + quantize) -> ring mod (stereo detuned)
      -> DC blocker -> resonant LP w/ LFO sweep -> glitch/stutter buffer
      -> tempo-synced ping-pong delay -> dry/wet crossfade
```

- **Touching the pad injects a "data burst"**: momentary extra crush, ring spike and an immediate glitch jump.
- **GLITCH (X pad)**: stutter amount/rate — the signal jumps around its own recent past (LCG-driven), like corrupted data.
- **CRUSH (Y pad)**: bit depth 16→2 bits + sample-rate reduction + filter degradation (cutoff closes as you crush).
- **MIX (depth knob)**: bipolar dry/wet.
- **MODE**: character presets — `NEON` (bright shimmer), `ANDROID` (robotic/vocoder-ish), `GLITCH` (max corruption), `VOID` (dark, cavernous delay).
- Fixed params: `RING`, `RESO`, `SPACE` (delay feedback), `DRIVE`.

## Build

Requires the logue SDK toolchain (already downloaded at `logue-sdk/tools/gcc/`) and the CMSIS submodule initialized.

```sh
./build.sh          # build
./build.sh install  # build + produce replicant_kaoss_fx.nts3unit
./build.sh clean
```

`build.sh` overrides the SDK paths since this project lives outside `logue-sdk/platform/nts-3_kaoss/`.

## Install on the device

Load `replicant_kaoss_fx.nts3unit` onto the NTS-3 via KORG Kontrol Editor or `loguecli` (see logue-sdk README). The unit appears at the end of the effects list.

## Notes

- `dev_id` is `0x444E4D58` ('DNMX' — DanimanX). Register it in `developer_ids.md` before any public release.
- Memory: 768 KB external SDRAM (0x20000 delay pairs + 0x10000 glitch samples). Code size ~15 KB (limit ~32 KB).
- `wasm.cc` is included for the logue websim preview (`make wasm` with emsdk, optional).