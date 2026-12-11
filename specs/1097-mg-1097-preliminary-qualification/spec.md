# Feature Specification: Preliminary qualification (phase 6A)

**Feature Branch**: `specs/r8-next2` (doc-only Spec Kit branch; spec folder `specs/1097-mg-1097-preliminary-qualification`,
the ledger `spec_path`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1097 (Round 8, handle F41-C, group G22, wave 5, start WIN). Plan entry "MG-1097 — F41-C" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; planning note
`docs/lab/engineering/rounds/round8/planning/F41-qualification-integration-readiness.md` §1, §3 item 4, §9 (F41-C).
Scope: "preliminary qualification (6A): pop tasks, REAPER v3/Ableton records, starter MIDI rights review".
Acceptance: R8F41-AC01..AC06, R8F42-AC05 (product MIDI/lock/host, shared R8F22-AC06), R8F45-AC04 (honest release
scope, shared R8F22-AC06). Predecessors: MG-1051 (typed release checklist `tools/release/checklist.json`, its
`release-checklist evaluate` command and the evidence-record binder), MG-1091 (DAW qualification evidence and support
claims), MG-1096 (first offline song and latency record). Files: checklist data and release records; shared S1
(`tests/governance/r8/`, appended in merge order).

## Clarifications

### Session 2026-12-11

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Where do the qualification records live, given that committing them would change the candidate? → A: Outside
  the candidate tree, in the gitignored evidence folder `.autonomy/evidence/MG-1097/<candidate-sha>/` (never deleted;
  backed up with the evidence folder); only the template, the planted sets and the starter review list format are
  committed.
- Q: How do the five owner pop tasks map onto checklist areas whose required kinds are fixed by MG-1051? → A: All
  five bind as `human_task` under musician_tasks (with task ids AC01..AC05); AC01 also binds under
  offline_first_song and AC04/AC05 also under inspector_presets, the two areas that require `human_task`. Scoped work
  and arrangement human results are kept under musician_tasks only; no new kind is added.
- Q: How is the qualification summary produced without a second verdict? → A: A script reads the MG-1051 evaluation
  output for the candidate and sorts its lines into the summary sections; it computes no status of its own, and a
  mismatch with the evaluation fails the summary.
- Q: Which files are "starter MIDI"? → A: The MIDI files the package installs as samples (listed in
  `docs/samples/samples.json` today, or its resources successor after F07), each with one review entry; nothing
  outside that list ships as starter MIDI.
- Q: Which recorder binds the REAPER host report when REAPER runs by automation? → A: The automated REAPER v3 run is
  bound by engineering as `product_run` under midi_daw; the `host_report` kind stays owner-only and needs the owner's
  observation of the import on the candidate, otherwise `unavailable`.

## User Scenarios & Testing *(mandatory)*

The users are: QA and the PM, who need to know, for one exact candidate, which product areas are technically proven,
which were observed by a person, and which are missing; the owner, who runs the pop tasks and the DAW host checks by
hand and records them; and the person reading the release scope, who must not be promised anything that was not
qualified.

### User Story 1 - Technical qualification rows bound to one candidate (Priority: P1)

For one candidate SHA, engineering binds an evidence record for each product area of the checklist that has a
technical part (offline first song, scoped safety, arrangement, inspector and presets, MIDI and DAW, starter MIDI),
each pointing to the run that proves it on that SHA. The checklist evaluation then shows every area's status, and
nothing from another SHA or a dirty tree counts.

**Why this priority**: preliminary qualification is meaningless unless every row is tied to the exact candidate
(R8F41-AC06, R8F42-AC05); the human rows are added on top.

**Independent Test**: bind the technical records from a candidate's targeted runs into an evidence folder and run the
checklist evaluation; read the per-area status lines.

**Acceptance Scenarios**:

1. **Given** the MG-1096 record for the candidate with journey `passed`, **When** the offline-first-song technical
   record is bound, **Then** that area's technical kind is `technical_pass` and the record names the MG-1096 record
   file with its digest.
2. **Given** a technical run from an earlier SHA, **When** it is bound or evaluated, **Then** it is `stale` and does
   not count.
3. **Given** a product MIDI, lock or host check that failed, **When** it is bound, **Then** the area is `blocker`, not
   omitted.
4. **Given** a technical pass that only passed on a rerun, **When** evaluated, **Then** it is `passed_on_rerun` and
   the area is not complete.

---

### User Story 2 - Owner pop tasks and DAW host records, or "unavailable" (Priority: P2)

The owner runs the pop-slice tasks (quick inspiration, scoped work, arrangement, inspector, preset; R8F41-AC01..AC05)
on the candidate and records each in the task record template (time, help, kept material, frustration, next change).
REAPER automation on SMF export version 3 is recorded as a host report; an Ableton import/edit/export/reimport is
recorded only if the owner runs it on Windows. Missing records are `unavailable` or `not_run`, never pass.

**Why this priority**: human and host evidence is what separates "builds and tests" from "a musician can use it";
it is also the scarcest evidence, so its absence must be explicit.

**Independent Test**: with an evidence folder holding one owner task record, one REAPER host report and no Ableton
record, the evaluation shows `human_observed` for the first two and `unavailable` for Ableton.

**Acceptance Scenarios**:

1. **Given** an owner task record for the candidate, **When** evaluated, **Then** the matching area's human kind is
   `human_observed`.
2. **Given** a task record whose recorder is not the owner, **When** evaluated, **Then** it is rejected (wrong
   recorder) and the kind stays `not_run`.
3. **Given** no Ableton run, **When** the release scope is generated, **Then** Ableton is listed as "not qualified on
   this candidate" with the reason.
4. **Given** a REAPER host report for SMF export version 2 only, **When** evaluated against the version 3 row,
   **Then** the row is not `human_observed`.

---

### User Story 3 - Starter MIDI rights review (Priority: P2)

Each starter MIDI file proposed to ship has a rights and provenance review by the owner (source: generated by
MidiGenesis with version, seed and import steps; no copied songs, no artist imitation). Starter files are kept apart
from the all-attempt experiment evidence.

**Why this priority**: shipping MIDI without a rights review breaks the license and no-copied-songs rules.

**Independent Test**: a review list naming each starter file with its digest, version, seed and the owner's verdict;
a file in the shipped set with no review entry fails.

**Acceptance Scenarios**:

1. **Given** a starter set of N files and N review entries for the candidate, **When** evaluated, **Then**
   `starter_midi` rights kind is `human_observed`.
2. **Given** one shipped starter file missing from the review, **When** evaluated, **Then** the area is `blocker`
   naming the file.
3. **Given** a starter file whose digest differs from the reviewed one, **When** evaluated, **Then** the entry is
   stale.

---

### User Story 4 - Honest scope, blockers and limits report (Priority: P3)

From the evaluation, a qualification summary is produced for the candidate listing: qualified areas, areas with only
technical evidence, missing human or host results, unsupported scopes (for example Ableton not qualified, macOS/Linux
as development platforms), and every blocker. Its scope wording is the only source for release claims (R8F45-AC04).

**Why this priority**: the summary is what MG-1098 and the release notes read; it must never overstate.

**Independent Test**: a planted evidence set with one blocker, one `unavailable` host and one stale record gives a
summary listing each in the right section and no "qualified" claim for them.

**Acceptance Scenarios**:

1. **Given** any area not `technical_pass` or `human_observed` for all required kinds, **When** the summary is
   written, **Then** that area is not listed as qualified.
2. **Given** the summary, **When** compared with the evaluation output, **Then** every area and status match.

### Edge Cases

- A predecessor record (MG-1096, MG-1091) is absent on the candidate: the dependent rows are `not_run` with the
  missing predecessor named.
- The owner records a task on a different candidate: the record is stale; re-running on the new candidate is the
  only way to count it.
- A source change lands after qualification: every record for the old SHA becomes stale; affected rows reopen.
- The REAPER or Ableton host is not installed: the host row is `unavailable` with the reason; no automated substitute
  is accepted as host evidence.
- The owner declines a task: `not_run` with "owner declined"; no inference from other tasks.
- A record lists an evidence file that was later edited: digest mismatch makes it stale.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Preliminary qualification MUST use the MG-1051 checklist, its evidence-record format and its evaluation
  unchanged; it adds records and data, not a second checklist or verdict.
- **FR-002**: For each of the areas offline_first_song, scoped_safety, arrangement, inspector_presets, midi_daw and
  starter_midi, a technical (`product_run`) record MUST be bound for the candidate from that area's targeted run, with
  the run's evidence files and digests.
- **FR-003**: The offline_first_song technical record MUST point to the MG-1096 record for the same SHA; its status
  MUST follow the MG-1096 journey status (`passed` gives `technical_pass`, anything else does not).
- **FR-004**: Product MIDI, lock and host checks (R8F42-AC05) MUST be bound under midi_daw and scoped_safety; any
  failure MUST make the area `blocker`.
- **FR-005a**: Records MUST be kept in `.autonomy/evidence/MG-1097/<candidate-sha>/`, outside the candidate tree;
  only the template, the planted sets and the review-list format are committed.
- **FR-005**: A task record template MUST exist with the fields time, help needed, kept material, frustration, next
  change, candidate SHA and task id (one per R8F41-AC01..AC05 task); only the owner MAY record it.
- **FR-006**: Owner task records MUST be bound as `human_task` with recorder `owner` under musician_tasks (task ids
  AC01..AC05), and additionally AC01 under offline_first_song and AC04/AC05 under inspector_presets; a missing task MUST evaluate as
  `not_run` (or `unavailable` with reason), never as a pass.
- **FR-007**: The automated REAPER SMF export version 3 run MUST be bound by engineering as `product_run` under
  midi_daw; the owner-only `host_report` MUST be the owner's observed import for SMF export version 3 on the candidate; Ableton evidence MUST be bound
  only from an owner run on Windows; otherwise the host kind is `unavailable` with a reason.
- **FR-008**: A starter MIDI review list MUST name every file the package installs as samples (`docs/samples/samples.json`
  or its F07 resources successor) with its digest, MidiGenesis version,
  seed, import steps and the owner's verdict; any shipped file absent from the list or with a different digest MUST
  make starter_midi `blocker` or stale.
- **FR-008a**: The installed sample list MUST reach the review check as an explicit input given by the operator (or
  a planted list in tests); no test or check reads under docs/ by itself.
- **FR-009**: Starter MIDI files MUST be kept apart from experiment evidence and MUST NOT be chosen from experiment
  output by score.
- **FR-010**: A qualification summary MUST be generated by sorting the MG-1051 evaluation output for the candidate
  (computing no status of its own; a mismatch fails it), listing qualified
  areas, technical-only areas, missing human or host results, unsupported scopes and blockers; it MUST state the
  candidate SHA and MUST NOT call any area qualified unless all its required kinds are `technical_pass` or
  `human_observed`.
- **FR-011**: Any source change after qualification MUST leave old records stale; the summary MUST say which rows
  need re-running.
- **FR-012**: Planted evidence sets in the shared governance tests (S1) MUST cover: stale SHA, dirty tree, rerun-only
  pass, wrong recorder, missing human task, unavailable host, REAPER version 2 only, starter file without review,
  starter digest mismatch; each with a hand-written expected status.
- **FR-013**: No tag, merge or release decision is made here; the decision stays HOLD (MG-1051 rule), and MG-1098
  owns final readiness.

### Key Entities

- **Technical record**: an MG-1051 evidence record of kind `product_run` per area, bound to the candidate.
- **Owner task record**: task id, candidate SHA, time, help, kept material, frustration, next change; recorder owner.
- **Host report**: host name and version, SMF export version, steps (import, edit, export, reimport), result,
  candidate SHA; recorder owner.
- **Starter MIDI review entry**: file path, digest, version, seed, import steps, verdict, candidate SHA.
- **Qualification summary**: candidate SHA, per-area section (qualified, technical only, missing, unsupported,
  blocker) with reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the six product areas have a technical record bound to the candidate or an explicit
  `not_run` reason.
- **SC-002**: 0 rows from another SHA, a dirty tree or a rerun-only pass count as passed.
- **SC-003**: 100% of the planted evidence sets give their hand-written expected status.
- **SC-004**: Every shipped starter MIDI file has exactly one matching review entry.
- **SC-005**: The qualification summary lists 0 areas as qualified that lack any required kind.

## Assumptions

- MG-1051's checklist, binder and evaluation are on the candidate before implement; this feature appends to S1 in
  merge order.
- The pop slice is the first qualification slice (OD-R8-11); other genres are out of scope.
- Owner sessions are scarce: one session per candidate; anything not run is reported honestly.
- Open in REAPER (6B) is a separate later item and out of scope.
- Start WIN: owner tasks and host runs only after Sat Dec 12 23:59 EST.
