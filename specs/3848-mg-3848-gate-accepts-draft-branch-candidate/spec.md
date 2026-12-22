# Feature Specification: Quality gate accepts a candidate that targets a draft branch (MG-3848)

**Feature Branch**: `feat/g-findings-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3848. The MCP tool evaluate.gate only reaches workspace-session projects and candidates; a candidate stored on a draft branch of the bound song workspace (song.propose, song.compose_draft, autonomous runs) cannot be gated, so autonomous runs on draft branches cannot gate their own candidates. Accept a draft-branch target, gate it like a candidate with the main branch as the lock reference, stay read-only, and keep main-branch promotion explicit. AC-1: a candidate targeting a draft branch is gated like one on main; promotion to main still needs the person; a planted silent promotion is refused."

## Clarifications

### Session 2026-12-21

- Q: Which main version is the reference for locked material: the head of main now, or the version the draft was prepared on? → A: The head of main now: the locks the person holds today are the ones a later approval must respect (autonomous default; matches the studio's approval check).
- Q: Does passing the gate on a draft branch record anything (a note, a flag) in the song? → A: No: the gate stays strictly read-only; the run keeps the answer in its own log.
- Q: Is the gate's answer shape for a session target extended? → A: Only with optional fields present for a branch target (`branch`, `promoted` false, `promotion`); the lock reference gains the value `main`; a session-target answer is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant gates its own draft-branch candidate (Priority: P1)

An assistant working on a song (over the local MCP server bound to that song, or in an autonomous run that stores every
step on a draft branch) asks the quality gate whether its candidate on a draft branch passes. The gate runs the same
checks it runs on a session candidate (structure, required roles, exact length, playable ranges, untouched locked
material against the song's main branch) and answers pass or fail with every diagnostic.

**Why this priority**: autonomous and assistant runs work only on draft branches; without this they cannot check their
own work before the person reviews it.

**Independent Test**: bind a song workspace, store an assistant candidate on a draft branch, call the gate with that
branch, and compare the answer with the gate's answer for the same score opened as a session candidate.

**Acceptance Scenarios**:

1. **Given** a bound song with a candidate on a draft branch, **When** the gate is asked about that branch, **Then** it
   answers with the same pass/fail, error and warning counts and diagnostics as for the same score as a session
   candidate, names the branch and its revision, and reports the main branch as the lock reference.
2. **Given** a draft-branch candidate that changes a locked note of main, **When** the gate runs, **Then** it fails with
   the lock diagnostic, as it does for a session candidate.
3. **Given** the gate was asked about a draft branch, **When** the song is read afterwards, **Then** main is unchanged
   (same revision) and no approval exists for the candidate.

---

### User Story 2 - Promotion to main stays with the person (Priority: P1)

Passing the gate never moves a candidate to main. The answer says that only the person can approve the candidate in the
studio, and any attempt by the assistant to write main is refused.

**Why this priority**: the owner's rule that autonomous work is promoted only by the person.

**Independent Test**: after a passing gate on a draft branch, a planted silent promotion (the assistant writing the
candidate's score to main) is refused, and main keeps its revision; export of the candidate still answers "not approved".

**Acceptance Scenarios**:

1. **Given** a passing gate on a draft branch, **When** the answer is read, **Then** it states that promotion needs the
   person's approval and that nothing was promoted.
2. **Given** a passing gate, **When** an assistant tries to write the candidate onto main, **Then** the write is refused
   with the not-permitted code and main is unchanged.
3. **Given** a passing gate, **When** the assistant asks to export the candidate, **Then** it is refused as not approved.

### Edge Cases

- The gate is asked about `main` itself: gated with main as its own lock reference (no change is possible), answer names main.
- An unknown branch: refused with the workspace's unknown-branch error; nothing changes.
- No bound song (the server has no song workspace): refused with the existing "no song" error.
- Both a branch and a session target given: refused as ambiguous (one target per call).
- Neither a branch nor a session/project pair: refused, naming the two ways to say the target.
- A read-only song workspace: the gate still runs (it is read-only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST accept a branch of the bound song as its target, as an alternative to the session/project
  (and optional candidate) target.
- **FR-002**: For a branch target the gate MUST run the same checks, with the same options (required roles, exact
  length, range check), as for a session candidate, with the song's main branch as the reference for locked material.
- **FR-003**: The answer for a branch target MUST name the branch and its revision and report the lock reference as main.
- **FR-004**: The gate MUST stay read-only for every target: no version, approval or branch is written.
- **FR-005**: The answer for a branch target MUST state that the candidate was not promoted and that only the person can
  approve it in the studio.
- **FR-006**: A write of the candidate's score onto main by the assistant MUST remain refused (planted silent promotion).
- **FR-007**: The session target MUST behave exactly as before (same answers for the same calls); a session-target answer carries no branch fields.
- **FR-008**: A call with both target kinds, or with neither, MUST be refused with a clear error naming the two forms.

### Key Entities

- **Draft branch**: a branch of the bound song holding an assistant's or run's candidate, prepared against a main revision.
- **Gate answer**: pass/fail, counts, diagnostics, revision, lock reference; for a branch also the branch name and the
  promotion statement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the same score, the gate's verdict, counts and diagnostics on a draft branch equal those for a session
  candidate (1 of 1 fixtures, plus 1 locked-note failure fixture).
- **SC-002**: 0 writes to the song workspace during any gate call (main revision and branch list unchanged).
- **SC-003**: 1 of 1 planted silent promotions refused; 1 of 1 exports of an unapproved candidate refused.
- **SC-004**: Existing gate tests pass unchanged.

## Assumptions

- The gate keeps its tool name; the new target is an additional optional argument, so existing callers are unaffected.
- The song workspace service already refuses agent writes to main and agent approvals; this feature relies on that.
- Other evaluation tools (metrics, compare) gaining branch targets is out of scope.
