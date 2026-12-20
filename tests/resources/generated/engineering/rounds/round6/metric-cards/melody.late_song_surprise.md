# Metric card: `melody.late_song_surprise`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | coordination |
| kind | descriptor |
| formula | lead line = the melody line of the melody metrics (MG-617: top note per onset of the melody tracks); each pitch event's information content IC = -log2 P from a PPM model over orders 0..3 (interpolated escape method C, P_k(x) = (c(x) + d P_{k-1}(x)) / (t + d), order -1 uniform 1/128, unseen contexts skipped) trained online on the song's earlier events only; n = bars to the last note end, q = ceil(n / 4); early IC = mean over events starting in bars < q, late IC = mean over bars >= n - q; raw = late IC; normalized = min(1, raw / 7); the explanation gives early IC, late - early and predictability = -late IC (doubt descriptor until a relations result settles it, research ruling MG-2051 item 5) |
| units | bits |
| scope | lead line |
| direction | the last quarter of the song is less predictable from what came before |
| unknown when | fewer than 32 lead notes, or no lead event in the first or the last quarter of the bars |
| source | original implementation; formula from research ruling MG-2051 (2026-12-19); PPM after Pearce 2005 and Pearce and Wiggins 2012 (concept only) |

## Validity record

| field | value |
|---|---|
| construct | estimates: the last quarter of the song is less predictable from what came before |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; formula from research ruling MG-2051 (2026-12-19); PPM after Pearce 2005 and Pearce and Wiggins 2012 (concept only) |
| known failure modes | doubt descriptor until a relations result settles it (research ruling MG-2051 item 5); no validity check recorded |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | undeclared | - | 0.0 | doubt (research ruling MG-2051): a PPM model over absolute pitches; a transposition renames every symbol, and whether the information content stays equal is not yet settled by a relations result | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: the first and last quarters are counted in bars from bar 0, so added leading bars move notes between quarters | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
| track_reorder | invariant | - | 1e-09 | melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch | untested | - |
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
