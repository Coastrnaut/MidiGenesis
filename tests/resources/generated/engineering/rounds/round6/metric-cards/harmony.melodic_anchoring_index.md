# Metric card: `harmony.melodic_anchoring_index`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | literature |
| kind | descriptor |
| formula | melody line (MG-617), notes of positive duration; beat = ticks per beat of bar 0; structural note = starts on a beat (start mod beat = 0) or lasts at least one beat, other notes are inflections and are skipped; raw = structural notes inside a chord span whose pitch class is a chord tone / structural notes inside a chord span |
| units | share of structural melody notes |
| scope | melody line x chord map |
| direction | structural melody notes are anchored on chord tones more often |
| unknown when | no chord map, no melody line, or no structural melody note starts inside a chord span |
| source | MPB corpus paper, TISMIR 2026, doi:10.5334/tismir.357 (Sec. 3.3, melodic anchoring); rule-based approximation of structural notes, original implementation (MG-1249) |

## Validity record

| field | value |
|---|---|
| construct | estimates: structural melody notes are anchored on chord tones more often |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: MPB corpus paper, TISMIR 2026, doi:10.5334/tismir.357 (Sec. 3.3, melodic anchoring); rule-based approximation of structural notes, original implementation (MG-1249) |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: reads positions on the beat or sixteenth grid; a sub-beat shift moves notes on and off the grid | untested | - |
| track_reorder | invariant | - | 1e-09 | melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | invariant | - | 1e-09 | pools per-note fit against the chord sounding at the note; a section's notes and chords move together (engine-free songs) | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
