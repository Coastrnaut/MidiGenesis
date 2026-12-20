# Metric card: `texture.onset_alignment_excess`

Generated (MG-733) by `midigenesis_ws studio metrics card --all --markdown <folder>` from the metric registry and the cited result files. Interpretation: diagnostic, not quality (the value describes the music, it does not rate it). A result reads `untested` until a cited result file supports it.

## Definition

| field | value |
|---|---|
| family | coordination |
| kind | descriptor |
| formula | parts = tracks with at least 8 distinct onsets of notes of positive duration; for an ordered pair (A pitched, B any other part) value = share of A's onsets with a B onset within +-w ticks, w = PPQ / 8; reference = mean of that share over the whole-bar circular shifts of B by k = 1..n-1 bars (n = bars to the last note end; an onset at bar b, offset o moves to bar (b + k) mod n, offset min(o, that bar's length - 1)); excess = value - reference; raw = mean excess over pairs; normalized = (raw + 1) / 2 |
| units | share (-1..1) |
| scope | part pairs |
| direction | parts start notes together more often than the same parts shifted by whole bars |
| unknown when | song shorter than 2 bars; no pair of a pitched part and another part with at least 8 onsets each; more than 16 such parts or 512 bars |
| source | original implementation; formula from research ruling MG-2051 (2026-12-19) |

## Validity record

| field | value |
|---|---|
| construct | estimates: parts start notes together more often than the same parts shifted by whole bars |
| evidence status | unchecked |
| reference | no validity check recorded; registry source: original implementation; formula from research ruling MG-2051 (2026-12-19) |
| known failure modes | none recorded (no validity check) |
| interpretation | diagnostic, not quality |

## Relations (declared before testing; verdict from a cited result)

| relation | declared | map | tolerance | reason | verdict | citation |
|---|---|---|---|---|---|---|
| transpose | invariant | - | 1e-09 | reads no pitch of a pitched note (timing, velocity, counts, sections, or drum pitches on channel 10, which transposition leaves unchanged) | untested | - |
| tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
| time_shift:bars | undeclared | - | 0.0 | doubt: the whole-bar circular shift reference wraps over bars 0..n-1, so added or removed leading bars change which bars a shift pairs | untested | - |
| time_shift:ticks | undeclared | - | 0.0 | doubt: groups notes by bar; a sub-beat shift moves notes near a bar line into the neighbouring bar | untested | - |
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
