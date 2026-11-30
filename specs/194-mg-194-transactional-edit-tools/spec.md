# Feature Specification: MG-194 Transactional edit tools

**Feature Branch**: `worktree-agent-a6be11ea8ebfa5468` (spec directory `194-mg-194-transactional-edit-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-194 Transactional edit tools: Expose preview, apply patch, undo and revision compare. Define
prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Atomic write and stale revision
refusal. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, their side-effect classes and capabilities? -> A: `edit.preview` (read_only, `score.read`), `edit.apply`
  (candidate_write, `candidate.write` + `score.read`), `edit.undo` (candidate_write, `candidate.write`), `edit.compare` (read_only,
  `score.read`). None has `project.mutate`; the result of apply and undo states `project_changed: false`.
- Q: In what form is the patch given? -> A: The existing MG-159 patch document (JSON text with `base_revision` and `ops`, at most
  262144 bytes and 256 operations), the same format `candidate.create` accepts, so previews, applies and replays use one format.
  The target is `session_id` + `project_id` + optional `candidate_id` (patch the candidate instead of the project).
- Q: How is "stale" decided for apply and undo? -> A: Apply: the patch's `base_revision` must equal the target's current revision
  (the transaction engine's `mgl.tx.stale_revision`, reported as `mcp.edit.stale_revision`). Undo: the caller passes
  `expected_revision`, which must equal the candidate's revision (`mcp.edit.stale_revision`).
- Q: What does undo restore and what if other candidates were built on the candidate? -> A: Candidates record their parent (the
  project or a candidate). Undo removes the candidate and returns `restored` = {`candidate_id` of the parent or empty for the
  project, `revision`}; the returned revision equals the candidate's base revision. A candidate with derived candidates is refused
  (`mcp.edit.has_descendants`), so undo is always last-step-first and never orphans a candidate.
- Q: How are atomicity and comparison results bounded and demonstrated? -> A: The tests snapshot the session (candidate ids and
  revisions, project revision) before and after every refused apply (bad op, locked track, stale revision, full storage) and
  require equality. Comparison id lists are capped at 256 each with `truncated` flags; plan locations at 100.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Apply a patch atomically, or not at all (Priority: P1)

An assistant connected to MidiGenesis prepares a musical change (a patch of typed operations such as revising a chord,
replacing a motif, regenerating a phrase or adjusting a part) against a known revision of an opened project, or of one of its
temporary candidates, and asks the server to apply it. Either every operation succeeds and exactly one new temporary candidate
holds the result, or nothing changes at all: no candidate is stored, the project and every existing candidate keep their
revisions, and the reason (failing operation, locked material, stale revision) is reported. The user's project and its file are
never changed; making a candidate part of the project stays a user action in the studio.

**Why this priority**: "Atomic write and stale revision refusal" is the acceptance.

**Independent Test**: Apply a valid patch and check one new candidate with the reported revision; apply a patch whose second
operation fails and check that the session (candidate list, revisions) is byte-identical before and after; apply a patch prepared
against an older revision and check the typed stale refusal with nothing stored.

**Acceptance Scenarios**:

1. **Given** an opened project and a valid patch against its current revision, **When** it is applied, **Then** exactly one new
   candidate exists whose base revision is the project revision and whose revision is reported.
2. **Given** a patch with several operations of which one fails (invalid target or locked material), **When** it is applied,
   **Then** no candidate is stored, the session is unchanged and the failing operation is named.
3. **Given** a patch prepared against a revision that is no longer the target's revision, **When** it is applied, **Then** it is
   refused as stale and nothing is stored.
4. **Given** any applied patch, **Then** the result states that the project itself was not changed and that applying the candidate
   to the project is a user action.

---

### User Story 2 - Preview a patch without storing anything (Priority: P1)

The assistant asks what a patch would do before applying it: the revision it would produce, the notes added, removed and changed,
the parts, sections and chords touched, or the reason it would be refused. The preview never stores anything.

**Independent Test**: Preview a patch, then apply it; the previewed revision equals the applied candidate's revision and the
session was unchanged by the preview. Preview a refused patch; the same refusal is reported as data.

**Acceptance Scenarios**:

1. **Given** a valid patch, **When** it is previewed, **Then** the would-be revision and change summary are returned and the
   candidate count is unchanged.
2. **Given** a stale or locked patch, **When** it is previewed, **Then** the preview reports `ok: false` with the typed reason.

---

### User Story 3 - Undo the most recent candidate step (Priority: P2)

The assistant takes back its latest step: given a candidate and the revision it believes that candidate has, the server removes
the candidate and returns the state it was derived from (the project or the parent candidate) with that state's revision. A wrong
expected revision is refused as stale; a candidate that other candidates were derived from cannot be undone until those are
undone first.

**Independent Test**: Apply two chained patches, undo the second and check the returned revision equals the first candidate's
revision; undo the first and check the project revision is returned; check stale and has-children refusals change nothing.

**Acceptance Scenarios**:

1. **Given** a candidate derived from another candidate, **When** it is undone with its correct revision, **Then** it is removed
   and the parent candidate and its revision are returned.
2. **Given** an incorrect expected revision, **Then** a stale refusal and the candidate is kept.
3. **Given** a candidate with derived candidates, **Then** a typed refusal and nothing removed.

---

### User Story 4 - Compare two revisions (Priority: P2)

The assistant compares any two states of the same project in a session (the project and a candidate, or two candidates) and gets
the semantic difference: both revisions, notes added, removed and modified (ids, bounded), chords changed, parts and sections
changed and changed plan locations (bounded), and whether the states are identical.

**Independent Test**: Compare a project with a candidate produced from it; the result equals the difference recorded when the
candidate was made. Compare a state with itself; identical.

**Acceptance Scenarios**:

1. **Given** a project and a candidate, **Then** the comparison equals the library's semantic difference.
2. **Given** states of different projects, **Then** a typed refusal.

### Edge Cases

- Candidate storage full: the apply is refused before any work and nothing is stored.
- Patch text that is not a valid patch document: refused with the parse reason, nothing stored.
- Patch with zero operations or more than the operation limit: refused by the patch format.
- Undo of an unknown candidate, or of a candidate of another session: typed refusal (ids are per session).
- Comparison results with more than 256 ids in a list: the list is truncated and flagged.
- Applying to a candidate of another project: typed refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST preview a patch against an opened project or one of its candidates without storing anything,
  returning ok/refusal, the would-be revision and a change summary.
- **FR-002**: The server MUST apply a patch all-or-nothing: on success exactly one new temporary candidate is stored; on any
  failure the session is unchanged.
- **FR-003**: The server MUST refuse a patch whose base revision is not the target's current revision (stale revision), with a
  typed reason, storing nothing.
- **FR-004**: Locked parts, sections, chords and notes MUST never be changed (typed refusal).
- **FR-005**: The server MUST undo the newest step of a candidate chain given the expected revision, returning the parent state
  and its revision; stale expectations and candidates with descendants are refused.
- **FR-006**: The server MUST compare two states of the same project and return the semantic difference (bounded lists).
- **FR-007**: No tool may change the user's project or its file, accept or return a path, or use shell, file, network or process
  capabilities; previews and comparisons are read-only; apply and undo change only session candidates.

### Key Entities

- **Patch**: base revision plus 1..256 typed operations.
- **Target**: an opened project or one of its candidates in a session.
- **Candidate**: temporary in-memory state with base revision, revision, parent (project or candidate) and the patch that made it.
- **Change summary**: notes added/removed/modified, chords changed, parts, sections, plan locations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of failing patches (invalid operation, locked material, stale revision, full storage) leave the session
  identical (same candidates, same revisions).
- **SC-002**: 100% of successful applies add exactly one candidate whose revision equals the previewed revision.
- **SC-003**: 100% of stale patches and stale undo requests are refused with the stale reason.
- **SC-004**: Undo returns exactly the parent's revision in 100% of checked chains; comparisons equal the library difference in
  100% of checked cases; existing tests stay green in Debug, Release and core-only builds.

## Non-goals

- No change to the user's project or file (no "commit" to the project), no persistent undo history across sessions, no new
  patch operations, no merge of divergent candidates, no audio.

## Assumptions

- MG-159 patch transactions (`applyTransaction`, revisions, semantic diff) and MG-185 workspace sessions are reused unchanged in
  behaviour; MG-182..MG-193 tools are not changed.
- Undo removes the candidate step; the parent state is already stored, so restoring it needs no new snapshot.
