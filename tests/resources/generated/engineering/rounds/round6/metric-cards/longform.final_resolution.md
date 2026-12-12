# Metric card: `longform.final_resolution`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | baseline.longform |
| kind | conformance |
| formula | 1 if the root of the last chord event equals the key tonic, else 0 |
| units | ratio 0..1 (normalized; raw = value) |
| scope | song (last chord) |
| direction | the song ends on a tonic-rooted chord |
| unknown when | no chord map |
| source | round-1 original formula audited by MG-257; field vocabulary MusPy S030 and jSymbolic 2.2 S031 |

## Validity record

| field | value |
|---|---|
| construct | estimates: the song ends on a tonic-rooted chord |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: round-1 original formula audited by MG-257; field vocabulary MusPy S030 and jSymbolic 2.2 S031 |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks only, not seconds; MG-287 tested invariance under tempo x1.3 with tolerance 1e-9 (tempo_scale changes only the tempo map) | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: the last chord belongs to the last section, which changes unless the permutation keeps it last | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287 tested invariance under velocity x0.82 with tolerance 1e-9 | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
