# Metric card: `rhythm.cross_track_beat_sync`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | literature |
| kind | descriptor |
| formula | beat = ticks per beat of bar 0, tol = beat / 8; per track (drums included), notes of positive duration: beat index b = floor((start + beat/2) / beat), offset d = start - b x beat, kept when \|d\| <= tol, one onset per beat (smallest \|d\|, earlier on ties); tracks with >= 4 beat onsets take part; raw = mean over track pairs of the Jaccard index of their beat sets |
| units | Jaccard 0..1 |
| scope | track pairs |
| direction | tracks strike more of the same beats |
| unknown when | fewer than two tracks with at least 4 beat onsets |
| source | SyncTrack 2026, arXiv:2603.01101 (Sec. 4, cross-track beat synchronisation and dispersion); original implementation on symbolic onsets (MG-1251) |

## Validity record

| field | value |
|---|---|
| construct | estimates: tracks strike more of the same beats |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: SyncTrack 2026, arXiv:2603.01101 (Sec. 4, cross-track beat synchronisation and dispersion); original implementation on symbolic onsets (MG-1251) |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: reads positions on the beat or sixteenth grid; a sub-beat shift moves notes on and off the grid | untested | - |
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
