# Feature Specification: Compare a motif under the baseline and the project Markov model (MG-2288)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2288-mg-2288-extends-mg-037-markov-melody`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2288 (R8-015), a rule-8 extension of the passed MG-037 Markov melody, started under owner decisions 311
and 323 (group R7-G062, evaluation). AC-1: compare a motif under the baseline model and the project model @ the evaluate
(analyze) output.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How is the motif's first interval scored, given order 1 needs a previous interval? → A: By the model's unigram
  interval distribution (the same fallback `sampleMarkov` uses when a context is unknown), with the same add-one
  smoothing; it counts as "seen" when the unigram has the interval.
- Q: Which notes form "the song's melody line"? → A: The MG-617 melody source analyze already reports (`melodySource`),
  or the `--melody-track` track when given; notes in time order, the highest pitch when notes start together.
- Q: Which notes are "the motif's own notes" left out of the project model? → A: Every note carrying that motif id, in
  every occurrence; the remaining notes are split into runs at each left-out note, so no interval spans a gap.
- Q: Can `--markov-compare` be combined with `--all`? → A: Yes; the block is added in both cases and nothing else
  changes.
- Q: Where is the test? → A: `backlog.r8_015.ac01`, a core test tests/core_standalone/mg2288_markov_compare_check.cpp
  for the comparison function (planted motifs), plus a CLI run of `analyze --markov-compare` on a planted MGL fixture
  checked by PASS_REGULAR_EXPRESSION on `closer_to` in the same id's second command is not possible, so the CLI run is
  `cli.analyze_markov_compare` and is a targeted test, not the AC id.

## Background

MG-037 trains interval-transition tables of order 1..4 from approved sequences and samples from them; the two catalogue
strategies `markov_order1` and `markov_order2` train on a small built-in set of original exercises (the baseline). A
musician cannot see how typical one of their motifs is for that baseline, or for the rest of their own song. The analyze
command is the evaluate output of the command line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - How typical is this motif? (Priority: P1)

A musician runs `midigenesis analyze --markov-compare song.mgl` and reads, for each motif of the song, how likely its
interval steps are under the baseline model and under a model trained on the song's own melody without that motif, and
which of the two it is closer to.

**Why this priority**: AC-1, the only acceptance item.

**Independent Test**: a planted song whose melody repeats leaps of a fourth and a fifth, with one motif of stepwise
seconds: the stepwise motif scores higher under the baseline (which is mostly steps) than under the project model, so
`closer_to` is `baseline`; a motif of fourths and fifths gives `project`.

**Acceptance Scenarios**:

1. **Given** `--markov-compare`, **Then** the output has `markovMotifComparison` with the order used (1), the baseline
   size (sequences, intervals), and one row per motif in plan order: motif id, intervals, the mean log2 probability per
   interval under each model, the share of the motif's contexts each model has seen, and `closer_to`
   (`baseline`, `project` or `tie`).
2. **Given** a song without motifs, **Then** one row for the melody line (id `melody`), compared with the baseline only,
   and the project fields null with reason `no_motif`.
3. **Given** a song whose melody outside the motif has fewer than 2 intervals, **Then** the project fields are null with
   reason `project_too_short`.
4. **Given** no `--markov-compare`, **Then** the output is byte-identical to today's.

### Edge Cases

- A motif with one note has no interval: its row says `no_intervals` and has no scores.
- An interval never seen by a model gets add-one smoothing over the union of intervals both models know plus the
  motif's own, so no score is minus infinity.
- `tie` when the two means differ by less than 0.05 bits.
- The song is not changed and nothing is generated; no file is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `analyze --markov-compare` MUST add `markovMotifComparison` as in US1; the default analyze output and every
  metric value are unchanged.
- **FR-002**: The baseline model MUST be the order-1 model trained on exactly the sequences the `markov_order1` strategy
  uses; the project model MUST be trained (order 1, provenance original) on the song's melody line with the compared
  motif's own notes left out.
- **FR-003**: A motif's pitches MUST come from its notes in the song (notes carrying its motif id, in time order, first
  occurrence); when no note carries the id, from its scale degrees realised in the song's key from the key's tonic.
- **FR-004**: Scores: mean over the motif's intervals of log2 P(next | previous interval) with add-one smoothing as in
  Edge Cases; seen share = intervals whose context the model has counted / all intervals; 6 decimals.
- **FR-005**: No registry row, no metric value or CHART input change; no provider call; deterministic output.

### Key Entities

- **Motif comparison row**: id, source (`notes` or `degrees`), intervals, baseline {mean_log2, seen_share}, project
  {mean_log2, seen_share} or null with reason, closer_to.

## Success Criteria *(mandatory)*

- **SC-001**: The two planted motifs give `baseline` and `project` as stated in US1.
- **SC-002**: Every existing analyze test and golden is unchanged.

## Assumptions

- Order 1 only; higher orders need more data than one song has. Reversible.
- "Evaluate output" is the analyze command (the command line has no separate evaluate command).
- About 2 h; no split.
