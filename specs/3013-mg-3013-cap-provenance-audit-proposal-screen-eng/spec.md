# Feature Specification: MG-3013 Every staged change names its role; an unfinished role is shown apart from the song

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Capability provenance-audit proposal-screen (source CX002-0030). AC-1: each staged change names its source role; an incomplete role is shown apart from song complete; a planted run where this does not hold must be rejected.

## Clarifications

### Session 2026-12-22

- Q: When is an answer "cut off"? → A: When the role's final recorded outcome reports at least one truncated response; earlier truncated turns that a later turn replaced do not count.
- Q: Which stored status does a not-started role get? → A: "skipped" with reason "not started"; a budget-skipped role gets "skipped" with reason "step budget"; a cut-off role stays "done" with reason "answer cut off" (the stored status list is unchanged).
- Q: Where is the roles line shown? → A: In the composer session status (after the song line) and in the AI song flow's final status; the per-role "Staged per role" list stays.
- Q: Does the approval inbox change beyond the empty-role text? → A: No; it already has a role column. Only the empty-role wording and the accessible text change.
- Q: Is the reason text stored in words or as a code? → A: As a short code (step_budget, not_started, answer_cut_off) shown in plain words on screen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every staged change says which role made it (Priority: P1)

A person reviewing staged changes in the composer session, the approval inbox or the proposal detail can see, on every row, which role made the change. When no role was recorded (an older saved session, a change made by the person), the row says so in words instead of leaving the cell blank.

**Why this priority**: The person approves or rejects work by its source; a blank source hides who made the change.

**Independent Test**: Open a session with three staged changes from two roles and one restored change saved without a role; every row names its role, and the restored row reads "role not recorded".

**Acceptance Scenarios**:

1. **Given** a finished session with staged changes from the bass and drum roles, **When** the person views the proposals, **Then** each row names the role that staged it, in the role column and in the row's accessible text.
2. **Given** a restored change whose saved record has no role, **When** the person views it, **Then** its role cell reads "role not recorded" (never blank) and it stays approvable as before.
3. **Given** a plan or milestone in the approval inbox, **When** the person views it, **Then** its role cell names the role that made the plan, or "person" for a milestone the person set, never blank.
4. **Given** the proposal detail of a candidate, **When** it opens, **Then** its header names the role (as today) or "role not recorded".

---

### User Story 2 - A role that did not finish is shown apart from the song (Priority: P1)

When a session ends, the person sees two separate facts: the song's state (how many changes wait for a decision) and the roles' state (every role finished, or which roles did not finish and why). A role skipped by the step budget, a role whose turn never came, or a role whose answer was cut off is listed as not finished; the session is never described only as "completed" while a role is unfinished. The saved session record keeps that state, so reopening the song shows the same.

**Why this priority**: "Completed" over a skipped role makes the person believe a specialist worked on the song.

**Independent Test**: Run a planted offline session whose step budget skips one role; the status shows the song line and, apart from it, "Not finished: <role> (skipped: the step budget ran out)"; the saved record stores that role as skipped with the reason; reopening shows the same.

**Acceptance Scenarios**:

1. **Given** a session where every role ran and answered in full, **When** it ends, **Then** the roles line reads "All roles finished." and the song line gives the waiting changes.
2. **Given** a session where the step budget skipped one role, **When** it ends, **Then** the roles line names that role and the reason, apart from the song line, and the saved record stores it as "skipped" with the reason.
3. **Given** a role whose answer was cut off (a truncated response), **When** the session ends, **Then** that role is listed as not finished ("answer cut off").
4. **Given** a cancelled or failed session, **When** it ends, **Then** each role whose turn never came is listed as not finished ("not started").
5. **Given** the AI song flow's last step, **When** generation finishes, **Then** its status keeps the song line and the roles line as separate sentences.
6. **Given** a song saved before this change, **When** it is reopened, **Then** its stored session record replays unchanged (stored task states shown as stored; no reason means no reason line).

---

### Edge Cases

- A role that ran but proposed nothing is finished (it had its turn); it is not listed as unfinished.
- A role that fell back offline after a provider refusal is finished offline; the existing fallback notice stays and it is not listed as unfinished.
- A session with no roles (plan only) shows no roles line.
- A restored record with tasks but no reasons shows the stored statuses and no reasons.
- Long role lists: the roles line lists every unfinished role, in run order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every staged-change row in the composer session proposals view, the approval inbox and the proposal detail header MUST name its source role; an empty role MUST be shown as "role not recorded" (a milestone set by the person: "person").
- **FR-002**: The role MUST also be in each row's accessible text, so it is not carried by layout or colour.
- **FR-003**: A role is unfinished when it was skipped by the step budget, its turn never came (cancelled or failed session), or its final recorded outcome reports a truncated response; every other role in the session's run order is finished.
- **FR-004**: When a session ends, the status MUST give the song line (changes waiting) and, as a separate sentence, the roles line: "All roles finished." or "Not finished: <role> (<reason>), ...". It MUST NOT call the session completed without the roles line.
- **FR-005**: The saved session record MUST store an unfinished role's state ("skipped" for budget or not started; a cut-off role stays "done"; "interrupted" kept as today) and a reason code (step_budget, not_started, answer_cut_off), written only when present; a finished role stays "done" and writes no reason, so records of fully finished sessions keep their bytes.
- **FR-006**: A stored record without reasons MUST load and show as before (missing field takes the old route).
- **FR-007**: The AI song flow's final status MUST keep the song line and the roles line separate.
- **FR-008**: Planted runs (offline coordinator, no provider) MUST include: a budget-skipped role, a cut-off answer, a cancelled run, an empty-role restored proposal; a build that shows an unfinished role as done, calls the session completed without the roles line, or leaves a role cell blank MUST fail the tests.
- **FR-009**: No provider calls and no spend in tests (offline or mock only; mocks never count as real models); no change to what is sent, consent or fallback.

### Key Entities

- **Role completion**: role id, finished or not, reason (budget, not started, answer cut off).
- **Session task (stored)**: role, status, optional reason.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted runs, 0 staged-change rows have a blank role cell across the three views.
- **SC-002**: In the budget-skip planted run, the skipped role is listed as not finished in the status and stored as skipped with its reason; 0 unfinished roles are stored as done.
- **SC-003**: A record saved by a fully finished session is byte-identical before and after the change.
- **SC-004**: Each planted fault in FR-008 fails at least one named test.

## Assumptions

- Source CX002-0030 is not in the repository; this reading of the acceptance line is a reversible lead default.
- "Song complete" means the session's song outcome (changes waiting or decided), not the separate song completeness report (MG-3039), which this feature does not change.
- A fallback role is finished (it produced an offline answer); listing fallbacks as unfinished would need a ruling and is out of scope.
- No metric registry rows and nothing the CHART reads.
- GUI parts go to the studio window slot. About 3 h; proposed split 3013a (role names in rows) / 3013b (role completion and record).
