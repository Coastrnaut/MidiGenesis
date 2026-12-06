# Feature Specification: Decision log and promotion guard

**Feature Branch**: `feat/mg-758-764-auto-loop`

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-762 (R6-093). Every autonomous decision is inspectable and replayable (C20-R4), and promotion stays a person's act (C09-R3, C07-R3). Basis: Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failures of multi-agent LLM systems are diagnosed from execution traces, which requires complete step records).

## Clarifications

### Session 2026-12-06

- Q: Storage? → A: Workspace event records (MG-340 journal style) in the project directory, excluded from nothing; raw transcripts stay opt-in and outside the log (FR-001, FR-004, Assumptions).
- Q: Size limit? → A: Per record at most 64 KiB; large candidate data referenced by revision hash, not copied. Applied as the workspace event payload limit of 16 KiB, which is inside the 64 KiB ceiling (FR-004).
- Q: Promotion by the CLI? → A: Only `promote` with explicit session and rationale (R6-025); `studio auto run` has no promote flag (FR-006; the CLI itself is MG-767).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every loop step leaves a durable record (Priority: P1)

A person or experiment runner who lets the autonomous loop (MG-758) work on a draft can read afterwards, step by step, what the loop did and why: the step kind, the iteration, the song revisions in and out, the check results, the located fault, the action and its seed, the selection or refusal reason, the stop rule, the provider label and the budget used. The records are written to the song workspace as the run goes, so a run that is killed still leaves every step it finished.

**Why this priority**: without complete step records an autonomous run cannot be diagnosed (Cemri et al. 2025) or trusted (C20-R4).

**Independent Test**: `core.r6_auto_decision_log` runs the scripted loop runs with a log and compares the stored records with the run's steps.

**Acceptance Scenarios**:

1. **Given** a scripted loop run with a decision log, **When** the run ends, **Then** the session's log holds exactly one record per step, in step order, with the step's kind, iteration, revisions, reason and code.
2. **Given** a run that is stopped part way (the process ends after step k), **When** the log is read, **Then** it holds the records of steps 1..k and every one is intact.
3. **Given** a mock reply that carries a planted secret string, **When** any record of that run is read, **Then** no record contains the secret (records hold codes, hashes and check values, never reply text).

---

### User Story 2 - The log cannot be changed unnoticed and can be replayed (Priority: P1)

Each record carries the hash of the record before it, so the person can verify that the log is complete and unchanged, and the staged revisions named in the log can be compared with the draft branch and with a fresh run from the logged inputs.

**Why this priority**: an inspectable log that can be edited silently, or that does not match the draft, backs nothing.

**Independent Test**: `core.r6_auto_log_chain` verifies the chain of every scripted run, detects a planted edit, removal and reorder, and replays the staged revisions.

**Acceptance Scenarios**:

1. **Given** the log of a completed run, **When** its chain is verified, **Then** every record's previous-hash equals the hash of the record before it (the first refers to the all-zero hash) and every record's own hash is correct.
2. **Given** a log in which one record was altered, removed or moved, **When** the chain is verified, **Then** the verification fails and names the first bad position.
3. **Given** the log of a completed run, **When** the staged revisions it names are replayed, **Then** they equal the draft branch's revisions in order and the revisions of a fresh run with the logged seed and inputs.

---

### User Story 3 - The loop can never promote (Priority: P1)

Promotion of a draft to accepted main remains the person's explicit act (the R6-025 `promote` with session and rationale). Any promotion attempted from loop code is refused with `orch.auto.promotion_refused`, recorded in the decision log, and changes nothing.

**Why this priority**: C09-R3 and C07-R3 rest on the person deciding what becomes accepted.

**Independent Test**: `core.r6_auto_never_promotes` plants a loop-side promotion attempt and checks the refusal, the record and the unchanged main; it also checks that the loop code has no path to the promotion call.

**Acceptance Scenarios**:

1. **Given** a running or finished loop, **When** loop code attempts a promotion, **Then** it is refused with `orch.auto.promotion_refused`, a `promote` record with that code is appended to the log, and main and the session's decisions are unchanged.
2. **Given** a loop run, **When** it ends in any outcome, **Then** the session holds no promotion decision and main is unchanged; the person's own promote afterwards still works.
3. **Given** the loop source, **When** it is scanned, **Then** it references no promotion entry point other than the refusing guard.

### Edge Cases

- A record larger than the per-record limit is refused before anything is written for that step and the run ends with an error; the earlier records stay intact. Any other log write failure (store busy, read-only) ends the run the same way with the store's error, before the step's effect goes further.
- A run that is refused before its first step (mode, not started, not draft, options) writes no record.
- A log that is empty verifies as intact with zero records.
- Two runs in the same session append to one log; the chain continues across runs and each run's records carry a run number.
- Replay of a run that staged nothing yields an empty revision list, equal to the unchanged draft.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A run without a decision log writes no record and keeps its MG-758 steps unchanged. When a decision log is given, the loop MUST append one record (schema `mg.auto.decision/1`) per step to the session's log in the song workspace, in step order; a step's record MUST be durable before the loop sends a provider request or ends the run, and a stage record MUST be written right after its draft write, before the next step.
- **FR-002**: A record MUST hold: run number and sequence number, step index, kind and iteration, input and output song revision hashes, the check results per check (id, satisfied, distance) for check steps, the located fault, the action, its seed and arguments, the selection or refusal reason and code, the stop rule for stop steps, the provider label (`offline`, `mock`, `replay`) and the budget used so far (evaluations, provider requests, cost 0 for offline and mock).
- **FR-003**: Records MUST be append-only and hash-chained: each holds the hash of the previous record of the same log (the first holds 64 zeros) and its own hash over its content; verification MUST report intact or the first bad sequence position.
- **FR-004**: The log MUST NOT hold raw replies, transcripts, prompt text or credentials; a record is at most 16 KiB (the workspace event payload limit, inside the 64 KiB ceiling) and larger song data is referenced by revision hash, never copied.
- **FR-005**: Replay MUST list the staged revisions in log order; for a completed run they MUST equal the draft branch's revisions written by the run and the staged revisions of a fresh run with the same inputs and seed.
- **FR-006**: The loop MUST expose no promotion path (and no loop option or later CLI run flag promotes): its only promotion entry point is a guard that always refuses with `orch.auto.promotion_refused`, appends a `promote` record with that code and changes nothing; promotion stays the person's `promote` with explicit session and rationale (R6-025).
- **FR-007**: The decision log MUST be offline (zero outbound connections, 0 USD) and part of the Qt-free core; reading it MUST NOT change it.

### Key Entities

- **Decision record**: one loop step as written to the log (fields of FR-002 plus previous hash and own hash).
- **Decision log**: the ordered records of one autonomous session in the song workspace.
- **Chain verification**: intact or the first bad position, with the number of records checked.
- **Replay**: the staged revisions named in a log, in order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of the scripted runs (the frozen-song run and the five MG-758 mock scripts) the log holds exactly one record per step, in order, with an intact chain.
- **SC-002**: A planted edit, a removed record and a swapped pair are each detected at the right position (3/3).
- **SC-003**: Replay equals the draft branch's staged revisions and a fresh run's in 100% of completed scripted runs.
- **SC-004**: The planted loop-side promotion is refused and logged in 1 of 1 runs; main is unchanged in 100% of runs.
- **SC-005**: 0 records contain the planted secret.

## Assumptions

- The log lives in the song workspace's event records (MG-340 journal style), one event per record, subject the session id; this keeps it with the project and inside the portable archive (raw transcripts stay opt-in and outside the log).
- 16 KiB per record is the workspace's event payload limit and is below the 64 KiB ceiling of the plan; check results are stored as id, satisfied and distance only.
- A kill between a stage write and its record leaves a draft revision without a record; replay reports it ("the draft head has no stage record": the newest run's last stage record must name the draft head), so it is detectable, not silent.
- The CLI listing of the log (`studio auto log`) belongs to MG-767.
