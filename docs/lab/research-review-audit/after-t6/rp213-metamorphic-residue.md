# RP-213 Metamorphic residue: relation list (fixed before the run) and report

Written 2026-12-10 ~19:30 EST by a research agent, outcome blind. Base commit 23c675bff. Spec:
`specs/rp-213-metamorphic-residue/`.

Ledger acceptance (verbatim): "Relation list committed (sha) before the run; each relation has planted inputs and
expected invariance; failures listed".

**Fixed part.** Everything above "## Report" is fixed when the research lead commits this file. After that commit it
is never edited; a change is a dated deviation note in "## Deviation notes" (what, why, before or after any case), and
the original text stays. Adding component rows by the enumeration rule (section 4) before the first case, in a commit
of its own, is not an edit.

**Outcome blind.** Written without reading any run folder, cells file, MidiGenesis-out content, lane-log result field,
rulings-2026-12-10.md, E41 result or holdout path. Run only after T6 (research's release of RC1 results), offline,
0 USD, on a copied released or bin-root `studio` named with its sha256 by a later scoped brief; never a gate or slot
build. No quality claim: the report gives relation pass/fail counts only.

## 1. Sources

| Source | Where | Use |
|---|---|---|
| steer.md 844e3741f §8 | "Research order after T6 ($0)" item 4 | scope |
| steer12-6-research-input.md | row 10 (l.22), §5 step 3 (l.131) | "narrow to the residue ... so no frozen design is repeated" |
| E41 | docs/lab/round6/experiments-r6.md §E41 (read only, design text only) | the seven relations not repeated here |

E41's relations (names only): transposition, tempo scaling, time shift, track reorder, MIDI channel remap, enharmonic
respelling, section reorder.

## 2. Inputs (planted base fixtures)

| Id | Path | git blob | sha256 (first 20 hex) |
|---|---|---|---|
| F1 | tests/fixtures/album/01_ignition.mgl | 0823ecb44869a1386887c306ae95ee47082e3dbd | c3fe38b18e846bcce0ec |
| F2 | tests/fixtures/album/02_long_watch.mgl | 12db0f6c329861e4c6c54217b8982b771e9766f1 | c2c3a55d1f1190166b7d |
| F3 | tests/fixtures/album/03_squall_line.mgl | 98c53cd1ceafa9a0b2db2a471381fb3d07d13a18 | c896f52b703d0004ad07 |
| F4 | tests/fixtures/album/04_first_light.mgl | 7f461dec20b8f37592e4f3577fb1357e3ad1554e | abb15c4e3802b6d5b793 |

Each base fixture is compiled at seeds 7001, 7002 and 7003 with the run binary; the compiled song is the input of the
transform. No RC1 record, MIDI-lane song or holdout file is an input.

## 3. Relations

Expectation codes: **INV** = the component's output is unchanged (numbers equal within 1e-9, notes equal as multisets);
**EQV(map)** = the output changes exactly by the stated map; **NA** = the relation does not apply to that class
(counted separately, never a pass).

| Id | Transform | Component rule | Expectation | Planted pass input | Planted violating control (must be flagged) | Differs from E41 |
|---|---|---|---|---|---|---|
| R01 | Scale every note velocity by 0.5, round, clamp to 1..127 | metrics and analyzers of pitch, interval, rhythm, structure | INV; dynamics metrics NA | F1-F4 x 3 seeds, velocities scaled | Same input with one note's pitch +1 | none (E41 has no dynamics relation) |
| R02 | Reorder events that share one tick (note-ons of a chord) | every metric, analyzer, SMF reader | INV | F1-F4, chord note-ons reversed at each tick | Same input with one simultaneous note moved +1 tick | none |
| R03 | Change ticks per quarter 480 to 960, all times doubled | every metric, analyzer | INV | F1-F4 exported, re-timed | Same input with tempo meta doubled too (real tempo change) | time shift / tempo scaling (no musical time change here) |
| R04 | Write the same song as SMF format 0 and as format 1 | SMF reader, every metric via import | INV | F1-F4 exported both ways | Format 0 file with one channel's notes deleted | track reorder (container change, not order) |
| R05 | Invert every non-drum pitch around the song's tonic (p -> 2t - p) | interval-magnitude metrics (for example melody.stepwise_ratio, melody.interval_entropy, melody.leap_recovery) | INV; scale/key metrics NA | F1-F4 inverted | Inversion that also adds +1 to every second note | transposition (mirror, not shift) |
| R06 | Reverse note order in time within each track (retrograde) | interval-histogram and pitch-histogram metrics (melody.interval_entropy, melody.pitch_entropy, melody.range_usage) | INV; cadence, contour and phrase metrics NA | F1-F4 reversed per track | Retrograde with one interval doubled | none |
| R07 | Add one empty track (no notes) | every metric, analyzer, engine catalog reader | INV | F1-F4 with an empty track | Added track with one note at bar 1 | track reorder |
| R08 | Export to SMF, re-import, export again | export path, SMF reader | EQV(second export byte-identical to first) | F1-F4 | Second export with one note's duration shortened by 1 tick | none |
| R09 | Regenerate a bar range on an unlocked track while lead tracks are locked | engines and region regeneration | INV for every locked note (D_lock = 0) | F1-F4, region bars 9-12 on BASS | Same regeneration with a locked lead note edited by the harness | none |
| R10 | Change the compile seed on a plan whose lead tracks are written THEME lines | engines (themed tracks) | INV for themed tracks; engine tracks NA | F1-F4 seeds 7001 vs 7002, LEAD_* tracks | Theme with one note shifted by the harness | none |
| R11 | Duplicate one section (append a copy of the last section) | per-bar average metrics (rhythm.density_consistency, harmony.chord_tone_ratio) | INV within 1 / bars ratio bound stated per metric at enumeration; totals NA | F1-F4 with OUTRO duplicated | Duplicate with its notes transposed +7 | section reorder |
| R12 | Change MGL whitespace and comments only (reformat) | MGL parser, compiler, every component via compile | INV (compiled SMF byte-identical) | F1-F4 reformatted by `mgl format` and by adding comments | Reformat that also changes one TEMPO value | enharmonic respelling (text change of a different kind) |
| NC1 | Random pitch remap (seeded) declared INV | pitch-order metrics | must be flagged as a violation | F1 seed 7001 | (this row is itself the control) | as E41's negative control, on the residue components |

A relation x component pair is **void** if its planted violating control is not flagged; a void pair is reported as
void, never as a pass. If NC1 is not flagged, the whole run is void.

## 4. Components (enumeration rule)

Components = every metric, catalog engine and analyzer in the run binary's catalog at the release-candidate sha.
All twelve relations are new against E41, so every component is in scope for them; components absent from E41's
component list (R6-140) are marked "new" in the list. The list is written below, in a
commit of its own, before the first case. Expectation by class:

| Class | R01 | R02 | R03 | R04 | R05 | R06 | R07 | R08 | R09 | R10 | R11 | R12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| pitch metrics | INV | INV | INV | INV | NA | INV | INV | NA | NA | NA | INV* | INV |
| interval metrics | INV | INV | INV | INV | INV | INV | INV | NA | NA | NA | INV* | INV |
| rhythm metrics | INV | INV | INV | INV | INV | NA | INV | NA | NA | NA | INV* | INV |
| structure metrics | INV | INV | INV | INV | INV | NA | INV | NA | NA | NA | NA | INV |
| dynamics metrics | NA | INV | INV | INV | INV | NA | INV | NA | NA | NA | INV* | INV |
| engines | NA | NA | NA | NA | NA | NA | INV | NA | INV | INV | NA | INV |
| analyzers | INV | INV | INV | INV | NA | NA | INV | NA | NA | NA | NA | INV |
| export / SMF reader | NA | INV | INV | INV | NA | NA | INV | EQV | NA | NA | NA | INV |

INV* = per-bar averages only; the bound is written beside each metric at enumeration. A component in two classes takes
the stricter expectation (INV over NA).

**Case counts.** Every applicable pair: 4 fixtures x 3 seeds = 12 planted cases plus 200 seeded generated cases per
relation and component class (generator seed 7004). A pair with 0 violations bounds the violation rate below 3/200 =
0.015 (rule of three), stated as the detectable rate. A crash or timeout is a technical failure with its exit code,
counted and listed, never a pass.

Component list (added before the first case): *empty until then.*

## Deviation notes

*None.*

## Report

Status: **open (blocked: T6)**. List sha: *(research lead commit)*. Run log: *(path)*. Binary: *(path, sha256)*.

| Relation | Pairs applicable | Cases | Violations | NA | Technical failures | Control flagged | Void |
|---|---|---|---|---|---|---|---|
| R01 | | | | | | | |
| R02 | | | | | | | |
| R03 | | | | | | | |
| R04 | | | | | | | |
| R05 | | | | | | | |
| R06 | | | | | | | |
| R07 | | | | | | | |
| R08 | | | | | | | |
| R09 | | | | | | | |
| R10 | | | | | | | |
| R11 | | | | | | | |
| R12 | | | | | | | |
| NC1 | | | | | | | |

Failures (every violation, void control and technical failure): component, relation, input id, seed, counterexample.

*None recorded (not run).*
