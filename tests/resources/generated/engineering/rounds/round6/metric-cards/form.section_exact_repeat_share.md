# Metric card: `form.section_exact_repeat_share`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | literature |
| kind | descriptor |
| formula | sections in order of start bar; content = set of (track, start relative to the section start, duration, pitch) of non-drum notes of positive duration starting in the section; a transition (two consecutive sections) is compared when either section has content, and is a repeat when both have the same number of bars, the same length of every bar and the same non-empty content; raw = repeats / compared transitions |
| units | share of transitions |
| scope | section transitions |
| direction | more sections play the previous section again |
| unknown when | fewer than two sections, or no transition with a pitched note |
| source | Dai, Zhang and Dannenberg 2020, Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music, arXiv:2010.07518, Sec 4.1-4.2 (about 20% of sections exactly repeat the previous one; here on declared sections and all pitched tracks, range uncalibrated); original implementation (MG-1253) |

## Validity record

| field | value |
|---|---|
| construct | estimates: more sections play the previous section again |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Dai, Zhang and Dannenberg 2020, Automatic Analysis and Influence of Hierarchical Structure on Melody, Rhythm and Harmony in Popular Music, arXiv:2010.07518, Sec 4.1-4.2 (about 20% of sections exactly repeat the previous one; here on declared sections and all pitched tracks, range uncalibrated); original implementation (MG-1253) |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads only differences between pitches (intervals, spans, distinct-pitch counts); transposition adds k to every pitched note | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: counts notes starting inside each section; section bounds are bars and do not move with a sub-beat shift | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: compares consecutive sections or the first section of a type; reordering changes which sections are compared | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
