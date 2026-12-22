# Feature Specification: MG-2983 Provider run record: effective route per role, fallback reported, repair turns counted

**Feature Branch**: `feat/r7-g008-privacy` (spec directory `2983-mg-2983-cap-provider-privacy-run-record-pcps`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2983 (new capability provider-privacy: run-record). AC-1: effective route and config shown
per role; offline fallback reported (CX007-0259). AC-2: repair turn gets reason, path and message; outcomes counted
separately (codex-wave-009:6). Oracle for each: pass when it holds; a planted run where it does not must be rejected."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which roles get a row, and in what order? → A: The coordinator's run order, limited to the session's roles (an empty list
  means the default session roles), plus the review step that always runs; the same rule as the MG-2826 work record.
- Q: How does the record know which per-task override applies to a role? → A: The caller passes the task id each role ran
  under (none means no task override applies); the record never guesses a task.
- Q: What is a repair turn's input, and how are the outcomes decided? → A: The caller passes each role's answer attempts in
  order (accepted, or rejected with reason code, path and message). Every attempt after the first is a repair turn and carries
  the reason, path and message of the rejection before it. Outcome by the last attempt: one attempt accepted = first answer
  accepted; more than one, last accepted = repaired and accepted; more than one, last rejected = repair rejected again; one
  attempt, rejected = not repaired.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The run record shows, for every role, where its work was routed and with what settings (Priority: P1)

A person or researcher reads the record of an AI run. For each role of the session it must show the route that was really in
effect (offline, or a named provider profile), where that choice came from (the default, the role's own choice, or a per-task
override), and the settings of that route (provider kind, the server origin, the model and the label). When a role's part was
written by the offline engine instead, because its provider answer was unusable, the record says so with the reason, and one
announcement line per fallback is in the record.

**Why this priority**: without the effective route, a reader cannot tell whether a role used the provider the person chose,
and an offline part can pass as a model's part.

**Independent Test**: a synthetic routing table (a default, one role choice, one task override, one offline-only role) and
synthetic role outcomes (one fallback): every role row has the expected route, source and settings; the fallback role is
reported with its code and announced once.

**Acceptance Scenarios**:

1. **Given** a default route to profile A and a role choice of profile B for one role, **When** the record is built, **Then**
   that role shows profile B with source `role`, and every other role shows profile A with source `default`, each with kind,
   origin, model and label of its profile.
2. **Given** a task override for a role, **When** the record is built for that task, **Then** the role shows the override with
   source `task`.
3. **Given** a role whose contract says it never consults a provider, **When** the record is built, **Then** it shows
   `offline` whatever the table says.
4. **Given** a route to a profile that is not in the registry, **When** the record is built, **Then** the role shows the
   profile id with `missing` settings and the problem is named; nothing is substituted.
5. **Given** one role outcome that fell back to offline with reason `truncated`, **When** the record is built, **Then** that role
   row says `fallback` true with code `truncated`, the record has one announcement line `offline fallback (announced): role
   <role>: <code>`, and the fallback count is 1.

### User Story 2 - Each repair turn is recorded with its reason, path and message, and outcomes are counted apart (Priority: P1)

When a model's answer is rejected and the model is asked again (a repair turn), the record must keep, for each repair turn,
the reason code of the rejection, the place in the answer that was wrong (a JSON path, `/` for the whole answer) and the
message. The record counts the outcomes apart: answers accepted on the first try, answers accepted after a repair, repairs
rejected again, and rejections that were never repaired.

**Why this priority**: a run that needed three repairs and one that needed none look the same today; repaired answers must
not be counted as first-try answers.

**Independent Test**: synthetic repair turns for four roles (one per outcome): every turn has reason, path and message; the
four counts are 1 each; a turn with a missing path is refused and named.

**Acceptance Scenarios**:

1. **Given** a role whose first answer was accepted, **When** the record is built, **Then** the first-try count includes it and
   it has no repair turn.
2. **Given** a role whose first answer was rejected (reason `plan.bad_json`, path `/`) and whose repaired answer was accepted,
   **When** the record is built, **Then** the repair turn is kept with reason, path and message and the role counts as repaired
   and accepted.
3. **Given** a role whose repaired answer was rejected again, and one whose rejection was never repaired (the call failed or the
   attempts ran out), **When** the record is built, **Then** each is counted in its own count.
4. **Given** a rejected attempt without a reason, a path or a message (so the repair turn after it would not get them),
   **When** the record is built, **Then** the record lists a problem naming the role, the attempt and the missing field, and
   that role is not counted.

### Edge Cases

- Roles are listed in run order; a role outcome for a role outside the run order is listed as unknown and changes no row.
- A role with no outcome has `fallback` false and no announcement.
- Messages are shortened to at most 200 bytes and never carry prompt or answer text beyond what the caller passes.
- The record carries no key, token or credential: only profile ids, kinds, origins, model ids and labels (already secret-checked
  by the profile rules).
- A role with more than one repair turn counts once, by the outcome of its last turn.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every role of the session, in run order, the record MUST show the effective route (`offline` or the profile
  id), the route source (`default`, `role`, `task`) and the route settings (kind, origin, model, label); offline-only roles MUST
  show `offline`.
- **FR-002**: A route to a profile missing from the registry MUST show settings `missing` and add a problem; no other profile is
  shown in its place.
- **FR-003**: Each role row MUST say whether its part fell back to offline, with the fallback reason code (`fallback` when none
  was recorded); the record MUST have one announcement line per fallback and the fallback count.
- **FR-004**: Each repair turn (every answer attempt after a role's first) MUST carry the role, the attempt number, and the
  reason code, JSON path and message of the rejection before it; a rejected attempt missing any of the three MUST be refused
  with a problem naming the role, the attempt and the field, and its role is not counted.
- **FR-005**: The record MUST count separately: first answer accepted, repaired and accepted, repair rejected again, not
  repaired; a role counts once, by the outcome of its last turn.
- **FR-006**: Building the record MUST not change the plan request, its repair prompt or any existing record.
- **FR-007**: CTest `backlog.mg2983.ac01` (routes and fallback) and `backlog.mg2983.ac02` (repair turns) MUST use synthetic
  fixtures only and each MUST reject a planted record: ac01 a record that shows the default route for a role that had its own
  choice and hides the fallback; ac02 a record that counts a repaired answer as a first-try answer.

### Key Entities

- **Role route row**: role, stage, route (offline or profile id), source, kind, origin, model, label, fallback, fallback code.
- **Answer attempt**: role, attempt number, accepted, and for a rejection its reason code, path and message.
- **Repair turn**: role, attempt (2 or more), the reason code, path and message it was given, outcome (`accepted` or `rejected`).
- **Provider run record**: role rows, announcements, fallback count, repair turns, the four outcome counts, problems.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the routing fixture, 100% of role rows show the expected route, source and settings, and the one fallback is
  announced exactly once.
- **SC-002**: In the repair fixture, each of the four outcome counts is exactly 1, and the turn with a missing path is refused.
- **SC-003**: Both planted records are rejected by the independent checks (2 of 2); 0 provider calls are made.

## Assumptions

- The record is a Qt-free value built from the routing table, the profile registry, the session's roles, the role outcomes
  and the repair turns the caller collected; writing it into a command's output is a later id.
- Synthetic fixtures are not evidence of any real run.
