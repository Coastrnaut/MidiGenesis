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

## Clarifications

### Session 2026-12-06

- Q: What does one scripted history do, and which operations can be stopped? → A: (lead decision, reversible) history h
  (seed 20261203 + h) imports song main-NN (NN = (h mod 24) + 1) into a fresh workspace (its first accepted
  revision), then runs 4 further steps drawn from the seeded generator: commit another frozen song on main, create a draft branch
  and commit a song on it, or merge that draft branch into main (merge only once a draft branch has a commit). One of
  the 4 steps, drawn uniformly, is stopped. The entry names commit, autosave, promote and merge; the studio command
  family reaches commit and merge (and branch creation), but autosave (a GUI timer) and promote (needs an assistant
  candidate) are not reachable from the command line: they are a logged deviation, reported to the lead, never invented.
- Q: How is the stop moment drawn "uniformly in time"? → A: before the 1,000 histories, 20 calibration histories (seeds
  20262203 + k, not counted) run every operation type to completion and record its duration; the stop moment of a
  history is uniform in [0, d] where d is the median duration of the stopped operation's type. When the operation ends
  before its stop moment, the history is a missed kill: still checked, listed, and its share reported.
- Q: When is an accepted revision lost? → A: an accepted revision is one whose call ended with exit 0 and returned a
  revision id and content hash. After the stop, the workspace is reopened (`studio info`, up to 3 tries 1 s apart) and
  every accepted revision is read with `studio revision show`; it is lost when it cannot be read or its content hash or
  score hash differs from the recorded one. When the workspace never reopens, every accepted revision of that history
  counts as lost (conservative) and the refusal is listed.
- Q: What is partial-write detection? → A: after a real stop, the state is consistent when the head is the pre-stop
  head (the stopped write is absent) or a new revision whose parent is the pre-stop head and reads correctly (fully
  present); a reopen refused with a located error code is a detected partial write; any other state is an undetected
  partial write, listed. The rate is (consistent + detected) / real stops.
- Q: In which order are the outcome rules applied? → A: not_estimable (a command missing or no history observed);
  support when the raw p of the exact binomial test against 0.01 is below 0.05 and no loss occurred (R6-090 re-evaluates
  on the Holm-adjusted p); contrary when any accepted revision is lost (the falsifier); null otherwise (possible only
  for a bounded run with too few histories).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD, no product change; workspaces are created with the runner's recorded `workspace_import`
  (`midigenesis_ws import SONG --into DIR --format mgl --seed S`, the catalog's documented `{project}` setup, added on
  main for E60) because no studio command creates a workspace.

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
- **FR-003**: Primary: accepted-revision loss count; loss rate per history (n = observed histories, missed kills
  included as the entry samples kill points; the share of real stops is reported beside it) with Wilson 95% interval; raw one-sided exact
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

- A persistent song workspace can only be created outside the studio command family; the runner's recorded
  `workspace_import` (the catalog's documented `{project}` setup) creates it from the history's song.
- The stop is the runner's call timeout, which ends the process abruptly (a process kill, not a power cut).
