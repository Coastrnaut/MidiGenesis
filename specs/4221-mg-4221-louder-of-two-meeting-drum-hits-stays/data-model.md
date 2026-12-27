# Data Model: The louder of two meeting drum hits stays

## Place of a built note (`HitPlace`, one per built note)

| Field | Meaning |
|---|---|
| tick | after swing and `late=`, before the random shift, rounded down, at least 0; for a TAKE note its start; -1 when unknown |
| loud | the written loudness (1 to 127) after `vel=` and `fade=`, before the spread; for a TAKE note its velocity |
| line | the chart line of the note: its row or `N` line, or the TAKE line |
| written | the tick of its written step, before swing and `late=`; names the bar and step |

## Meeting hits

Built notes of one drum lane with the same pitch and the same `tick`. Drum lanes are the dialect's: industrial KICK SNARE HATS CYM TOMS
MACH; funk KICK SNARE HATS CYM TOMS CONGA PERC.

Which stays with `HITS louder`:

1. a TAKE note in the group: every TAKE note stays, every pattern hit goes;
2. else the hit with the highest `loud`; of equal ones, the one placed first.

## Lost louder hit (`LouderHitLost`)

| Field | Meaning |
|---|---|
| lane, pitch | the drum lane and the drum |
| lost | the places of the hits louder than the one that stays, in placing order |
| stays | the place of the loudest hit of the group that sounds |
| take | the staying hit is a TAKE note |

A group in which no hit sounds (another hit close behind took its room) is not listed.

## Chart document

`hitsLouder`: true when a `HITS louder` line was read. Default false.

## Rules version (`CheckRulesVersion`)

`id`, `chartVersion` (1, 2, 3), `fillsDrumRows` (MG-4253), `marks` (MG-4187), `hits` (MG-4221: the note is made and the line is read).
`hits` implies `marks`. 18 rows; see [contracts/chart-hits.md](contracts/chart-hits.md).
