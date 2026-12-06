# Metric card: `texture.active_track_variance`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | texture |
| kind | descriptor |
| formula | beats from the meter map (beat = denominator note, ticksPerBar / ticksPerBeat beats per bar) starting before the end of the last note of any track (duration > 0), at most the first 65536; a_k = tracks with a note overlapping beat k; raw = population variance of a_k; normalized = raw / 4 |
| units | tracks squared |
| scope | song (beats x tracks) |
| direction | the number of sounding tracks changes more between beats (layering, entries and exits) |
| unknown when | no note, or fewer than two beats |
| source | MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: the number of sounding tracks changes more between beats (layering, entries and exits) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: added leading beats with no active track move the variance up or down depending on the mean | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: samples every beat from tick 0; shifted notes may cover or leave a beat sample | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | invariant | - | 1e-09 | aggregates per-bar values without order (CV, mean, all pairs); reordering sections permutes the bars (engine-free songs) | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
