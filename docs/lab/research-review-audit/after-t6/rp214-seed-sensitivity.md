# RP-214 Seed sensitivity: protocol (fixed before the run) and report

Written 2026-12-10 ~19:35 EST by a research agent, outcome blind. Base commit 23c675bff. Spec:
`specs/rp-214-seed-sensitivity/`.

Ledger acceptance (verbatim): "Seed set and spread statistic committed (sha) before the run; per-metric spread across
that seed set; no pooling with RC1".

**Fixed part.** Everything above "## Report" is fixed when the research lead commits this file. After that commit it
is never edited; a change is a dated deviation note in "## Deviation notes", and the original text stays. Adding the
MIDI-lane plan rows by the rule of section 4, in a commit of its own before the first compile, is not an edit.

**Outcome blind.** Written without reading any run folder, cells file, MidiGenesis-out content, lane-log result field,
rulings-2026-12-10.md, E09 result or holdout path. Run only after T6 (research's release of RC1 results) and, for the
MIDI-lane strata, after the MIDI lane closes; offline, 0 USD, on copied released or bin-root binaries named with their
sha256 by a later scoped brief; never a gate or slot build. No quality claim: spread is variability only.

## 1. Sources

| Source | Where | Use |
|---|---|---|
| steer.md 844e3741f §8 | item 5 "seed sensitivity" | scope |
| steer12-6-research-input.md | §5 step 4 (l.132) "only what E09 leaves open, mainly the MIDI-lane songs by build"; §2 item 6 (l.63) never pool builds, T2 cells or RC1 | narrowing, strata |
| E09 | docs/lab/round6/experiments-r6.md §E09 (design text only) | not repeated: E09 reports ICC on its own 24 briefs |

## 2. Seed set and what varies

- **Seeds**: 7101, 7102, 7103, 7104, 7105, 7106, 7107, 7108, 7109, 7110 (ten; outside E09's 20261203 family).
- **What varies**: only the compile seed of a fixed plan. The plan text, the binary and every option stay fixed within
  a stratum. Each stratum is compiled with its own build's binary.
- **Determinism check**: one plan per stratum is compiled twice at seed 7101; the two outputs must be byte-identical,
  or the stratum is reported "not deterministic" and its spreads are not reported.

## 3. Spread statistic

For metric m and plan p, let x_1..x_k be the values of m on the seeds that gave a value (k <= 10).

- **Per plan**: s(m, p) = sample standard deviation of x_1..x_k, with divisor k - 1. Needs k >= 5; otherwise "too few
  values" (counted). Unit = the metric's own unit.
- **Per stratum**: over the plans with a value: the median of s(m, p); the 90th percentile by nearest rank (the value
  at position ceil(0.9 x n) of the sorted list); and the count of plans with s(m, p) = 0.
- An undefined metric value on a seed (no chords, no melody) is "undefined", counted, and left out of x.
- A failed compile on a seed is a technical failure with its exit code, counted and listed; no seed is replaced.

## 4. Strata and plans in scope

| Stratum | Plans | Binary |
|---|---|---|
| D (dev fixtures) | the 4 album fixtures below | copied released `studio` (sha256 in the run log) |
| MF (MIDI lane, frozen build) | every song in the MIDI lane's index (at its committed sha) with a kept plan .mgl, built on the frozen build | the frozen bin-root `studio` (copy) |
| MO (MIDI lane, optimised build) | the same rule for the optimised (reserve) build | the reserve-build `studio` (copy) |

No number is combined across D, MF and MO, or with any RC1 or T2 number. T2 cells, if their plans are kept, are a
sub-table of their build's stratum, labelled by cell, never combined with other cells.

Dev rows (fixed now):

| Plan id | Path | git blob |
|---|---|---|
| D1 | tests/fixtures/album/01_ignition.mgl | 0823ecb44869a1386887c306ae95ee47082e3dbd |
| D2 | tests/fixtures/album/02_long_watch.mgl | 12db0f6c329861e4c6c54217b8982b771e9766f1 |
| D3 | tests/fixtures/album/03_squall_line.mgl | 98c53cd1ceafa9a0b2db2a471381fb3d07d13a18 |
| D4 | tests/fixtures/album/04_first_light.mgl | 7f461dec20b8f37592e4f3577fb1357e3ad1554e |

MIDI-lane rows (MF, MO; added before the first compile, with plan sha256 and index sha): *empty until then.* Songs with
no kept plan are counted as "no plan kept".

## 5. Metrics (fixed list)

harmony.chord_tone_ratio, harmony.dissonance_rate, harmony.voice_leading_smoothness, melody.stepwise_ratio,
melody.interval_entropy, melody.motif_recurrence, rhythm.syncopation, rhythm.groove_consistency,
arrangement.register_collisions, arrangement.section_contrast, song.melody_chord_tone_time, song.hook_recurrence.
A name missing from a stratum binary's catalog is reported "not in catalog" for that stratum.

## Deviation notes

*None.*

## Report

Status: **open (blocked: T6; MF and MO also blocked on the MIDI lane close)**. Protocol sha: *(research lead commit)*.
Run log: *(path)*. Binaries: *(path, sha256 per stratum)*.

Each table: one row per metric; columns plans with value, median s, P90 s, plans with s = 0, too few values,
undefined, technical failures.

### Stratum D

| Metric | Plans | Median s | P90 s | s = 0 | Too few | Undefined | Failures |
|---|---|---|---|---|---|---|---|
| harmony.chord_tone_ratio | | | | | | | |
| harmony.dissonance_rate | | | | | | | |
| harmony.voice_leading_smoothness | | | | | | | |
| melody.stepwise_ratio | | | | | | | |
| melody.interval_entropy | | | | | | | |
| melody.motif_recurrence | | | | | | | |
| rhythm.syncopation | | | | | | | |
| rhythm.groove_consistency | | | | | | | |
| arrangement.register_collisions | | | | | | | |
| arrangement.section_contrast | | | | | | | |
| song.melody_chord_tone_time | | | | | | | |
| song.hook_recurrence | | | | | | | |

### Stratum MF

Same 12 rows as stratum D. *Empty until the run.*

### Stratum MO

Same 12 rows as stratum D. *Empty until the run.*

### Failures

*None recorded (not run).*

Wording check (after the fill: no sentence or number combines strata or RC1; date EST, checker): *open.*
