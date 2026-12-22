# Feature Specification: MG-2519 Finish the song offline after a budget stop or a stopped run, announced, with a variation comparison

**Feature Branch**: `feat/r7-g008-privacy` (spec directory `2519-mg-2519-extends-mg-462-offline-fallback-choice-privacy-provider-cons`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2519 extends the passed MG-462 offline fallback choice (rule 8). AC-1: finish the song offline
when a budget stop ends the run, recorded at the summary's song source (test backlog.r8_246.ac01). AC-2: finish the song
offline when the run is stopped, recorded at the summary's song source (test backlog.r8_246.ac02). Each fails when the MG-462
behaviour is reverted to its passed state. AC-3: a variation comparison between the remote and the offline result comes
before any equivalence claim, with no-equivalence wording (CX014-0067)."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: When does a plan count as accepted? → A: As today: the plan stage (S1) is decided and its stored plan text is present.
- Q: How does the person give the finish-offline choice, and what do other values do? → A: With the production option
  `--finish-offline yes`; any other value is a usage error (exit 2) and nothing runs.
- Q: Where is the variation comparison shown in this id? → A: As a Qt-free record only; a single production run never holds both
  a remote and an offline song, so writing the comparison into a summary is a later id.
- Q: What exactly does the stopped-run announcement say? → A: "The run was stopped and you chose to finish offline; the song was
  finished offline from the accepted plan (S1, seed 1) without critique, revision or selection."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A budget stop still leaves a song, finished offline and announced (Priority: P1)

A person runs an AI song production. The run stops because the next model request would pass the run's spending stop line.
If a plan was already accepted, the song is finished on this computer from that plan with the offline engine, nothing more
is sent, and the run summary says where the song came from (`offline_finish`) and announces it in plain words.

**Why this priority**: the person paid for the accepted plan; stopping on the budget must not throw it away, and the offline
part must never pass as the model's work.

**Independent Test**: the stop decision for a budget stop with an accepted plan says source `offline_finish`, reason
`budget`, and an announcement naming the budget and the offline finish; with no accepted plan it says source `none` and why.

**Acceptance Scenarios**:

1. **Given** a run stopped on the budget after the plan was accepted, **When** the run ends, **Then** the summary's song source
   is `offline_finish`, the announcement says the run stopped on the budget and the song was finished offline from the
   accepted plan without critique, revision or selection, and no further request is sent.
2. **Given** a run stopped on the budget before any plan was accepted, **When** the run ends, **Then** the song source is `none`
   and the announcement says no plan was accepted, so no song was made.

### User Story 2 - A stopped run can be finished offline, by the person's explicit choice (Priority: P1)

A run stopped part-way (it was interrupted or the person stopped it) after the plan was accepted. The summary offers to finish
the song offline instead of resuming. Only when the person chooses it does the run finish the song offline: no request is sent
or resent, and the summary's song source is `offline_finish` with an announcement naming the person's choice. Without the
choice, the run is left to resume as before.

**Why this priority**: the MG-462 rule is that offline continuation is offered with an explicit label and happens only by the
person's decision; this extends it to a stopped run.

**Independent Test**: the stop decision for an interrupted run with an accepted plan and no choice gives source `none`, the
resume announcement and the offer; with the choice it gives `offline_finish`, reason `run_stopped`, and an announcement that
names the choice. A production run with mocks, stopped after the plan, then run again with the choice, ends with
`offline_finish`, a song file, and zero mock provider calls in the second run.

**Acceptance Scenarios**:

1. **Given** an interrupted run with an accepted plan, **When** the run ends without the choice, **Then** the song source is
   `none`, the announcement says to run the same command again to resume, and the summary carries the offer to finish offline.
2. **Given** the same run, **When** the person runs it again with the finish-offline choice, **Then** the run stops before any
   request is sent, the song source is `offline_finish`, the announcement says the person chose to finish offline, and the
   provider is called zero times in that run.
3. **Given** a stopped run with no accepted plan, **When** the person chooses to finish offline, **Then** the song source is
   `none` and the announcement says no plan was accepted.

### User Story 3 - The offline result is compared with the remote one before anything calls them equal (Priority: P2)

When a song has both a remote (model-made) result and an offline-finished one, a comparison lists how they differ: per track,
the note counts of each, the notes they share and the notes only one of them has. The wording states that the offline result
is a different, offline-made variation and never that it is equivalent to the remote result, even when the notes match.

**Why this priority**: an offline finish must not be described as "the same song" without evidence.

**Independent Test**: two synthetic songs that differ in one track: the comparison lists the per-track counts, shared and
differing notes, and the fixed no-equivalence wording; identical songs report zero differing notes and still no equivalence
claim.

**Acceptance Scenarios**:

1. **Given** a remote and an offline song that differ, **When** they are compared, **Then** each track has its note counts,
   shared notes and notes only in one of them, and the wording names the offline result as a different variation.
2. **Given** two songs with the same notes, **When** they are compared, **Then** the differing counts are 0 and the wording says
   the notes match but makes no claim of musical equivalence.

### Edge Cases

- A run that completed and exported its song keeps source `campaign`; neither offer nor offline finish applies.
- A held, failed or abandoned brief keeps today's announced offline finish (reason `brief_<state>`).
- A save failure stop (`persistence`) keeps source `none`; no offline finish is offered while saving fails.
- The finish-offline choice on a run that already completed changes nothing.
- An accepted plan that does not compile gives source `none` with the compile reason (today's wording).
- A track present in only one song counts all its notes as differing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The stop decision MUST give, from the run's stop, the brief state, whether the plan was accepted, whether the
  campaign exported the song and whether the person chose to finish offline: the song source (`campaign`, `offline_finish`,
  `none`), the reason (`budget`, `run_stopped`, `brief_held`, `brief_failed`, `brief_abandoned`, `interrupted`, `persistence`,
  or empty), the announcement text and whether the finish-offline offer applies.
- **FR-002**: A budget stop with an accepted plan MUST finish offline (source `offline_finish`, reason `budget`) with the
  existing announcement wording, unchanged: "The campaign stopped because the next Claude request would pass the stop line
  (80% of the run allowance); the song was finished offline from the accepted plan (S1, seed 1) without critique, revision or
  selection." A held, failed or abandoned brief keeps its existing wording with "the brief is <state> (see held)".
- **FR-003**: An interrupted run with an accepted plan MUST offer to finish offline; only the person's explicit choice MUST make
  it `offline_finish` with reason `run_stopped` and an announcement naming the choice. With the choice, the run MUST stop before
  any request is sent (zero sends, nothing resent).
- **FR-004**: The summary MUST record the decision at the song's `source` and `announcement`, and the offer (when it applies)
  at the song's `offer`; every other summary field is unchanged.
- **FR-005**: The comparison MUST list per track (by track name) the remote and offline note counts, the shared notes and the
  notes only in each, the totals, and fixed wording that never claims equivalence.
- **FR-006**: CTests `backlog.r8_246.ac01` (budget), `backlog.r8_246.ac02` (stopped run) and `backlog.r8_246.ac03` (comparison)
  MUST each reject a planted decision: ac01 and ac02 a decision reverted to the passed MG-462 behaviour (no offline finish of a
  song on a budget stop, no offer or choice for a stopped run); ac03 a comparison wording that claims equivalence.
- **FR-007**: A production run with mock providers only (keys planted at run time) MUST show the stopped-run choice end to end:
  song source `offline_finish`, a song file, and zero provider calls in the choice run.

### Key Entities

- **Stop decision**: source, reason, announcement, offer applies (yes/no).
- **Variation comparison**: per track: name, remote notes, offline notes, shared, only remote, only offline; totals; wording.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every stop kind (completed, budget, interrupted with and without the choice, persistence, held, failed,
  abandoned) with and without an accepted plan, 100% of decisions match the rules.
- **SC-002**: The planted reverted decisions and the planted equivalence wording are rejected (3 of 3).
- **SC-003**: The end-to-end mock run finishes the song offline with 0 provider calls in the choice run.

## Assumptions

- The production command of the real_validation developer tool is the run that writes the summary (MG-642); it is driven
  with mocks only in tests.
- Notes are compared by track name, start, duration, pitch and velocity; a note is shared when all five match.
- Synthetic fixtures and mock runs are not evidence of any real run.
