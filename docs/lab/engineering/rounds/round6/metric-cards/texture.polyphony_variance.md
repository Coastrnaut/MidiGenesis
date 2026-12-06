# Metric card: `texture.polyphony_variance`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | texture |
| kind | descriptor |
| formula | pitched notes (role not drums/percussion, duration > 0, pitch 0..127) sound on [start, start + duration); segments between consecutive note boundaries; d = distinct sounding pitches, o = distinct octave bands (pitch div 12); active time T = total length of segments with d > 0; raw = sum(length x (d - mean)^2) / T (population); normalized = raw / 4 |
| units | pitches squared |
| scope | song (pitched tracks, sounding time) |
| direction | the number of sounding pitches changes more over time |
| unknown when | no pitched note |
| source | MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: the number of sounding pitches changes more over time |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: MusPy S030, jSymbolic 2.2 S031, Huron 1989 S061 (MG-265); original implementation |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: notes sustaining across a section boundary sound against different material after reordering | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
