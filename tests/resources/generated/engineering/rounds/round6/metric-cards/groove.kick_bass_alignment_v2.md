# Metric card: `groove.kick_bass_alignment_v2`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | versioned |
| kind | descriptor |
| formula | as groove.kick_bass_alignment, except K = distinct onset ticks of kick notes found by the kick rule on drum tracks (role drums/percussion or channel 10): every note of a drum track whose name or group has the word kick or kicks; else notes on the keys declared in the song metadata analysis.kick_keys (comma-separated whole numbers 0..127; an invalid list is ignored); else GM 35 and 36; raw = (K onsets with a B onset within tol + B onsets with a K onset within tol) / (\|K\| + \|B\|), tol = ppq / 8 |
| units | share of kick and bass onsets |
| scope | kick x bass tracks |
| direction | kick and bass onsets coincide more often |
| unknown when | no kick onset under the kick rule or no bass onset |
| source | original implementation; versioned fix of groove.kick_bass_alignment (MG-1687, owner decision 325: the old id is unchanged and the CHART reads the old id) |

## Validity record

| field | value |
|---|---|
| construct | estimates: kick and bass onsets coincide more often |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; versioned fix of groove.kick_bass_alignment (MG-1687, owner decision 325: the old id is unchanged and the CHART reads the old id) |
| known failure modes | catalogue descriptor beside the unchanged old id; the CHART, lock statistics and weight profiles read the old id (research ruling g019); no validity check recorded |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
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
