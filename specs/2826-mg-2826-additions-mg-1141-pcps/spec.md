# Feature Specification: role run summary, requested and optional work, paired output limits (MG-2826)

**Feature Branch**: `feat/g-album-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2826, rule-8 additions to the passed MG-1141 (a truncated role answer never falls back silently). AC-1: a mock
provider that truncates the bass role yields a summary saying "bass: truncated, fallback used" and all_roles_model_written=false (the
summary names the role, the reason, the fallback marker and the false aggregate). AC-2: requested-versus-optional work classification and a
record of the optional stages skipped. AC-3: a paired comparison of two role limits on identical edit requests, joined with the realized MIDI
note changes. AC-4: before/after note join for decisions in a loudness-matched listening presentation.

Terms:

- **Role step**: one role of an AI session (for example the bass specialist) answering once or falling back to its offline part.
- **Short role name**: the role id without the `_specialist` ending (`bass_specialist` is shown as `bass`).
- **Requested work**: the roles the session lists. **Optional work**: the roles the session could run but did not list.
- **Output limit**: the most output a session may use; each role's answer is bounded by what is left.
- **Realized note changes**: notes added and removed between the song before the session and after its approved proposals, per track.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which roles count as "optional"? → A: The runnable roles the session did not list; the always-run review step is requested in every
  session.
- Q: What are "identical edit requests" in the paired comparison? → A: The same song, seed and role list, identified by one request hash per
  arm given by the caller; the arms may differ only in the session output limit.
- Q: Which notes count as changed? → A: A note is the same when its track, pitch, start, length and velocity match; notes are compared as
  multisets per track (added = only after, removed = only before).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The summary says which role fell back and why (Priority: P1)

A musician runs an AI song. The bass role's answer is cut at the output limit, so the bass part comes from the offline generator. The run's
summary says "bass: truncated, fallback used" and that not every role was model-written.

**Independent Test**: a scripted mock cuts the bass role's answer; the summary lines and the aggregate are read.

**Acceptance Scenarios**:

1. **Given** a mock that cuts the bass role's first answer, **When** the session runs, **Then** the summary has the line
   `bass: truncated, fallback used` and the aggregate `all_roles_model_written=false`.
2. **Given** another fallback reason (for example a refusal), **Then** the line names that reason: `<role>: <reason>, fallback used`.
3. **Given** a role that answered, **Then** its line says `<role>: model-written` for a real model and `<role>: mock` for a mock (mocks never
   count as model-written).
4. **Given** the developer tool's AI song run, **Then** its result carries the same lines and aggregate.

---

### User Story 2 - The run records requested and optional work (Priority: P2)

A researcher reads a run record and sees which roles the session asked for, which roles were optional and which optional stages were
skipped, so a missing role is never mistaken for a failure.

**Independent Test**: run a session with a role list; read the work record.

**Acceptance Scenarios**:

1. **Given** a session listing some roles, **Then** every runnable role is classed `requested` (listed) or `optional` (not listed), with
   whether it ran.
2. **Given** an optional role that did not run, **Then** it is in the list of optional stages skipped.
3. **Given** a requested role that did not run (for example the step limit was reached), **Then** it is in the list of requested roles not run.

---

### User Story 3 - Two output limits compared on the same edit (Priority: P2)

A researcher runs the same edit request twice, once with a small and once with a large output limit, and sees for each limit which roles
were truncated and how many notes the approved result changed.

**Independent Test**: two sessions on the same song, seed and roles, with two limits; the comparison joins truncation and note changes.

**Acceptance Scenarios**:

1. **Given** two runs of the same request with different limits, **Then** the comparison shows each limit, its truncated and fallback roles,
   and its realized notes added and removed per track.
2. **Given** two runs of different requests, or with the same limit, **Then** the comparison is refused with a reason.
3. **Given** the small limit, **Then** the roles cut at that limit appear as truncated for that arm only.

### Edge Cases

- No role step at all (offline session): the summary has no lines and the aggregate is false.
- A role with two outcomes in one step: both lines are shown, in run order.
- A role name without `_specialist`: shown as is.
- The comparison of two identical results: zero notes added and removed in both arms.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each role outcome MUST give one summary line: `<short role>: model-written` (real model, no fallback), `<short role>: mock`
  (mock, no fallback), `<short role>: offline` (offline by design, no fallback), or `<short role>: <reason>, fallback used` with the
  fallback's reason code (`truncated` for an answer cut at the output limit).
- **FR-002**: The run summary MUST hold the lines in run order, the aggregate all_roles_model_written as given by the run, and one text line
  joining them with `; ` and ending with `all_roles_model_written=<true|false>`.
- **FR-003**: The developer tool's AI song run MUST add the run summary to its result next to the MG-1141 fields; every earlier field stays.
- **FR-004**: The work record MUST class every runnable role as `requested` or `optional`, say whether it ran, and list the optional roles
  skipped and the requested roles not run.
- **FR-005**: The paired comparison MUST take two arms (output limit, request hash, outcomes, the song after) and the song before, and give
  per arm the limit, the truncated roles, the fallback roles, and the notes added and removed per track and in total.
- **FR-006**: The comparison MUST be refused when the two request hashes differ or the two limits are equal.
- **FR-007**: Nothing is sent to any provider: only scripted mocks are used, and every mock result is labelled mock.
- **FR-008**: Existing role outcomes, fallback events and MG-1141 results stay byte-identical.

### Out of scope

- AC-4 (a loudness-matched listening presentation with a before/after note join for each decision): it needs rendered audio and a person
  listening; it is left for a later id.

## Success Criteria *(mandatory)*

- **SC-001**: With the bass role cut by the mock, the summary contains exactly one line `bass: truncated, fallback used` and ends with
  `all_roles_model_written=false`.
- **SC-002**: 100% of runnable roles appear in the work record with a class; optional skipped plus optional run equals the optional count.
- **SC-003**: The paired comparison's note counts equal an independent count of the two songs in 100% of the checked cases.
- **SC-004**: A planted pair with different requests or equal limits is refused every time.
- **SC-005**: The MG-1141 checks pass unchanged.

## Assumptions

- The aggregate rule (which outcomes count as model-written) stays the MG-1141/MG-3475 rule; the summary reports it, it does not change it.
- The developer tool's AI song keeps its default role list; the bass case is shown by the core session check, which lists the AI song roles.
