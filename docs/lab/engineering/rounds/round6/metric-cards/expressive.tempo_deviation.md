# Metric card: `expressive.tempo_deviation`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | expressive |
| kind | descriptor |
| formula | E = end of the last note (duration > 0); tempo segments of the tempo map clipped to [0, E), BPM at each segment start; mean = tick-weighted mean BPM; raw = tick-weighted mean \|BPM - mean\| / mean; normalized = min(1, raw / 0.2) |
| units | relative deviation |
| scope | song (tempo map) |
| direction | the tempo map departs further from its average tempo |
| unknown when | no note |
| source | Friberg et al. 2006 S026, Todd 1992 S027 (MG-268); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: the tempo map departs further from its average tempo |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Friberg et al. 2006 S026, Todd 1992 S027 (MG-268); original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-04 | relative tempo deviation is scale-free; integer microsecond rounding of the scaled tempos perturbs it slightly (tolerance 1e-4) | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: added leading bars at the initial tempo change the tick weights of the tempo segments | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: the end of the last note moves while the tempo map does not, changing the clipped tempo segments | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: tempo changes may not move with the reordered sections | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
