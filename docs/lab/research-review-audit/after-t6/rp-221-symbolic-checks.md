# RP-221 Symbolic checks: check list and protocol (not run)

Date: 2026-12-10 EST. Feature: RP-221 (`specs/rp-221-symbolic-checks/`). Sources: steer.md 844e3741f §8 "Research
order after T6 ($0)" item 12; `steer12-6-research-input.md` §5 item 13 (renderer-independent checks; acoustic checks
stay product QA, OPP-21). Status: protocol, not run. Written outcome blind: no run output, result file or ruling was
read. Blockers: T6; released binaries for executor binding; the research lead's commit of this file; the lead's
hashed song list.

## 1. Rules

1. Every check is symbolic (score) or event-level (exported MIDI events). No check takes audio, a rendering or a
   loudness value as input; those stay product QA (MG-1090).
2. Validity: a check is `valid` only when its planted pass gives `pass` and its planted fail gives `fail`. One
   mislabel makes it `invalid`; an invalid check is never applied to a song. No released executor: `not_run (no
   executor)`.
3. Executor binding: before the commit, each check is bound to a released command or metric of the released binaries
   (documented commands only), with the mapping from its output to `pass` / `fail` written in the table (for example
   "count = 0 is pass"; "parser rejects the file" counts as `fail` where stated). Research writes no checker code.
   Binding is the last edit before the commit.
4. Version: the research lead commits this file and records its sha in §4 before the first row. Any later edit is a
   new dated version, and rows already filled keep the version they used.
5. Row labels: `pass`, `fail (where: track, tick)`, `not_applicable (not declared)`, `not_run (reason)`. A check that
   needs a declared value the song does not declare is `not_applicable`; research never invents a threshold.
6. Songs: only from the lead's hashed list after T6; one table per build and lane, never pooled; nothing from a
   sealed or held-out set is read.
7. Claims: only "check X gave pass on k of n named songs". No quality claim. Results here never replace or re-report a
   registered entry (E07, E49) or a product test.

## 2. Check list

| Id | Level | Rule | Declared input | Overlap | Executor and mapping |
|---|---|---|---|---|---|
| S01 | event | every note-on has a matching note-off (same channel and pitch) before end of track | none | E07 event classes | bound at release |
| S02 | event | no note with duration 0 ticks | none | E07 | bound at release |
| S03 | event | no two notes of the same pitch overlap on one channel | none | E07 | bound at release |
| S04 | score | every note velocity is 1-127 | none | E49 (grammar) | bound at release; parser rejection = fail |
| S05 | event | no note starts or ends after the declared song end | song end tick | none | bound at release |
| S06 | event | every drum-channel (10) pitch is in the declared drum map | drum map | none | bound at release |
| S07 | event | tempo and meter events only at tick 0 or at bar starts | none | E07 | bound at release |
| S08 | event | each track uses one channel | none | E07 | bound at release |
| S09 | score | every note of a track lies in its declared range | track range | none | bound at release |
| S10 | score | no onset outside the declared scale on a track declared scale-only | key, scale-only role | none | bound at release |
| S11 | score | no melodic leap above the declared limit in a monophonic track | leap limit | none | bound at release |
| S12 | score | a locked track is unchanged (notes, program, channel) across an edit | lock set | lock tests | bound at release |

## 3. Planted fixtures

Base song B: 480 ticks per quarter, 4/4, 120 bpm, declared end tick 3840 (2 bars). One track `lead`, channel 1,
program 0. Notes (pitch at tick, all duration 480, velocity 80): 60@0, 64@480, 67@960, 72@1440, 67@1920, 64@2400,
62@2880, 60@3360. Largest leap 5 semitones; all notes in C major; range 60-72.
Each fixture is B with exactly the change listed. Only the declared input of its own check is declared.

| Fixture | Expected | Definition |
|---|---|---|
| S01-P | pass | B as exported |
| S01-F | fail | B with the note-off of 72@1440 removed (event file) |
| S02-P | pass | B |
| S02-F | fail | B with 64@480 given duration 0 |
| S03-P | pass | B |
| S03-F | fail | B plus 60@240 duration 480 on channel 1 |
| S04-P | pass | B |
| S04-F | fail | B with 64@480 at velocity 0 in the score |
| S05-P | pass | B, end 3840 declared |
| S05-F | fail | B plus 60@3840 duration 480, end 3840 declared |
| S06-P | pass | B plus track `drums` on channel 10, map {36, 38, 42} declared: 36@0, 38@960, 42@0, 42@480, 42@960, 42@1440 (duration 120, velocity 90) |
| S06-F | fail | S06-P with 42@480 changed to pitch 99 |
| S07-P | pass | B with tempo 120 at tick 0 and tempo 100 at tick 1920 |
| S07-F | fail | B with tempo 120 at tick 0 and tempo 100 at tick 1000 |
| S08-P | pass | B |
| S08-F | fail | B with 67@960 on channel 2 in track `lead` |
| S09-P | pass | B, range 55-79 declared for `lead` |
| S09-F | fail | B with 72@1440 changed to 84, range 55-79 declared |
| S10-P | pass | B, C major declared and `lead` declared scale-only |
| S10-F | fail | B with 64@480 changed to 63, same declarations |
| S11-P | pass | B, `lead` monophonic with leap limit 12 declared |
| S11-F | fail | B with 72@1440 changed to 86, same declaration |
| S12-P | pass | before: B plus track `bass` channel 2, 36@0 duration 1920; `lead` locked. after: `bass` note changed to 38 |
| S12-F | fail | same before; after: `bass` changed to 38 and `lead` 64@480 changed to 65 |

## 4. Report (empty until the run)

- List sha (research lead commit): __
- Released binary sha256 and build: __
- Fixture rows (check, fixture, sha256, expected, observed): 0 rows
- Check status (valid / invalid / not_run (no executor)): __
- Songs: none until the lead's list. Song tables (per build and lane): 0 rows
- Wording check (claims only of the §1.7 form): __
