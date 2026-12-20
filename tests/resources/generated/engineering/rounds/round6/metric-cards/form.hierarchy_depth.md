# Metric card: `form.hierarchy_depth`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | coordination |
| kind | descriptor |
| formula | n = bars to the last note end; for block sizes s in {1, 2, 4, 8, 16} bars, full blocks of s bars from bar 0; block content = set of (onset tick - block start tick, pitch) of pitched notes of positive duration starting in the block; a size counts when some block j repeats an earlier non-adjacent block i < j - 1 with Jaccard >= 0.9 (both non-empty); raw = counted sizes (0..5); normalized = raw / 5 (doubt descriptor until a relations result settles it, research ruling MG-2051 item 5) |
| units | block sizes (0..5) |
| scope | bars |
| direction | repetition happens at more levels of the bar hierarchy |
| unknown when | fewer than 8 bars |
| source | original implementation; formula from research ruling MG-2051 (2026-12-19) |

## Validity record

| field | value |
|---|---|
| construct | estimates: repetition happens at more levels of the bar hierarchy |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; formula from research ruling MG-2051 (2026-12-19) |
| known failure modes | doubt descriptor until a relations result settles it (research ruling MG-2051 item 5); no validity check recorded |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | undeclared | - | 0.0 | doubt (research ruling MG-2051): block contents compare (offset, pitch) pairs; whether every level survives a transposition is not yet settled by a relations result | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: without two declared sections the 8-bar blocks start at bar 0, so a shift that is not a multiple of 8 bars regroups the bars | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
| track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
| channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
| enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
| section_reorder | undeclared | - | 0.0 | doubt: bar self-similarity and section boundaries are recomputed on the reordered bars | untested | - |
| velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |

## Results

| field | result | citation |
|---|---|---|
| known-groups sensitivity | untested | - |
| monotonicity | untested | - |
| redundancy | untested | - |
