# Feature Specification: MG-504 Preference feedback

**Feature Branch**: `504-mg-504-preference-feedback`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-504 Preference feedback: Record pairwise choices and optional reasons, local only. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Reset preferences without deleting music; no external transfer. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-503 (candidate annotations). Builds on stored candidates (MG-363) and the
existing local preference model (MG-283, Bradley-Terry). After auditioning two alternatives of the same part, the
musician says which one they prefer (or that they have no preference) and may add a short reason ("tighter groove").
These choices are the person's own records in the song workspace on this computer. They feed the person's later
ranking (MG-506) and can be shown as a summary, but they are never sent to a provider and never part of a request
unless the person explicitly includes the reasons in a revision request (MG-505). Resetting the choices of a task stops
them being shown or used; every candidate, version, annotation and the music stay.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: What does reset cover? → A: All active choices of one task; other tasks keep theirs. A reset record is appended; nothing is deleted.
- Q: Can the same pair be compared more than once? → A: Yes; every choice counts (repeated listening may change the person's mind), and the summary counts them all.
- Q: How is "no external transfer" demonstrated? → A: The feature has no network path; tests show zero provider attempt rows after recording and resetting, and that the task's role context contains no reason text.
- Q: When is the preference estimate called sufficient? → A: The existing model's rule (at least 20 comparisons, every candidate compared at least twice, connected comparisons); below that the summary and ranking label the order provisional.
- Q: Where do reasons live and can they be multi-line? → A: In the choice record itself, one line of at most 500 bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Say which of two candidates I prefer (Priority: P1)

The musician picks candidate A and candidate B of the bass task, presses "Prefer A" (or "Prefer B", or "No preference")
and optionally types a reason. The choice is listed with time and reason.

**Why this priority**: Core scope - pairwise choices with optional reasons.

**Independent Test**: A recorded choice is listed with exactly the two candidates, the choice and the reason; refusals
(same candidate twice, candidates of different tasks, an agent actor, an over-long or multi-line reason, key-shaped
text) store nothing.

### User Story 2 - See what my choices add up to (Priority: P2)

A summary shows, per candidate, how often it was chosen, not chosen and tied, and the local preference estimate with an
honest label ("insufficient - treat any order as provisional" until enough choices exist). It says these are the
person's stated preferences, not a quality measure.

**Why this priority**: Makes the choices usable for ranking without overclaiming.

**Independent Test**: Tallies and the estimate equal an independent fit of the same choices; the label is shown.

### User Story 3 - Reset my choices without losing music (Priority: P1)

The musician presses Reset for the task, confirms, and the choices disappear from the list, the summary and the ranking.
Every candidate, version, annotation and the music are unchanged; later choices count again.

**Why this priority**: Acceptance - reset preferences without deleting music.

**Independent Test**: After reset, active choices are zero; branch heads, revision count, candidate records and music,
and annotations are identical to before; a new choice is counted.

### User Story 4 - My choices stay on this computer (Priority: P1)

Nothing about choices is ever sent: no provider request is made and the role context built for the task contains no
reason text.

**Why this priority**: Acceptance - no external transfer.

**Independent Test**: No provider attempt rows exist after recording and resetting; the task's role context contains
none of the reasons.

### Edge Cases

- No choices yet: Reset is refused ("nothing to reset"); the summary says "no data".
- Read-only workspace: lists and summary work; recording and reset refused.
- An unknown or damaged candidate: refused, nothing stored.
- A damaged stored choice: reported, not hidden.
- Reopening the song: active choices and resets are listed as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Only the person MAY record a choice between two different stored candidates of the same task: first preferred, second preferred or no preference, with an optional reason (0..500 bytes, one line, no control characters, no key-shaped text).
- **FR-002**: Each choice MUST be stored durably in the song workspace as an append-only person record with its time.
- **FR-003**: The active choices of a task (those after its latest reset) MUST be listable, also after reopening and on read-only workspaces.
- **FR-004**: A summary MUST give per candidate the counts chosen / not chosen / no preference and the local Bradley-Terry estimate of the active choices with its sufficiency and data label, and state that it is the person's stated preference, not quality.
- **FR-005**: Only the person MAY reset a task's choices; reset MUST store one reset record and MUST NOT change any song version, branch head, candidate record or music, annotation, task, decision or proposal; choices recorded later MUST count again.
- **FR-006**: The person MUST be told that reset choices stay in the song's history and in backups or exports made before.
- **FR-007**: Choices and reasons MUST NOT be sent anywhere and MUST NOT appear in any role context or provider payload built by existing features; reasons are included only when the person explicitly includes them in a revision request (MG-505).
- **FR-008**: A preference panel MUST let the person choose two candidates, record a choice with a reason, see the list and summary, and reset with confirmation, keyboard operable with spoken names.

### Non-functional Requirements

- **NFR-001**: Core part has no Qt and no network.
- **NFR-002**: Records hold no credentials, paths or raw provider text.

### Non-goals

- Rating scales or absolute scores; learning a model across songs; sharing preferences; secure erasure of reset choices (follow-up).

### Key Entities

- **Preference choice**: task, first and second candidate, choice, reason, time.
- **Preference reset**: task, number of choices retired, time.
- **Preference summary**: tallies per candidate, local estimate with label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of refusals in the validation table store nothing.
- **SC-002**: Summary tallies and estimate equal an independent fit in the fixture.
- **SC-003**: After reset: 0 active choices and 0 changes to versions, branch heads, candidates, music and annotations.
- **SC-004**: 0 provider attempts and 0 reason texts in the task's role context.
- **SC-005**: After reopening, 100% of active choices and resets are listed identically; every panel control is keyboard reachable with a spoken name.

## Assumptions

- Choices compare candidates of one task (the alternatives of one part); comparing across tasks is refused.
- The existing preference model (MG-283) is reused unchanged; its tests remain the regression proof.
- The panel is standalone (undocked) until the shell hosts it.
