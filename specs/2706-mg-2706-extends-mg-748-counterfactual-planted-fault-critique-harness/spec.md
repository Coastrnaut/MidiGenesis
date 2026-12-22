# Feature Specification: MG-2706 counterfactual checks report (magnitude, overlap, control, checker mutations, metric validation, melody audibility)

**Feature**: `2706-mg-2706-extends-mg-748-counterfactual-planted-fault-critique-harness` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2706 (rule-8 addition to the passed MG-748, source R8-433), acceptance narrowed to the residual:
AC1 expected magnitude and overlapping fault families (with the drafted planted unchanged control); AC2 single-property
checker mutations; AC3 per-metric planted-edit validation and per-facet preservation; AC4 melody outer voice or registral
gap. Tests backlog.r8_433.ac01..ac04.

## Clarifications

### Session 2026-12-22

- Q: Where can a person reach the checks report? → A: As a Qt-free core document (`mg.critique.counterfactual_checks/1`)
  built by one library call and exercised by the backlog tests; the MG-748 `studio critique counterfactual` command is
  left byte-identical, and a CLI or MCP surface for the new report is a proposed split, not part of this id.
- Q: Which fault sizes does each part use? → A: Magnitude, ambiguity and control rows use both sizes (2 and 8 bars); the
  metric validation matrix and the preservation rows use size 8 only.
- Q: What value of a metric is compared before and after a planting? → A: The whole-song value the metric registry
  computes for the song (faulted minus original); no metric code changes.
- Q: When does a same-timbre part mask the melody? → A: In a bar, when the pitch ranges sounding in that bar of the
  melody and of the same-program part are less than 3 semitones apart (they overlap or nearly touch), in either
  direction; a melody at least 3 semitones above (outer top voice) or below (outer bottom voice) is not masked.
- Q: Which checker does the mutation report validate? → A: The MG-084 prompt adherence items reached by the brief route
  (tempo, key, metre); each mutation is applied to a copy of the song, never to stored songs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Planted faults have an expected size, and shared metrics are flagged (Priority: P1)

As a researcher reading the counterfactual critique results, I want each planted fault to state how much each mapped
metric is expected to move and whether it did, which fault classes share a metric, and what the critics say about an
unchanged control, so a "mention" is not credited when the fault was too small to measure, when another class could
explain it, or when the critic says the same about the untouched song (backlog.r8_433.ac01).

**Independent Test**: run the checks report on one repo MGL fixture song; every scored class and size lists each mapped
metric with the expected direction, minimum change, observed change and met yes/no; the overlap list names the class
pairs that share a metric; the control rows list each arm's mentions at the would-be fault place on the unchanged song.

**Acceptance Scenarios**:

1. **Given** a fixture song and the frozen expectation table, **When** the report runs, **Then** each scored pair holds
   one magnitude row per mapped metric with `expected_direction` (+1, -1, or 0 for either direction), `min_change`, `observed_change` and `met`.
2. **Given** the frozen MG-748 mapping table, **When** the report runs, **Then** `overlaps` lists every pair of classes
   whose metric families share a metric (for example off_key_notes and bass_non_chord_tones share
   harmony.chord_tone_ratio), and a mention counted through a shared metric is marked `ambiguous` with the other classes.
3. **Given** the unchanged song paired with itself, **When** the report runs, **Then** each class and size has a control
   row with each arm's mention at the would-be place; a pair whose arm also mentions the control is marked
   `control_mentioned`.

### User Story 2 - Each brief checker reacts only to its own property (Priority: P1)

As a maintainer of the deterministic brief checkers, I want each checker validated by single-property mutations, so a
change to the tempo flips only the tempo check, a transposition only the key check, and a metre change only the metre
check (backlog.r8_433.ac02).

**Independent Test**: take a fixture song and a brief that it meets on tempo, key and metre; apply each single-property
mutation; exactly the matching check flips from met to not met and every other check keeps its verdict.

**Acceptance Scenarios**:

1. **Given** a song meeting a brief with tempo, key and metre, **When** only the tempo is moved outside its tolerance,
   **Then** only the tempo item flips and the report row for that mutation lists no other flipped item.
2. **Given** the same song, **When** only the notes are transposed by a tritone, **Then** only the key item flips.
3. **Given** the same song, **When** only the metre is changed, **Then** only the metre item flips.
4. **Given** a checker that reacts to a property other than its own (planted), **When** the mutations run, **Then** the
   row lists the extra flipped item and the row is `single_property: false`.

### User Story 3 - Each mapped metric moves under its own fault and the other facets are preserved (Priority: P2)

As a researcher, I want each metric of the mapping table validated with planted edits: it must move under the class it
measures, the report must list the other classes under which it also moves, and metrics of facets unrelated to the
planted class must stay within a stated tolerance (backlog.r8_433.ac03).

**Independent Test**: on a fixture song, plant every class at size 8; for each mapped metric the report states
`moves_under_own` and `also_moves_under`; for each planted class the preservation rows list the unrelated-facet metrics
and their change against the tolerance.

**Acceptance Scenarios**:

1. **Given** a fixture song, **When** each class is planted, **Then** each metric of that class's family has
   `moves_under_own` true when its absolute change is at least the expectation table's minimum.
2. **Given** the same plantings, **When** a metric also moves under another class, **Then** that class is listed in
   `also_moves_under`.
3. **Given** a planted class, **When** the preservation rows are built, **Then** every metric of the families of classes
   that share no metric with it is listed with its change and `preserved` (absolute change at most the tolerance 0.05).

### User Story 4 - The melody can be heard out (Priority: P2)

As a composer, I want a located check that the melody is the outer (top) voice, or is separated by a registral gap from
parts with the same timbre, so it can be heard out; the check names the bars and the masking track (backlog.r8_433.ac04).

**Independent Test**: a synthetic song where a pad with the same program as the lead plays above it in bars 3-4 gives
findings for bars 3-4 naming the pad; the same song with the pad moved an octave below the lead gives none; a pad above
the lead but with a different program gives none.

**Acceptance Scenarios**:

1. **Given** a lead and a same-program pad whose pitch range in some bars overlaps the lead's or lies less than 3
   semitones from it, **When** the check runs, **Then** a finding per such bar names the bar, the melody track and the
   masking track.
2. **Given** the lead at least 3 semitones above (or below) every same-program part in every bar, **When** the check
   runs, **Then** no finding is given.
3. **Given** a song with no melody track (no track with role Lead or Melody), **When** the check runs, **Then** the
   check reports `not_applicable` with reason `no_melody`.

### Edge Cases

- A class whose planting is skipped (too_short, no_bass, ...) has no magnitude, preservation or control rows; it is listed
  as skipped with the MG-748 reason.
- A metric that cannot be computed on a song (returns no value) gives `observed_change: null` and `met: false`.
- A song that does not meet its own brief (tempo, key, metre) before mutation gives mutation status `baseline_not_met`
  and no rows, since a flip could not be read.
- Drum and percussion tracks never count as same-timbre parts for the melody check.
- A song with several melody tracks: each is checked against the same-program non-melody tracks.
- The MG-748 harness output (`studio critique counterfactual`) and its frozen mapping table stay byte-identical; the new
  report is a separate document.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A counterfactual checks report (schema `mg.critique.counterfactual_checks/1`) is built from one song, a seed
  and the frozen MG-748 mapping table, beside the MG-748 report, which is unchanged.
- **FR-002**: A new frozen expectation table (version 1) gives, for each class and each of its mapped metrics, the expected
  direction (+1 or -1) and the minimum absolute change; it is embedded with its sha256 and a changed table is refused
  (`counterfactual_checks.expectation_changed`) before anything is scored; a row for an unmapped metric or a mapped
  metric without a row is refused (`counterfactual_checks.expectation_invalid`).
- **FR-003**: For each scored class and size, one magnitude row per mapped metric: expected direction, minimum change,
  observed change (faulted minus original, rounded to 6 decimals) and met (sign matches and size reached).
- **FR-004**: `overlaps` lists each pair of classes whose families share metrics, with the shared metric ids; a mention
  counted for a class through a shared metric is marked ambiguous with the other classes.
- **FR-005**: For each class and size, a control row holds each arm's mention at the would-be place on the unchanged
  song (original paired with itself); a pair whose arm mentions both the fault and the control is marked
  `control_mentioned`.
- **FR-006**: A brief checker mutation report: for a song and a brief (tempo, key, metre), each single-property mutation
  (tempo moved by 20 BPM, notes transposed by 6 semitones, metre changed between 4/4 and 3/4) lists the flipped items,
  and `single_property` is true only when exactly the mutated property's item flips.
- **FR-007**: A metric validation matrix: for each mapped metric, `moves_under_own` (absolute change under its own class
  at size 8 at least its minimum) and `also_moves_under` (other classes under which its absolute change reaches the same
  minimum).
- **FR-008**: Per-facet preservation: for each planted class, every metric of the families of classes that share no
  metric with it is listed with its change and `preserved` (absolute change at most 0.05).
- **FR-009**: A melody audibility check: for each bar and each melody track (role Lead or Melody), each non-drum,
  non-melody track with the same program whose pitch range sounding in that bar overlaps the melody's range or lies less
  than 3 semitones from it (either direction) gives a finding (bar, melody track, masking track, the melody's lowest and
  highest pitch, the part's lowest and highest pitch); no melody track gives `not_applicable` with reason `no_melody`.
- **FR-011**: The report is a Qt-free core document built by one call; no CLI or MCP surface is added and the MG-748
  command output is unchanged.
- **FR-010**: Offline and deterministic: no provider call, 0 USD, the same input gives byte-identical output; no metric
  registry row, no metric the CHART reads, no generated note, no stored request changes.

### Key Entities

- **Expectation row**: class, metric, expected direction, minimum change (frozen table, version 1).
- **Magnitude row**: class, size, metric, expected direction, minimum, observed change, met.
- **Overlap**: two classes and the metrics they share.
- **Control row**: class, size, arm, mention on the unchanged song.
- **Mutation row**: mutated property, flipped items, single_property.
- **Audibility finding**: bar, melody track, masking track, melody low pitch, masking high pitch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_433.ac01..ac04 pass in the targeted run and the batch gate; core.r6_critique_counterfactual and
  cli.r6_critique_counterfactual still pass unchanged.
- **SC-002**: The MG-748 mapping table, its sha256, fault list version 1 and the MG-748 report bytes do not change; no
  metric registry row is added.
- **SC-003**: Planted faults are caught: reverting to MG-748 behaviour (no checks report) fails each ac test; a checker
  planted to react to a second property fails ac02; a pad masking the melody is caught by ac04.
- **SC-004**: The report runs at 0 USD with no network access.

## Assumptions

- "Brief checker" means the deterministic MG-084 prompt adherence items reached through the brief adherence route
  (tempo, key, metre); duration, genre and instruments are outside the mutation set of this version.
- The metric values come from the existing metric registry computation; no metric is changed.
- The melody gap of 3 semitones and the preservation tolerance of 0.05 are this version's frozen values.
