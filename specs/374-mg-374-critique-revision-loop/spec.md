# Feature Specification: MG-374 Critique revision loop

**Feature Branch**: `worktree-agent-a92e01ab83dc5c509` (spec directory `374-mg-374-critique-revision-loop`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-374 Critique revision loop (AMENDED): Persist every evaluated iteration and
accepted/rejected patch, target deltas and stop reason; critique and revision roles may call evaluation, metric and
compare MCP tools from the MG-361 role tool sets. Acceptance: resume at correct iteration; no duplicate candidate
commits; scores not claims of taste; tool results cited in findings link exact bars and metric values."

**Design basis**: autocreator.md section 6 (task DAG "validation and critique -> bounded revision -> user approval";
"findings linking to bars"; "Report symbolic metrics separately from taste and human listening"; owner amendment
2026-12-01: critique and revision roles may call curated evaluation tools; tool changes are staged proposals only) and
section 5 (persist every validated candidate before display; resume from committed boundaries). Builds on MG-219
(bounded critique iteration in memory), MG-216 critic, MG-217 revision specialist, MG-362 ingestion, MG-363 candidate
storage, MG-373 shared budget and the MG-174 tool loop.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where are round and stop records kept? → A: As append-only workspace events (subject = the loop's task), payload
  schema mg.critique.round/1 and mg.critique.stopped/1; patches as content-addressed patch blobs. No schema migration.
- Q: How does a resumed loop know its kept state? → A: From the last kept round's stored candidate (loaded and hash
  verified); without a kept round, from the loop's base version. The base version token is recorded in every record.
- Q: What makes candidate storage idempotent across a crash? → A: The candidate store's (task, base revision, result
  hash) identity: the recomputed round has the same cumulative patch, so the existing candidate is found.
- Q: Which provider work is in scope? → A: The loop itself is offline (MG-216/217 native roles). A provider is used only
  for an optional tool-using critique commentary whose findings must cite tool results; tests use scripted mocks only.
- Q: How are the tool names exposed? → A: evaluate_metrics, evaluate_diagnose and evaluate_compare (provider tool
  names; read-only analysis), strict schemas, results as JSON text; they never change any version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every critique round is kept, with what changed and why (Priority: P1)

The musician asks MidiGenesis to critique and revise a draft for a few rounds. Each round measures the draft, picks the
largest measured deviation, proposes a small revision, measures again and either keeps the revision (the measured load
dropped) or rolls it back. Every round - kept or rolled back - is saved in the project: which finding it targeted
(metric, track, exact bars), the measured values before and after, the change (as an exact patch), whether it was
kept, and why. When the loop ends, the reason is saved too (rounds used up, nothing left to fix, no progress, budget,
time, cancelled). Kept revisions are saved as reviewable candidates; nothing reaches the accepted song without the
musician's approval.

**Why this priority**: Without a durable record, a crash or restart loses the critique work and its reasoning.

**Independent Test**: Run a three-round loop on a fixture; the project then holds three round records with targets,
before/after values and kept/rolled-back flags, one stop record, and one candidate per kept round; main is unchanged.

**Acceptance Scenarios**:

1. **Given** a draft with measurable deviations, **When** the loop runs 3 rounds, **Then** 3 round records and 1 stop
   record exist, each round names its metric, track (when any) and bar range, and the values before and after.
2. **Given** a round whose revision did not reduce the measured load, **When** it ends, **Then** it is recorded as
   rolled back with its patch and the reason, and no candidate is stored for it.
3. **Given** kept rounds, **When** the loop ends, **Then** each kept round has exactly one stored candidate holding the
   cumulative revisions so far, and the accepted song is unchanged.

---

### User Story 2 - After a crash the loop continues where it stopped, without duplicates (Priority: P1)

MidiGenesis closes in the middle of a loop. When the musician resumes, the loop continues at the next round that was
not completed, from the last kept revision, and produces exactly what an uninterrupted run would have produced. A round
that was being stored when the crash happened is not stored twice.

**Independent Test**: Run 1 round, "crash", resume to 3 rounds; compare with an uninterrupted 3-round run: identical
round records (targets, values, decisions), identical final content, and the same number of candidates (no
duplicates). Resuming a finished loop does nothing.

**Acceptance Scenarios**:

1. **Given** a loop interrupted after round 1, **When** resumed, **Then** the next recorded round is round 2.
2. **Given** a crash after a kept round's candidate was stored but before its round record, **When** resumed, **Then**
   the round is recomputed and the same candidate is found, not stored again.
3. **Given** a stopped loop, **When** resumed, **Then** nothing changes and the stop record is reported.

---

### User Story 3 - Findings cite measured values at exact bars; no taste claims (Priority: P1)

The critique and revision roles can consult evaluation tools: measure the metric vector, localize one metric to bars
and tracks, and compare two versions. Every finding the loop records cites the tool result it came from: the metric,
its value and typical value, the deviation and the exact bars (and track). These citations are checked against a fresh
measurement before they are saved; a citation that does not match is refused. Every record states that the values are
symbolic measurements, not judgements of musical quality or taste.

**Independent Test**: A scripted tool-using mock calls the three tools and cites one result; the cited values match a
recomputation and are saved; a fabricated value is refused. Every saved record carries the "not a judgement of taste"
basis and no aesthetic claim.

**Acceptance Scenarios**:

1. **Given** a round, **When** it is recorded, **Then** its finding cites the metric, value, typical value, deviation
   and bar range that a fresh localization of the "before" version reproduces exactly.
2. **Given** a provider that cites a value not produced by the tools, **When** the findings are checked, **Then** the
   citation is refused with the mismatching field.
3. **Given** the tools, **When** offered to a role, **Then** they are read-only analysis tools (at most 20 tools in all
   with the role's own set) and every tool turn counts against the shared budget (MG-373).

### Edge Cases

- No finding at all: the loop stops "no findings" with zero rounds and no candidate.
- Locked material: findings on locked notes are not revised (MG-219 rule); a round targeting them is not produced.
- Budget or cancellation mid-loop: completed rounds stay; the stop reason is budget or cancelled.
- The accepted song changed since the loop's base: resuming refuses to continue on an old base (stale), records nothing.
- A loop id is reused for a different base: refused.
- Read-only project: refused before any record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each evaluated round MUST be persisted with: loop id, round number, target finding (metric, kind,
  track, first bar, bar count), measured load and finding count before and after, the target's deviation before and
  after (target delta), the exact patch (operations and content hash), kept or rolled back, reason, seed.
- **FR-002**: Each kept round MUST store exactly one candidate holding the cumulative revisions (base + all kept
  patches so far) through the existing candidate store; storing MUST be idempotent so a recomputed round never creates
  a second candidate.
- **FR-003**: The stop reason (max rounds, no findings, no candidate, stagnation, budget, time, cancelled) and final
  measurement MUST be persisted once per loop.
- **FR-004**: Resume MUST continue at the first round without a record, from the last kept revision, with the same
  seeds, so that the records equal those of an uninterrupted run; a stopped loop MUST NOT run again.
- **FR-005**: Every recorded finding MUST cite the measured metric value, typical value, deviation, track and exact
  bars; citations MUST be verified against a fresh localization of the measured version and refused on mismatch.
- **FR-006**: The roles MUST be offered three read-only evaluation tools - metric vector, metric localization and
  version comparison - bound to the loop's own versions, together with no write tools; every tool-loop turn counts
  against the shared budget.
- **FR-007**: Every record MUST state that values are symbolic measurements and not judgements of quality or taste,
  and MUST NOT contain an aesthetic score.
- **FR-008**: The accepted main version MUST NOT change; kept revisions are candidates for the person's approval.
- **FR-009**: Records hold codes, ids, numbers and hashes only: no prompt, response text, key or personal path.

### Key Entities

- **Critique loop**: id, task, base version token, options (rounds, margin, patience, seed), state (running/stopped).
- **Round record**: as FR-001 plus citations and the kept candidate's record hash.
- **Stop record**: reason, detail, rounds, kept rounds, final measurement, totals.
- **Citation**: tool, metric, kind, track, bars, value, typical, deviation.

### Non-goals

- No GUI. No claim that a lower load is "better music". No real provider calls in tests.

## Success Criteria *(mandatory)*

- **SC-001**: An interrupted-and-resumed 3-round loop yields records identical to an uninterrupted one (100% of
  fields compared) and the same candidate count.
- **SC-002**: 0 duplicate candidates after recomputing a round whose candidate was already stored.
- **SC-003**: 100% of recorded citations reproduce on recomputation; 100% of fabricated citations in the test are refused.
- **SC-004**: 100% of records carry the measurement basis statement and no aesthetic judgement.

## Assumptions

- Round mechanics (target choice, patch candidates, acceptance by load margin, stagnation) are the existing MG-219 rules,
  run one round at a time with seed = base seed + round number.
- The evaluation tools mirror the registry's evaluate.metrics, evaluate.diagnose and evaluate.compare on the loop's
  in-memory versions, because the registry versions need an opened file-workspace project; their results use the same
  analysis functions.
