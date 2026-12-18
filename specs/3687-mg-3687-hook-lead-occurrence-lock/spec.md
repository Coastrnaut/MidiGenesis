# Feature Specification: Hook and lead occurrence lock for chart-morph and experiment ops

**Feature Branch**: `feat/mg-3686-3687` (group branch with MG-3686)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3687 ledger row (owner decision 225, item N2). Lead brief 2026-12-18: "the hook/lead occurrence lock.
Coordinate with MG-3607's anchors format (mg.chart.identity-anchors/1) and MG-3677's occurrence ids rather than
inventing a third occurrence notation." Guard rail: no number Music's lane uses may move.

## Clarifications

### Session 2026-12-18

These were resolved autonomously with the recommended option. Each is a reversible lead decision.

- Q: Is the lead lane named by its lane code or by the sidecar's track name? → A: By the sidecar row's `lane` (the
  exported track name), so the lock and the join use one notation.
- Q: Which join occurrences count as changing a locked occurrence? → A: Every occurrence whose `logical_before` is
  locked: changed, trimmed, reverted and removed. An added note has no before id.
- Q: How is the lock pinned in a review plan? → A: As `occurrence_lock` {path, sha256}, like the other pinned review
  inputs. The path is relative to the review's work folder or absolute.
- Q: What does the runner export to rebuild the base sidecar? → A: The review's base chart with the review's credit
  (`midi-export --occurrences`). Different bytes give `chart.lock.stale`, never a pass.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lock a title's hook and lead before morphing (Priority: P1)

A reviewer exports the parent chart with its MG-3677 occurrence sidecar. They then make a lock that names:
- the lead lane;
- the hook occurrences, by their logical ids (`mg.occurrence.id/1`, the sidecar's `logical_id`);
- optionally, the MG-3607 identity-anchors file and its hook phrases that the occurrences come from.

The lock is checked against the sidecar when it is made, so it can never name an occurrence that does not exist.

**Why this priority**: there is nothing to enforce without a valid lock.

**Independent Test**: make a lock from a synthetic sidecar. Unknown ids, a missing lead lane, duplicate ids and
anchors phrases that are not hooks are each refused with `chart.lock.invalid`.

**Acceptance Scenarios**:

1. **Given** a sidecar and logical ids present in it, **When** a lock is made with a lead lane present in the sidecar,
   **Then** the lock records:
   - the sidecar sha256;
   - the lead lane;
   - each hook with its lane;
   - the id scheme `mg.occurrence.id/1`.
2. **Given** an id that is not in the sidecar, or a lead lane the sidecar does not have, **When** a lock is made,
   **Then** it is refused with `chart.lock.invalid`, naming the first bad value.
3. **Given** an identity-anchors file and phrase ids, **When** a lock is made, **Then** each phrase must exist with role
   hook, answer or quote. The lock records the anchors file's sha256 and the phrase ids; otherwise the lock is
   `chart.lock.invalid`.

---

### User Story 2 - An op that would change a locked occurrence is refused before scoring (Priority: P1)

An experiment or morph batch whose review plan names a lock applies its ops. When an op changes, trims, reverts or
removes a locked occurrence, the candidate is refused with `chart.lock.occurrence_changed`, naming the logical ids
and kinds. This happens before the candidate is scored. An op that leaves every locked occurrence alone passes, and
its scores are exactly what they would be without the lock.

**Why this priority**: this is the protection the owner asked for (decision 225, N2).

**Independent Test**: planted joins (`mg.occurrences.join/1`) cover these cases:
- a locked occurrence changed;
- a locked occurrence removed;
- an unlocked occurrence in the lead lane changed;
- an unlocked lane changed;
- a join against another sidecar.

**Acceptance Scenarios**:

1. **Given** a lock and a join whose occurrences include a locked logical id with kind changed, trimmed, reverted or
   removed, **When** the lock is checked, **Then** the status is `refused` with code `chart.lock.occurrence_changed`,
   and each such id is listed with its kind.
2. **Given** a join that changes only unlocked occurrences (in the lead lane or in other lanes), **When** the lock is
   checked, **Then** the status is `pass` and nothing is listed.
3. **Given** a join made against a sidecar other than the lock's, **When** the lock is checked, **Then** the status is
   `refused` with `chart.lock.stale`. A lock cannot vouch for other bytes.
4. **Given** a review plan with `occurrence_lock` {path, sha256}, **When** a candidate's ops change a locked
   occurrence, **Then** the candidate fails before its scores are computed, with the code in its reason.
5. **Given** a review plan without `occurrence_lock`, **When** the same candidate runs, **Then** nothing about it
   changes: no extra export, no extra field and the same scores.

### Edge Cases

- An op with no edit trace passes without a check when the chart bytes are unchanged.
- An op that changed the chart but has no edit trace is refused with `chart.lock.untraced`.
- A lock file whose sha256 differs from the plan's pin is refused as stale input, like every pinned review file.
- Added notes have no "before" id, so they never trigger the lock, even in the lead lane.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A lock (`mg.chart.occurrence-lock/1`) MUST be made only from an MG-3677 sidecar. It names:
  - `id_scheme` `mg.occurrence.id/1`;
  - `sidecar_sha256`;
  - `lead`, a lane present in the sidecar;
  - `hooks` [{logical_id, lane}], at least one, each id present and unique, each in the lead lane (any lane when a named
    anchors phrase has role quote, a hook quote);
  - `anchors`: null, or {sha256, phrases}, every phrase with role hook, answer or quote in an
    `mg.chart.identity-anchors/1` file.

  Any violation is refused with `chart.lock.invalid`.
- **FR-002**: A lock check MUST take a lock and an ordered chain of MG-3677 joins (one per applied step) and give `mg.chart.lock-check/1` {status pass |
  refused, code, changed}. The codes are:
  - `chart.lock.stale`: the chain does not start at the lock's sidecar, or a join's before is not the previous join's after;
  - `chart.lock.occurrence_changed`: a join occurrence whose `logical_before` is a locked id;
  - `chart.lock.invalid`: the input is malformed.
- **FR-003**: The CLI MUST offer `occurrences lock` (make) and `occurrences lock-check`. Exit codes are 0 pass or
  written, 5 refused, 2 usage and 3 input or output.
- **FR-004**: When a review plan names `occurrence_lock` {path, sha256}, the review runner MUST check every candidate
  before scoring it. That covers the morph ops, bundles, lane replaces and alternatives that chart.experiment and morph
  batches run. The check is done through the product commands: export with sidecar and lineage, join, and lock-check.
  A refusal fails the candidate with the code. A step that changed the chart without an edit trace is refused with
  `chart.lock.untraced`.
- **FR-005**: Without `occurrence_lock` nothing changes: no command, field or score differs (opt-in, guard rail).
- **FR-006**: The lock logic is in the Qt-free core, offline and deterministic. The review Python only calls the
  product commands and does no hashing of its own (thin-wrapper rule).

### Key Entities

- **Occurrence lock**: the lead lane and the hook logical ids of one parent export, with an optional anchors link.
- **Lock check**: the result of a lock against one join.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each refusal code is shown by at least one planted case. The pass cases (an unlocked lead-lane note, an
  unlocked lane, no trace) pass.
- **SC-002**: With no lock in the plan, the review, experiment and morph tests pass unchanged.
- **SC-003**: Making a lock and checking it twice from the same inputs gives byte-identical output.

## Assumptions

- The lock's sidecar is the one exported from the review's base chart with the review's credit. The runner rebuilds
  that sidecar, and `chart.lock.stale` refuses any difference.
- A bundle changes each lane and section scope at most once, so one lineage step covers it. A second change of the
  same scope in one candidate fails the lineage, as MG-3677 refuses it, and never silently passes.
- The lead lane is recorded and validated. Only the hook occurrences are locked; other lead-lane notes stay free
  (acceptance: "unlocked lanes are unaffected"; the lead's non-hook notes are treated alike).
