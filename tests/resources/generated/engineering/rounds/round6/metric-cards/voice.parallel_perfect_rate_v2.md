# Metric card: `voice.parallel_perfect_rate_v2`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | versioned |
| kind | descriptor |
| formula | as voice.parallel_perfect_rate, except voices are paired by part: parts = pitched tracks with notes of positive duration; at each distinct pitched onset a sounding part contributes its highest sounding pitch; for consecutive onsets every pair of parts sounding at both and both moving (the top pitch differs) is counted; parallel when both move in the same direction and the interval mod 12 is 0 or 7 at both onsets; raw = parallel / counted |
| units | share of moving part pairs |
| scope | song (pitched parts) |
| direction | more parallel unisons/octaves/fifths between parts |
| unknown when | no pair of parts in which both parts move between consecutive onsets |
| source | original implementation; versioned fix of voice.parallel_perfect_rate (MG-2063, research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id) |

## Validity record

| field | value |
|---|---|
| construct | estimates: more parallel unisons/octaves/fifths between parts |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; versioned fix of voice.parallel_perfect_rate (MG-2063, research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id) |
| known failure modes | catalogue descriptor beside the unchanged old id; the CHART, lock statistics and weight profiles read the old id (research ruling g019); no validity check recorded |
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
