# Metric card: `voice.assignment_cost`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | voice |
| kind | descriptor |
| formula | sonority = sorted distinct pitches of non-drum notes sounding (start <= t < end) at each distinct pitched onset t; transition = consecutive sonorities that differ; for transitions where both sonorities have >= 2 pitch classes, minimal assignment cost of the pitch-class sets (smaller set mapped to distinct pcs of the larger, leftover pcs of the larger to their nearest pc of the smaller; circular distance 0..6); raw = mean over such transitions; normalized = min(1, raw / 12) |
| units | semitones per transition |
| scope | song (all pitched tracks) |
| direction | larger pitch-class displacement between successive sonorities (octave, voicing and transposition invariant) |
| unknown when | no transition between two sonorities with >= 2 pitch classes |
| source | Huron 2001 S002, Tymoczko 2006 S014, Pearce 2018 S006, Krumhansl and Toiviainen 2000 S018 (MG-261); original implementation |

## Validity record

| field | value |
|---|---|
| construct | estimates: larger pitch-class displacement between successive sonorities (octave, voicing and transposition invariant) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Huron 2001 S002, Tymoczko 2006 S014, Pearce 2018 S006, Krumhansl and Toiviainen 2000 S018 (MG-261); original implementation |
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
| section_reorder | undeclared | - | 0.0 | doubt: reads note, chord or bar sequences across section boundaries; boundaries meet different material after reordering | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
