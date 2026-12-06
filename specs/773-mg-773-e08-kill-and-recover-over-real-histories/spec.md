# Feature Specification: E08 kill-and-recover over real histories

**Feature Branch**: `feat/mg-765-781-album-seq-exp`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-773 (R6-026), theme T5; kind experiment; cost offline. Runs the preregistered entry E08
(docs/lab/round6/experiments-r6.md#e08, entry sha256
`814c6f180149bd2c8a03ac08ab9554a6b046739c16edf0fb2b44075173520fa5`) unchanged. Evidence weight contrast, claim family
C09-R1 (Holm), may move C09-R1; informs C09-R2 and C07-R2.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement..converge run with tests on development fixtures only (a simulated studio CLI and a bounded run with
the slot's Release binaries; never of record). E08 is a contrast entry, so the runner refuses it
(`not_run: method_not_validated`) until MG-721 writes scripts/experiments/validated_methods.json with `exact_binomial`,
`wilson_ci` and `rule_of_three` validated. The analysis calls the MG-721 functions `stats.binomial_exact` and
`stats.rule_of_three` (feat/mg-721-741-stats-critique) and the existing `stats.wilson`; the test supplies labelled
stand-ins while MG-721 is not on main. The registered run on the R6-230 evidence build, with result.md, histories.json
and manifest under docs/lab/engineering/rounds/round6/results/E-08/, stays the one open task.

## Why

The paper (C09, C07) says accepted song revisions survive an abrupt stop of the program. E08 measures it: it stops the
program at random moments while it writes, reopens the song and checks that every revision accepted before the stop is
still there and unchanged.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accepted-revision loss count over 1,000 kills (Priority: P1)

The agent runs E08 through the preregistered runner. The analysis runs 1,000 independently scripted histories on fresh
song workspaces, stops the program once per history at a moment drawn uniformly in time during a write operation,
reopens the workspace and checks every revision accepted before the stop. It reports the number of lost or corrupted
accepted revisions, the loss rate per kill with a Wilson 95% interval, the raw one-sided exact binomial p against 0.01
and the rule-of-three upper bound when no loss occurs.

**Why this priority**: this is the entry's primary.

**Independent Test**: `research.r6_e08`.

**Acceptance Scenarios**:

1. **Given** a program that never loses an accepted revision, **When** the analysis runs, **Then** the loss count is 0,
   the raw p is 0.99^n, the rule-of-three bound is 3/n and the outcome is `support`.
2. **Given** a planted loss (an accepted revision missing or with a changed hash after recovery), **When** the analysis
   runs, **Then** the loss is counted and listed with its history and the outcome is `contrary`.
3. **Given** a build whose catalog lacks a needed command, **When** E08 runs, **Then** the outcome is `not_estimable`
   with the reason and a coverage table.

### User Story 2 - Recovery time and partial-write detection (Priority: P2)

The analysis reports the time from the stop to the first successful reopen (median and 95th percentile), and the share
of stops during a write after which the workspace reports a consistent state (the stopped write either fully present or
fully absent) or refuses to open with a located error, written as histories.json.

**Why this priority**: the entry's secondaries.

**Independent Test**: `research.r6_e08`.

**Acceptance Scenarios**:

1. **Given** a stop that leaves the stopped write half present, **When** the analysis runs, **Then** it is counted as an
   undetected partial write and listed.
2. **Given** a reopen refused because of the stop, **When** the analysis runs, **Then** it is a detected partial write,
   and the accepted revisions it hides count as lost (conservative).

### Edge Cases

- The program finishes the operation before the stop moment: the history still counts (its accepted revisions are
  checked) and is listed as a missed kill; the share of missed kills is reported.
- A crash that is not the planned stop, or a timeout of a recovery call, is a pre-declared technical failure: excluded,
  counted and listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E08 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output, plus the catalog's published workspace setup step.
- **FR-002**: n = 1,000 histories, one stop each, seeds 20261203 + h (h = 0..999).
- **FR-003**: Primary: accepted-revision loss count; loss rate per kill with Wilson 95% interval; raw one-sided exact
  binomial p against 0.01 (H1 below); rule of three when no loss. Support predicate `holm_p < 0.05 and loss_count == 0`.
- **FR-004**: Secondaries: recovery time; partial-write detection rate; missed-kill share; histories.json.
- **FR-005**: Outcome order: not_estimable, support (predicate on the raw p), contrary (any loss, the falsifier), null.
- **FR-006**: Only pre-declared technical failures are excluded; each is counted and listed in attempts.jsonl.
- **FR-007**: No provider, no network, 0 USD; no product change.

### Key Entities

- **History**: seed, song, steps (operation, accepted revision and hash), stop step, stop moment, killed or missed.
- **Recovery**: reopen time, head, accepted revisions found and matching, partial-write state.
- **E08 result**: outcome, primary, secondaries, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every history is observed or listed with its exclusion reason.
- **SC-002**: On planted programs the analysis returns the expected outcome in 100% of the planted cases (no loss ->
  support; a planted loss -> contrary; missing command -> not_estimable).
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e08)$"` passes.

## Assumptions

- A persistent song workspace can only be created outside the studio command family (`midigenesis_ws create DIR
  --title T`, the setup step the studio catalog publishes for `{project}`); the runner gains one recorded setup call for
  it.
- The stop is the runner's call timeout, which ends the process abruptly (a process kill, not a power cut).
