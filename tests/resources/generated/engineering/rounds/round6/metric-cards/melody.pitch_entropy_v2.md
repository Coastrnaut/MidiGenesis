# Metric card: `melody.pitch_entropy_v2`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | versioned |
| kind | descriptor |
| formula | as melody.pitch_entropy, except every lead track (pitched, role Lead, at least five notes) is scored alone with that formula and the value is the mean weighted by each lead's interval count over the leads where it is known (confidence weighted the same way); with fewer than two such leads the value, confidence, unknown flag and explanation of melody.pitch_entropy are copied (explanation prefixed "single lead:") |
| units | ratio 0..1 (normalized; raw = value) |
| scope | lead tracks |
| direction | more even use of pitch classes in the melody |
| unknown when | at least two leads and the metric is unknown on every one of them |
| source | original implementation; versioned fix of melody.pitch_entropy (MG-2063, research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id) |

## Validity record

| field | value |
|---|---|
| construct | estimates: more even use of pitch classes in the melody |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; versioned fix of melody.pitch_entropy (MG-2063, research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id) |
| known failure modes | catalogue descriptor beside the unchanged old id; the CHART, lock statistics and weight profiles read the old id (research ruling g019); no validity check recorded |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | entropy or count over a pitch or pitch-class histogram; transposition permutes the bins without changing the counts | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | untested | - |
| track_reorder | invariant | - | 1e-09 | melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | invariant | - | 1e-09 | pools per-note pitch, duration or velocity values over the song; reordering sections moves notes by whole bars without changing that multiset (engine-free songs) | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
