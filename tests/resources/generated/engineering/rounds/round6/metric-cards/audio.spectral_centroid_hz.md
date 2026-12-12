# Metric card: `audio.spectral_centroid_hz`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | audio |
| kind | descriptor |
| formula | non-overlapping 1024-frame mono blocks with unwindowed RMS >= -60 dBFS; periodic Hann window 0.5 - 0.5 cos(2 pi n / 1024); \|X_k\|, k = 0..512, f_k = k rate / 1024; block centroid = sum f_k \|X_k\| / sum \|X_k\|; raw = mean over blocks; normalized = raw / (rate / 2) |
| units | Hz |
| scope | song preview render (16-bit PCM, 22050 Hz stereo, instrument set midigenesis-osc-v1; mono = mean of channels); describes timbre and mix, not the composition |
| direction | spectral energy weighted towards higher frequencies (physical statistic, not perceived brightness; aliasing of the naive oscillators included) |
| unknown when | invalid or empty PCM (channels not 1/2, rate outside 8000..192000, no frames) or failed preview render; silent clip (every 10 ms window below -60 dBFS); no full 1024-frame block at or above -60 dBFS |
| source | Foote 2000 S028 and Muller 2021 S029 (register map for MG-269); Timbre Toolbox (Peeters et al. 2011) and onset-detection tutorial (Bello et al. 2005) cited in the MG-269 research, not in the shared register; original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: spectral energy weighted towards higher frequencies (physical statistic, not perceived brightness; aliasing of the naive oscillators included) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Foote 2000 S028 and Muller 2021 S029 (register map for MG-269); Timbre Toolbox (Peeters et al. 2011) and onset-detection tutorial (Bello et al. 2005) cited in the MG-269 research, not in the shared register; original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | known-change | rises for k > 0, falls for k < 0 | 0.0 | spectral centroid of the preview render follows the oscillator pitch of the transposed notes | untested | - |
| tempo_scale | undeclared | - | 0.0 | doubt: the preview render lasts 1/f as long and note overlaps in seconds change; level descriptors may move either way | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: sample-position rounding of shifted events may change peaks, blocks and windows slightly | untested | - |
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
