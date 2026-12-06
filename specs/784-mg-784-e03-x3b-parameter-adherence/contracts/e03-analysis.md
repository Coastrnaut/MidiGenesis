# Contract: E03 analysis adapter (checked on the frozen build; a difference is a deviation)

## Grid

| Parameter | Plan edit | Levels | Measured counterpart |
|---|---|---|---|
| density | `DENSITY v` on every TRACK line with ENGINE (existing DENSITY values on the line replaced, else added) | 0.0, 0.1, ..., 1.0 | note count of the song |
| energy | every SECTION `ENERGY v` (a ramp replaced) | 0.0, 0.1, ..., 1.0 | mean note velocity |
| swing | appended `TRACK E03_SWING { ENGINE groove_swing_riff; ROLE LEAD; PARAM swing = v }` | 0.0, 0.1, ..., 1.0 | mean beat fraction of off-beat onsets of track E03_SWING |
| velocity | `PARAM velocity = v` on every TRACK with ENGINE drums_*; none -> appended `TRACK E03_DRUMS { ENGINE drums_rock; ROLE DRUMS; PARAM velocity = v }` | 0.25, 0.375, ..., 1.5 | mean velocity of channel-10 notes |
| TENSION | every SECTION `TENSION v` | 0.0, 0.1, ..., 1.0 | MG-673 FR-003 tension index over the 33 points |

Interaction arm: TENSION x ENERGY in {0, 0.5, 1}^2, measured mean note velocity.
Seeds: the first 3 run seeds of the fixture manifest (20261203, 20261204, 20261205).

## Studio call

`midigenesis_ws studio export --input <edited.mgl> --format mid --out <dir> --seed S --json` -> exit 0 and
`<dir>/song.mid`. Exit None (timeout) or no envelope (crash) -> excluded; other non-zero -> `refused`.

## Result keys

Primary `p_raw` = max of the five one-sided Wilcoxon p (or sign test p under the runner's fallback). Secondaries carry
`id` (`E03.wilcoxon.<param>`, `E03.permutation.<param>`) and `p_raw`; no adjusted value anywhere.
