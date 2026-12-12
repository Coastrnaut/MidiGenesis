# Metric card: `audio.transient_density`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | audio |
| kind | descriptor |
| formula | 10 ms window RMS e_k; transient at k if e_k >= -40 dBFS, e_k >= 2 e_(k-1) (e_(-1) = 0) and k - previous transient >= 5 windows; raw = transients / seconds; normalized = min(1, raw / 10) |
| units | transients per second |
| scope | song preview render (16-bit PCM, 22050 Hz stereo, instrument set midigenesis-osc-v1; mono = mean of channels); describes timbre and mix, not the composition |
| direction | more energy onsets per second in the render (slow-attack instruments add none) |
| unknown when | invalid or empty PCM (channels not 1/2, rate outside 8000..192000, no frames) or failed preview render; silent clip (every 10 ms window below -60 dBFS) |
| source | Foote 2000 S028 and Muller 2021 S029 (register map for MG-269); Timbre Toolbox (Peeters et al. 2011) and onset-detection tutorial (Bello et al. 2005) cited in the MG-269 research, not in the shared register; original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: more energy onsets per second in the render (slow-attack instruments add none) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Foote 2000 S028 and Muller 2021 S029 (register map for MG-269); Timbre Toolbox (Peeters et al. 2011) and onset-detection tutorial (Bello et al. 2005) cited in the MG-269 research, not in the shared register; original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | undeclared | - | 0.0 | doubt: preview level and timing descriptors depend on oscillator pitch in ways the formula does not state | untested | - |
| tempo_scale | known-change | rises for f > 1, falls for f < 1 | 0.0 | transients per second: the same note onsets fall in a render 1/f as long | untested | - |
| time_shift:bars | known-change | falls for a positive shift | 0.0 | transients per second: the same transients in a longer render | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: the render starts the shifted notes a few milliseconds later; windows and blocks shift against the notes | untested | - |
| track_reorder | undeclared | - | 0.0 | doubt: the render mixes tracks in order; floating-point summation order may change the last bit of a sample | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: the render of reordered sections differs at section joins | untested | - |
| velocity_scale | undeclared | - | 0.0 | doubt: the effect of velocity on silence, transient, crest and centroid descriptors of the render is not stated by the formula | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
