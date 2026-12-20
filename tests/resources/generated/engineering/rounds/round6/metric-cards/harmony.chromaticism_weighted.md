# Metric card: `harmony.chromaticism_weighted`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | versioned |
| kind | descriptor |
| formula | pitched notes (role not drums/percussion); non-scale = outside the scale of the song key, as harmony.chromaticism decides it; T = summed duration of pitched notes, T_pc = summed duration of non-scale pitch class pc; raw = sum over non-scale pitch classes of min(1, 12 x T_pc / T); normalized = raw / 5 clamped |
| units | weighted pitch classes (0..5) |
| scope | song (pitched tracks) |
| direction | more non-scale pitch classes, each counted by how long it sounds |
| unknown when | no pitched notes, or no pitched note time |
| source | original implementation; additive weighted form of harmony.chromaticism (MG-2063 AC-5, research ruling g019, 2026-12-19) |

## Validity record

| field | value |
|---|---|
| construct | estimates: more non-scale pitch classes, each counted by how long it sounds |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; additive weighted form of harmony.chromaticism (MG-2063 AC-5, research ruling g019, 2026-12-19) |
| known failure modes | catalogue descriptor beside the unchanged old id; the CHART, lock statistics and weight profiles read the old id (research ruling g019); no validity check recorded |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
| time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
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
