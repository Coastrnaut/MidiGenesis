# Feature Specification: MG-364 Dependency invalidation

**Feature Branch**: `364-mg-364-dependency-invalidation`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-364 Dependency invalidation: Invalidate tasks and proposals when required upstream harmony/motif/lock changes. Acceptance: Affected scope only; unrelated work retained and stale tasks labeled."

**Dependency**: MG-363 (stored candidates with base revision and footprint). Uses MG-358 task kinds and regions, MG-359/360 durable tasks with their read and write sets and assignments, MG-362 footprints and the MG-202 lock summary.

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults (round 3 agent rules); none is an owner approval.

- Q: What do the default read sets of the eight task kinds contain? → A: form and review read everything (plan, constraints, harmony, motifs, locks and notes of the whole song); harmony reads the plan, constraints and locks of its region; motif reads the plan, constraints, harmony and locks of its region; bass, rhythm, orchestration and expression read harmony, all motifs, locks and every track's notes in their region plus the constraints. A task may store an explicit, narrower read set.
- Q: Which change in notes counts? → A: Note cells (track, bar) added, removed or modified by stable id, as in the coordinator footprint; a task is stale for notes only when it declared a note read on that track (or all tracks) and bar.
- Q: Are bars for a candidate the base bars or the new bars? → A: Changes are located in the versions that were compared (old and new positions both count), so a moved chord or note invalidates both regions.
- Q: Does a stale label change the task's lifecycle state? → A: No. The MG-357 lifecycle has no stale state; the label is an append-only `task.stale` or `candidate.stale` record. Retry or re-plan of stale work is a later feature.
- Q: Which comparison triggers a pass? → A: The caller passes the old and new versions (for example the version a task was based on and the current head); for candidates the old version is the candidate's base revision. The pass is pure plus one write transaction for the labels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Changing the harmony marks only dependent work stale (Priority: P1)

A song session has planned and running work: a bass line for the chorus (bars 9..16), drums for the verse (bars 1..8) and a stored bass candidate for the chorus. The person (or an approved change) revises the chorus chords. MidiGenesis compares the new accepted version with the version each task and candidate was prepared against and marks as stale exactly the work that depended on what changed: the chorus bass task and its stored candidate, because they read the chorus harmony. The verse drums are not touched and keep their state and candidates.

**Why this priority**: The acceptance criterion: affected scope only, unrelated work retained, stale work labelled.

**Independent Test**: With three tasks over different bars and kinds and two stored candidates, change the chords of bars 9..10 only. Exactly the tasks and candidates whose declared reads include the harmony of bars 9..10 are labelled stale with a reason naming "harmony" and the bars; the others are reported unaffected and keep their state.

**Acceptance Scenarios**:

1. **Given** a chorus bass task reading the harmony of bars 9..16, **When** the chord of bar 10 changes, **Then** the task is labelled stale with reason "harmony bars 10".
2. **Given** a verse drum task reading bars 1..8, **When** the chord of bar 10 changes, **Then** the task is unaffected and keeps its state, assignment and candidates.
3. **Given** a stored candidate of the chorus bass task, **When** the chorus harmony changes, **Then** the candidate is labelled stale and is no longer offered for approval; it is not deleted.

---

### User Story 2 - Motif and lock changes invalidate their dependants (Priority: P1)

A task that develops a motif depends on that motif's definition; a task over some bars and tracks depends on the locks there. When a motif's definition changes, every task and candidate that reads that motif becomes stale; when a lock is added or removed on a track, note, chord or section inside a task's scope, the task and its candidates become stale (a candidate prepared under other locks may now change locked material, or may have avoided material that is now free). Changes to other motifs or to locks elsewhere leave them unaffected.

**Independent Test**: Change motif "hook" and lock a note in bar 3: only the tasks reading motif "hook" or covering bar 3 of that track are labelled stale, with reasons "motif hook" and "lock note:<id>".

**Acceptance Scenarios**:

1. **Given** a melody task reading motif "hook", **When** motif "hook" changes, **Then** it is labelled stale with reason "motif hook".
2. **Given** a task over bars 1..4 of "Lead", **When** a note of "Lead" in bar 3 is locked, **Then** the task is labelled stale with reason naming the lock.

---

### User Story 3 - Stale labels are durable and explainable (Priority: P2)

Each stale label is recorded durably with the task or candidate, the revision that caused it, the dependency kind (harmony, motif, lock, notes, constraint, plan) and the exact bars, tracks or ids. Reopening the workspace shows the same labels; labels are never removed silently and never delete tasks or candidates. Recomputing for the same change records nothing new.

**Independent Test**: Label, reopen, list labels: identical; re-run for the same revision: no new records.

### Edge Cases

- A change that only touches notes in bars a task merely reads (its own track's notes in scope): the task becomes stale only if it declared a note read for that track and bar.
- Plan or constraint changes: tasks that read the plan or that constraint are stale; tasks with no such read are not.
- Whole-song tasks (e.g. review) that read everything: stale on any musical change.
- Tasks already in a final state (succeeded, cancelled): not labelled (their results are history), but their stored candidates still are.
- A change identical in content to the base (no-op revision): nothing is stale.
- A task with an empty read set: never stale by dependency (it is reported as "no declared reads").
- Many tasks: labelling is a single durable write per invalidation pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST describe each task's required upstream inputs as a read set: harmony bar ranges, motif ids, lock scope (tracks and bars), note reads (tracks and bars), constraint ids and a plan flag; a default read set MUST be derivable from the task kind and region.
- **FR-002**: The system MUST compute the upstream change between two versions as: chord bars changed, motif ids changed, lock changes (each with its track, bar or label), note cells changed, constraint ids changed and whether the plan changed.
- **FR-003**: A task or candidate MUST be stale exactly when its read set intersects the change; each stale verdict MUST carry the matching dependency kinds and the intersecting bars, tracks or ids.
- **FR-004**: Unaffected tasks and candidates MUST be reported as retained and MUST NOT be changed in any way.
- **FR-005**: Stale labels MUST be stored durably and append-only, referencing the causing revision; they MUST NOT delete or alter tasks, assignments or candidates, and MUST be idempotent per (subject, causing revision).
- **FR-006**: Stale candidates MUST be excluded when offering candidates for approval; they remain listable as history.
- **FR-007**: Final tasks (succeeded, cancelled) MUST NOT be labelled; their candidates MUST be.
- **FR-009**: A stored candidate's dependencies MUST be its task's read set plus the notes of its own footprint (the track and bar cells it changed), compared from the candidate's base version.
- **FR-008**: Nothing in this feature sends work, starts tasks or changes a branch.

### Key Entities

- **Read set**: the declared upstream inputs of a task (FR-001).
- **Upstream change**: the dependency-relevant difference between two versions (FR-002).
- **Stale label**: subject (task or candidate), causing revision, matching dependencies.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture matrix (harmony, motif, lock, notes, constraint, plan changes against at least 6 tasks), 100% of dependent tasks and candidates are labelled stale and 0 independent ones are.
- **SC-002**: 100% of labels survive reopen unchanged; re-running a pass creates 0 duplicates.
- **SC-003**: 0 tasks, assignments, candidates or branch heads change during an invalidation pass (other than appended labels).

## Assumptions

- Read sets are stored in the task's existing read-set field as JSON (MG-319 `tasks.read_set`); the default derivation is used when it is empty.
- Labels are append-only events (no migration).
- Re-dispatch of stale tasks is a later feature (retry/resume); this feature only labels.
