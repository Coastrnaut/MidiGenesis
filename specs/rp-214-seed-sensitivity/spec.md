# Feature Specification: Seed sensitivity (RP-214)

**Feature Directory**: `specs/rp-214-seed-sensitivity`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-214 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f §8 "Research order after T6 ($0)" item 5, offline). Narrowing:
steer12-6-research-input.md §5 step 4 ("only what E09 leaves open, mainly the MIDI-lane songs by build") and §2 item 6
(never pool frozen-build and optimised-build songs, or T2 cells, with each other or with RC1). Registered design that
must not be repeated: E09 in `docs/lab/round6/experiments-r6.md` (24 briefs x 20 seeds, ICC; read only). Acceptance:
"Seed set and spread statistic committed (sha) before the run; per-metric spread across that seed set; no pooling with
RC1".

## Context

E09 measures seed-to-seed against between-brief variance on its own registered briefs. It does not say how much the
offline compile of a fixed plan varies with the seed on the MIDI-lane plans, nor per build. This feature fixes, before
any run, the seed set, the spread statistic, the metric set and the strata, so the offline recompile of fixed plans at
those seeds can be reported per metric and per build, with no pooling with RC1 or across strata.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which seeds? → A: Ten seeds, 7101, 7102, 7103, 7104, 7105, 7106, 7107, 7108, 7109, 7110 (outside E09's 20261203
  family), the same list in every stratum.
- Q: Which spread statistic? → A: Per metric and plan, the sample standard deviation (n - 1) of the metric across the
  seeds that gave a value (at least 5 needed, else "too few values"); per stratum, the median and the 90th percentile
  (nearest rank) of those per-plan values, and the count of plans with spread 0. Unit = the metric's own unit.
- Q: Which metrics? → A: Twelve catalog metrics: harmony.chord_tone_ratio, harmony.dissonance_rate,
  harmony.voice_leading_smoothness, melody.stepwise_ratio, melody.interval_entropy, melody.motif_recurrence,
  rhythm.syncopation, rhythm.groove_consistency, arrangement.register_collisions, arrangement.section_contrast,
  song.melody_chord_tone_time, song.hook_recurrence. A name missing from a binary's catalog is reported "not in catalog".
- Q: Which plans are in scope? → A: Dev stratum: the 4 album dev fixtures. MIDI-lane strata: every song with a kept plan
  .mgl in the MIDI lane's index at its committed sha, split by build; the plan list is committed before the run.
- Q: What is varied? → A: Only the compile seed of a fixed plan; the plan text, binary and options stay fixed per
  stratum, and each stratum uses its own build's binary.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seed set, statistic and strata fixed before any run (Priority: P1)

**Why this priority**: the acceptance requires both committed (sha) before the run.

**Independent Test**: The protocol file names the seed list (explicit integers), the spread statistic with its formula,
the metric list, the strata, the plan scope rule, and the report shell with one empty row per metric and stratum.

**Acceptance Scenarios**:

1. **Given** the protocol, **Then** the seed set is an explicit list, not a rule to be applied later.
2. **Given** the protocol, **Then** the spread statistic is defined with its formula, its unit and how a metric with
   no value on some seeds is handled.
3. **Given** the protocol, **Then** each stratum (dev fixtures, MIDI-lane frozen build, MIDI-lane optimised build) has
   its own report table, and no table or sentence combines strata or RC1.

### User Story 2 - Per-metric spread after T6 (Priority: P2)

**Independent Test**: After T6, each stratum table has, per metric, the spread statistic over the seed set, the plan
count, the failure count, and the protocol sha.

**Acceptance Scenarios**:

1. **Given** the committed seeds, **When** fixed plans are recompiled offline at each seed, **Then** each metric's
   spread is reported per stratum.
2. **Given** a seed whose compile fails, **Then** it is counted and listed, never replaced by another seed.

### Edge Cases

- A plan with no seed dependence (the compile is identical across seeds): spread 0, reported as such.
- A metric undefined on a song (no chords, no melody): counted as "undefined", excluded from that metric's spread with
  the count shown.
- A MIDI-lane plan without a kept .mgl: listed in the scope accounting as "no plan kept", not analysed.
- A build binary not available for a stratum: the stratum is "not run (binary unavailable)".
- A crash or timeout of an analysis step is counted as a technical failure with its exit code and listed, never
  dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be one research file under `docs/lab/research-review-audit/after-t6/`, committed by
  the research lead before the run; the report cites its sha.
- **FR-002**: The seed set MUST be an explicit integer list fixed in the protocol, disjoint from E09's 20261203 family
  values used by E09.
- **FR-003**: The spread statistic MUST be defined with formula and unit; per metric, per plan, then summarised per
  stratum by a stated rule.
- **FR-004**: The metric set MUST be a fixed list in the protocol (names as in the product metric catalog).
- **FR-005**: Strata MUST be reported separately: dev fixtures, MIDI-lane frozen-build plans, MIDI-lane optimised-build
  plans (each recompiled with its own build's binary); 0 numbers pooled across strata or with RC1.
- **FR-006**: The run is offline, 0 USD, on released or bin-root binaries only (no build, gate or slot binary), and
  only after T6.
- **FR-007**: Every failed or undefined case is counted and listed; no seed is substituted or dropped.
- **FR-008**: Outcome blind until the run (no run folder, cells file, MidiGenesis-out content, lane-log result field,
  rulings-2026-12-10.md, E09 result or holdout path read while writing the protocol).
- **FR-009**: No quality claim; spread is reported as variability only.
- **FR-010**: Only the compile seed varies; plan text, binary and options are fixed per stratum (Clarifications).
- **FR-011**: After the fixing commit the fixed part of the protocol MUST NOT be edited; any change is a dated deviation
  note under it (what, why, before or after any run), and the original text stays. Adding rows by the stated scope or
  enumeration rule before the run, committed before the first case, is not an edit.

### Key Entities

- **Seed set**: explicit list, protocol sha.
- **Plan in scope**: stratum, plan id, plan hash, source path.
- **Spread row**: stratum, metric, plans, seeds, statistic value, undefined count, failure count.

## Success Criteria *(mandatory)*

- **SC-001**: Protocol commit sha earlier than the first run log line.
- **SC-002**: After the run, 100% of metric x stratum cells are filled or marked with a reason.
- **SC-003**: 0 pooled numbers across strata or with RC1 (wording check line in the report).
- **SC-004**: 100% of failed or undefined cases counted.

## Assumptions

- The offline recompile of a plan at a given seed is deterministic for a given binary (E01/E26 methods); the run
  checks one repeat per stratum.
- The MIDI-lane plans become readable to research only after T6 and the MIDI lane's close.
- Times EST.
- The run is done by research or the lead under a later scoped brief that names the runner and the copied binary
  (path and sha256); this feature runs nothing now.
- T6 is research's release of RC1 results (alloc-research.md §0); no run starts before it.
