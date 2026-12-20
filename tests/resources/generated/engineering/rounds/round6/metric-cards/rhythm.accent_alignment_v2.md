# Metric card: `rhythm.accent_alignment_v2`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | versioned |
| kind | conformance |
| formula | as rhythm.accent_alignment, except an onset is strong when it starts exactly on a group start of its own bar's beat grouping: the song metadata analysis.grouping ("3+3+2", positive integers in units of the metre's denominator) when its sum equals the bar's numerator, else the default (x/8 with x divisible by 3: threes; other x/8 with x >= 4: twos with a final three when x is odd; x/8 below 4: one group; every other metre: one group per beat); unit = bar length / numerator; raw = clamp01(0.5 + (mean strong velocity - mean weak velocity) / 64) |
| units | velocity balance (0.5 = none) |
| scope | song (all tracks) |
| direction | notes on group starts are played louder than other notes |
| unknown when | fewer than four onsets, or onsets only on or only off group starts |
| source | original implementation; versioned fix of rhythm.accent_alignment (MG-2074, research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id) |

## Validity record

| field | value |
|---|---|
| construct | estimates: notes on group starts are played louder than other notes |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; versioned fix of rhythm.accent_alignment (MG-2074, research ruling g019, 2026-12-19: the old id is unchanged and the CHART reads the old id) |
| known failure modes | catalogue descriptor beside the unchanged old id; the CHART, lock statistics and weight profiles read the old id (research ruling g019); no validity check recorded |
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
| section_reorder | invariant | - | 1e-09 | pools per-note positions relative to the bar; sections move by whole bars, so the multiset of positions is unchanged (engine-free songs, one meter) | untested | - |
| velocity_scale | known-change | does not move away from 0.5 | 0.0 | 0.5 + d/64 clamped, d = on-beat minus off-beat mean velocity; MG-287's velocity x0.82 scales each velocity before integer rounding and clamping, so \|d\| does not grow and \|value - 0.5\| does not increase; the value moves by up to 0.18 \|d\| / 64, more than 0.05 once \|d\| > 17.8 (MG-1058, R12 3.5 fixture A1: 0.875 to 0.796875) | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
