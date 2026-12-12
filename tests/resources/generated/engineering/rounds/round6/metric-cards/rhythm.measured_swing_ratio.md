# Metric card: `rhythm.measured_swing_ratio`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | literature |
| kind | descriptor |
| formula | beat = ticks per beat of bar 0; per track, sorted distinct onsets of notes of positive duration; an eighth pair is three consecutive onsets o0, o1, o2 with o0 within beat/12 of a beat tick B, 0.4 beat <= o1 - B <= 0.8 beat and o2 within beat/12 of B + beat; ratio = (o1 - o0) / (o2 - o1); raw = median ratio over all pairs (mean of the middle two when even); normalized = clamp((raw - 1) / 2, 0, 1); declared metadata (analysis.swing) is never read |
| units | long:short eighth ratio |
| scope | eighth pairs |
| direction | eighth pairs are played longer-shorter (more swing) |
| unknown when | fewer than 4 eighth pairs |
| source | Corcoran and Frieler / Nelias et al. 2022, Downbeat delays are a key component of swing in jazz, Communications Physics, doi:10.1038/s42005-022-00995-z (swing ratio as long:short eighth duration ratio); original implementation on symbolic onsets (MG-1252) |

## Validity record

| field | value |
|---|---|
| construct | estimates: eighth pairs are played longer-shorter (more swing) |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: Corcoran and Frieler / Nelias et al. 2022, Downbeat delays are a key component of swing in jazz, Communications Physics, doi:10.1038/s42005-022-00995-z (swing ratio as long:short eighth duration ratio); original implementation on symbolic onsets (MG-1252) |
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
| section_reorder | undeclared | - | 0.0 | doubt: reads note, chord or bar sequences across section boundaries; boundaries meet different material after reordering | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
