![REPLICANT banner](assets/banner.jpeg)

# ReplicantKaossFX — REPLICANT

Cyberpunk futuristic effect unit for the [Korg Nu:Tekt NTS-3 kaoss pad kit](https://www.korg.com/products/dj/nts_3), built with the [logue SDK](https://github.com/korginc/logue-sdk) (`platform/nts-3_kaoss`, genericfx module).

## Acid FX collection

![REPLICANT acid FX promo](assets/replicant_promo.gif)

This repo also ships **15 acid-music effect units** under [`fx/`](fx/), generated from a shared DSP library (`fx/fx_common/fx_dsp.hpp`) via `gen_fx.py` + `effects.py`. Build them all with `./build_all.sh`.

| # | Unit | Type | X | Y | Depth | Extra |
|---|------|------|---|---|-------|-------|
| 01 | ACID CHORUS | chorus + reso LP | rate | depth | mix | fb |
| 02 | DUB DELAY | analog delay + drive | time | feedback | mix | drive |
| 03 | GRANULAR FREEZE | granular texture | grains | density | mix | size |
| 04 | ACID PHASER | 4-stage phaser | rate | reso | mix | fb |
| 05 | FLANGER | flanger | rate | depth | mix | fb |
| 06 | AUTO WAH | envelope wah | sens | Q | mix | freq |
| 07 | RESO SWEEP | acid filter sweep | cutoff | reso | mix | decay |
| 08 | CRUSH DELAY | bitcrush + delay | bits | time | mix | fb |
| 09 | TAPE STOP | tape stop/slowdown | rate | depth | mix | — |
| 10 | RING MOD | ring modulation | freq | amount | mix | — |
| 11 | TREMOLO | tremolo/amp | rate | depth | mix | — |
| 12 | ACID DISTORTION | distortion + tone | drive | tone | mix | — |
| 13 | SPACE REVERB | Schroeder reverb | size | damp | mix | — |
| 14 | STUTTER | rhythmic stutter | rate | feedback | mix | — |
| 15 | FILTER DRIVE | reso filter + drive | cutoff | drive | mix | reso |

All 15 use dev_id `DNMX` and unit_ids `0x01`–`0x0F`. Each is ~5–11KB (well under the 32KB limit).

### 15-in-1: ACID MULTIFX

All 15 effects are also squished into a **single unit** — [`acidmultifx/`](acidmultifx/) (`ACID MULTIFX`, unit_id `0x10`, ~20KB). A `MODE` string parameter (toggle curve) selects the effect; `CTRL1`/`CTRL2`/`MIX`/`CTRL3` map to each effect's primary/secondary/mix/extra controls. One slot instead of fifteen.

| MODE | CTRL1 | CTRL2 | MIX | CTRL3 |
|------|-------|-------|-----|-------|
| ACID CHORUS | rate | depth | mix | fb |
| DUB DELAY | time | feedback | mix | drive |
| GRANULAR | density | — | mix | size |
| ACID PHASER | rate | reso | mix | fb |
| FLANGER | rate | depth | mix | fb |
| AUTO WAH | sens | Q | mix | freq |
| RESO SWEEP | cutoff | reso | mix | decay |
| CRUSH DELAY | bits | time | mix | fb |
| TAPE STOP | rate | depth | mix | — |
| RING MOD | freq | amount | mix | — |
| TREMOLO | rate | depth | mix | — |
| DISTORTION | drive | tone | mix | — |
| SPACE REVERB | size | damp | mix | — |
| STUTTER | rate | feedback | mix | — |
| FILTER DRIVE | cutoff | drive | mix | reso |

Build it with `make -C acidmultifx install` (same SDK overrides as `build_all.sh`).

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

### Signal chain stages

| # | Stage | Description |
|---|-------|-------------|
| 1 | Drive | Soft-clipped input gain (up to 25x) for grit and saturation |
| 2 | Bitcrush | Sample & hold + quantization, 16→2 bits with sample-rate reduction down to ~1 kHz |
| 3 | Ring modulator | Metallic ring modulation with slightly detuned L/R oscillators for stereo width |
| 4 | DC blocker | Removes DC offset introduced by the ring modulator |
| 5 | Resonant lowpass | 300 Hz–7.8 kHz cutoff (closes as CRUSH increases), Q up to ~25, slow LFO sweep |
| 6 | Glitch buffer | LCG-driven jumps into the signal's own recent past — corrupted-data stutter |
| 7 | Ping-pong delay | Tempo-synced dotted-8th stereo delay with cross feedback, followed by dry/wet crossfade |

### Character modes

| Mode | Description |
|------|-------------|
| NEON | Bright and shimmering: high ring frequency, open filter, medium delay |
| ANDROID | Robotic, vocoder-ish: low ring frequency, heavy ring amount, closed resonant filter |
| GLITCH | Maximum corruption: doubled glitch rate, extra crush, tight delay |
| VOID | Dark and cavernous: deep ring, closed filter, boosted delay feedback |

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