# Metric card: `harmony.chord_tone_ratio`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | baseline.harmony |
| kind | conformance |
| formula | on-beat pitched notes (start % beat == 0) inside a chord span whose pitch class belongs to that chord / on-beat pitched notes inside chord spans |
| units | ratio 0..1 (normalized; raw = value) |
| scope | song (all pitched tracks) |
| direction | more on-beat notes are chord tones |
| unknown when | no pitched notes, no chord map, or no on-beat note inside a chord span |
| source | round-1 original formula audited by MG-257; field vocabulary MusPy S030 and jSymbolic 2.2 S031 |

## Validity record

| field | value |
|---|---|
| construct | estimates: more on-beat notes are chord tones |
| evidence status | checked |
| reference | docs/lab/paper/experiments.md X6 (known-groups pass: invariant to tempo, velocity and transposition; pitch shuffle lowered it in 24/24) |
| known failure modes | construct check only: 24 prose-arm pieces at seed 1, 19 of them progressive_trance |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks only, not seconds; MG-287 tested invariance under tempo x1.3 with tolerance 1e-9 (tempo_scale changes only the tempo map) | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: reads positions on the beat or sixteenth grid; a sub-beat shift moves notes on and off the grid | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | invariant | - | 1e-09 | pools per-note fit against the chord sounding at the note; a section's notes and chords move together (engine-free songs) | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287 tested invariance under velocity x0.82 with tolerance 1e-9 | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
