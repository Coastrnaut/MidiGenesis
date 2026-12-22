# Feature Specification: Melody metrics in plan auditions, re-fitted motifs and a restricted screen (MG-2304)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2304-mg-2304-extends-mg-079-melody-metrics`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2304 (R8-031), rule-8 extensions of the passed MG-079 melody metrics, started under owner decisions 311 and
323 (group R7-G062, evaluation). AC-1: audition a plan change with a fixed seed @ the comparison report. AC-2: re-fit a
fixed motif to a transposed progression @ the melody track. AC-3: restrict similarity to a chosen instrument and feature
@ `originality_screen.json`.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

Autonomous run: answers are documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Which metrics does the plan diff block list? → A: Every registered metric whose category is melody, in registry order, read from the existing symbolic metric engine; values are copied, never recomputed differently, so no stored value or CHART input changes.
- Q: Does the plan diff seed apply to both sides? → A: The "before" side is the current head score as stored (no recompile); the "after" side is the preview compile with `--seed` (default 1, as today). An unchanged plan compiled with the same seed as the stored song gives deltas 0; the test compiles the base plan with seed 7 first, then diffs.
- Q: How are screen track names matched? → A: Exactly, case-sensitive, against track names; duplicates in the list are refused with `screen.tracks` (as is an empty list).
- Q: Is the restriction recorded when not given? → A: No: `restricted_to` appears only when a restriction is set, so unrestricted reports stay byte-identical.
- Q: Where do the new tests live? → A: AC-1 and AC-3 as CLI script tests `backlog.r8_031.ac01` and `backlog.r8_031.ac03` on midigenesis_ws; AC-2 as a core test `backlog.r8_031.ac02` that compiles both plans in code and calls the same analysis the analyze command uses.

## Background

MG-079 measures contour, motif recurrence (transposition-invariant interval 4-grams), interval distribution, stepwise
ratio, leap recovery, entropy and phrase development. `studio plan diff` already previews how a song would change if an
edited plan were compiled with a given seed, but only as note counts by track and section: it does not say how the
melody metrics move. The originality screen compares every pitched track, and in `all_voice` mode both the interval and
the contour representation; a musician cannot ask about one instrument or one feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear what a plan change does to the melody (Priority: P1)

A musician edits a plan and runs `studio plan diff --mgl edited.mgl --input song --seed 7 --melody-metrics`. Besides the
existing change counts, the report lists every MG-079 melody metric before and after, with the change, both computed with
seed 7, so the difference comes from the plan edit alone.

**Why this priority**: AC-1.

**Independent Test**: a plan whose lead motif changes from steps to leaps: with the same seed, `melody.stepwise_ratio`
falls and `melody.motif_recurrence` is reported before and after; the unchanged plan, on a song compiled from it with the same seed, gives every delta 0.

**Acceptance Scenarios**:

1. **Given** `--melody-metrics`, **Then** the result has `melody_metrics` {seed, rows[] of {metric, before, after,
   delta, unknown_before, unknown_after}} for the melody category metrics in registry order.
2. **Given** the same plan twice with the same seed, **Then** every delta is 0.
3. **Given** no `--melody-metrics`, **Then** the output is byte-identical to today's.
4. **Given** a metric that is unknown on one side, **Then** its delta is null and the unknown flag is set.

### User Story 2 - A motif re-fitted to a transposed progression (Priority: P2)

A developer checks that the motif measure sees a fixed motif as the same motif when the whole progression moves to
another key and the motif follows it by transposition.

**Why this priority**: AC-2 (a test addition).

**Independent Test**: a plan with a 2-bar motif repeated over | C | F | G | C |, compiled once as written and once with
every chord moved up a fourth and the theme set to `FOLLOW HARMONY ... TRANSPOSE`: `analyze --melody-track Lead` gives
the same `melody.motif_recurrence` value to 6 decimals.

**Acceptance Scenarios**:

1. **Given** the two plans, **When** analysed with `--melody-track` on the lead, **Then** `melody.motif_recurrence`
   is equal; the pitches differ by exactly 5 semitones note for note.
2. **Given** the same transposed plan with `SNAP`, **Then** the value is recorded in the test output but not asserted
   (a diatonic re-fit can change intervals).

### User Story 3 - Screen one instrument and one feature (Priority: P1)

A musician screens only the lead guitar against the references and only by contour: `studio screen --tracks "Lead"
--features contour --mode all_voice`. The report states the restriction, and the bundle's `originality_screen.json` can
carry the same restriction.

**Why this priority**: AC-3.

**Independent Test**: a candidate whose bass copies a reference line and whose lead is original: screening all tracks
gives a hit; `--tracks Lead` gives clear; `--tracks Bass --features contour` gives a hit in the contour entry only.

**Acceptance Scenarios**:

1. **Given** `--tracks`, **Then** only those candidate tracks are screened, in every mode, and the report has
   `restricted_to.tracks`.
2. **Given** `--features interval|contour|onset` in `all_voice` mode, **Then** only those representations are
   computed and listed, and `restricted_to.features` names them; in `top` or `combined` mode `--features` is refused
   with `screen.features_mode`.
3. **Given** a track name that is not in the song, **Then** the screen is refused with `screen.unknown_track` naming it.
4. **Given** no restriction, **Then** the report and the bundle file are byte-identical to today's.
5. **Given** a bundle export with a screen restriction set, **Then** `originality_screen.json` carries the same
   `restricted_to` block.

### Edge Cases

- A restriction that leaves no pitched track (only drums named) is refused with `screen.no_pitched_track`.
- References are never restricted; only the candidate side is.
- An empty track list, a duplicate name or a name over 128 bytes is refused with `screen.tracks`; an unknown or duplicate
  feature with `screen.features`.
- `--melody-metrics` on a plan that fails to compile: the existing compile diagnostics, no metric block.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio plan diff` MUST accept `--melody-metrics` and add the block of US1, reading metric values from the
  existing metric engine for the current song and for the previewed compile with the same seed.
- **FR-002**: A test MUST show `melody.motif_recurrence` equal for a motif that follows a progression transposed by a
  fourth with TRANSPOSE (US2); no metric code changes. If the value is not equal, the difference is reported to research
  as a finding and the metric is **not** changed here (changing it **needs a research ruling**).
- **FR-003**: The originality screen MUST accept a candidate track restriction and, in `all_voice` mode, a feature
  restriction, recorded in `restricted_to`; `studio screen` takes `--tracks` (comma-separated names) and `--features`;
  the bundle export takes the same two settings.
- **FR-004**: Without the new options every output, stored score and metric value is unchanged; no registry row is added.
- **FR-005**: Offline, deterministic, Qt-free core; no provider call.

### Key Entities

- **Melody metric row**: metric id, before, after, delta, unknown flags.
- **Screen restriction**: tracks (names), features (interval, contour, onset).

## Success Criteria *(mandatory)*

- **SC-001**: The steps-to-leaps plan edit shows a lower stepwise ratio after the edit with the same seed.
- **SC-002**: The transposed-progression motif keeps its motif recurrence to 6 decimals.
- **SC-003**: The bass-copy candidate is a hit on all tracks and clear on the lead alone.

## Assumptions

- "Audition" means preview the change by measurement; no audio is rendered.
- "Instrument" means a candidate track, named as in the song.
- About 4 h in total: split proposed per story.
