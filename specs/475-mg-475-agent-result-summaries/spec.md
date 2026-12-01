# Feature Specification: MG-475 Agent result summaries

**Feature Branch**: `475-mg-475-agent-result-summaries`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-475 Agent result summaries: Summarize accepted/rejected/withdrawn outputs and reason. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Preserve full structured artifacts; plain text summary accurate. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-474. Every output of a specialist in a durable song session is already
stored: candidates (MG-363) with the person's decisions (MG-367..369), stale labels (MG-364), rebases and recorded
conflicts (MG-365), results that changed nothing or were refused at validation (MG-362 task.result), cancelled tasks
(MG-357/371) and summaries supplied with results (MG-455). This feature adds one plain-text summary per session of what
each specialist produced and what became of it - accepted, rejected, withdrawn or still waiting - with the recorded
reason. The summary is derived from the stored records only, links each line to the full stored artifact (which stays
unchanged and loadable), writes nothing and never presents a result's own summary as the model's reasoning.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which outcome wins when several records apply to one output? → A: The person's newest patch decision first (accepted / rejected / revision requested); without one: superseded by a rebase, then a recorded conflict, then a stale label, then a cancelled task; otherwise waiting. Every other applicable record is mentioned after the reason (for example "also labelled stale").
- Q: What exactly is the "reason" of a withdrawn output? → A: The stored text of its cause: "superseded by <successor record> on version <id>", the conflict reasons ("write Bass@5"), the stale reasons ("notes Bass@1") with the causing version, or the task's cancellation transition reason. Nothing is paraphrased or generated.
- Q: How is "preserve full structured artifacts" demonstrated? → A: Each candidate line carries the record hash, candidate version, draft branch and patch hash; the test loads every referenced record after summarizing (all hashes verified) and compares store record and event counts before and after (unchanged).
- Q: Does the summary include results that produced no candidate? → A: Yes, per task: summarized ("no musical change") and quarantined ("refused at validation" with issue codes), from task.result records.
- Q: Where may a result's own summary appear? → A: Only quoted under "Summary supplied with the result" with the MG-455 disclaimer, after the outcome line; it never replaces the recorded reason.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What happened to each output (Priority: P1)

The musician reads, per specialist, every output with its outcome: accepted (with the approved version and the
person's reason), rejected (with the reason), withdrawn (superseded by a rebased successor, labelled stale, overlapping
a later change, or its task cancelled - with that cause), still waiting for a decision, or refused at validation / no
musical change.

**Why this priority**: Core scope - summarize accepted/rejected/withdrawn outputs and reason.

**Independent Test**: For a fixture session with one approved, one rejected, one superseded, one stale, one pending
candidate and a quarantined result, each summary line has the outcome and reason equal to the stored records (oracle);
counts per outcome are exact.

### User Story 2 - The full artifact stays one step away (Priority: P1)

Every summary line names the stored artifact (candidate record, its version and draft branch, patch) and that artifact
can still be loaded and verified exactly as stored; summarizing changes nothing.

**Why this priority**: Acceptance - preserve full structured artifacts.

**Independent Test**: For every candidate line the referenced record loads with all hashes verified; the number of
stored records and events is unchanged by building the summary.

### User Story 3 - Accurate, honest plain text (Priority: P1)

The plain-text summary states only what the records say: counts, outcomes, reasons, provider labels (mock, native or
provider profile) and, where recorded, the result's own summary under its heading and disclaimer. It never invents a
reason, never calls a result's summary the model's reasoning and keeps unknown values unknown.

**Why this priority**: Acceptance - plain text summary accurate.

**Independent Test**: The text equals a field-by-field oracle for the fixture; outputs without a recorded reason say
"no reason recorded"; no reasoning or listening claims appear.

### Edge Cases

- No outputs yet: "No outputs were recorded for this session."
- An output that is both stale and later rejected: the person's decision wins (rejected), the stale label is mentioned.
- A rebased successor that is approved: the original is withdrawn (superseded by that successor), the successor accepted.
- Damaged records: reported as notes; the rest summarized.
- Read-only workspace: the summary works.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The summary MUST list every stored candidate of the session's tasks with role, task, provider label, outcome and reason, grouped by role in role order of first appearance.
- **FR-002**: Outcome precedence MUST be: the person's newest patch decision (approve -> accepted with version; reject -> rejected; revise -> revision requested), else superseded by rebase (withdrawn), else recorded conflict (withdrawn), else stale label (withdrawn), else task cancelled (withdrawn), else waiting.
- **FR-003**: The reason MUST be the recorded text for that outcome: decision rationale, "superseded by <successor>", conflict reasons, stale reasons, cancellation reason; "no reason recorded" when empty.
- **FR-004**: Result outcomes without a candidate (summarized: no musical change; quarantined: refused at validation with issue codes) MUST be listed per task.
- **FR-005**: Every candidate line MUST reference its record, candidate version, draft branch and patch; the referenced artifact MUST remain loadable and verified.
- **FR-006**: The plain text MUST include per-outcome counts and the lines above; a recorded result summary MAY be quoted only under "Summary supplied with the result" with its disclaimer.
- **FR-007**: Damaged records MUST be reported as notes.
- **FR-008**: A panel MUST show the counts, a table of outputs (role, task, outcome as a word, reason) and the full text, keyboard reachable with spoken names.

### Non-functional Requirements

- **NFR-001**: Building the summary stores nothing and contacts no provider; the core part has no Qt and no network.
- **NFR-002**: A session with 64 tasks and 64 candidates is summarized in under 2 seconds on the reference host (Release).

### Non-goals

- Deleting or archiving outputs (retention is separate), statistics across sessions, audio audition.

### Key Entities

- **Output summary line**: record, task key, role, provider label, mock flag, outcome, reason, version and branch, patch, recorded summary.
- **Result outcome line**: task key, role, outcome (summarized / quarantined), issue codes.
- **Session summary**: counts per outcome, lines grouped by role, notes, text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture outputs have outcome and reason equal to the records; counts are exact.
- **SC-002**: 100% of referenced artifacts load and verify after summarizing; 0 records are created.
- **SC-003**: 0 invented reasons ("no reason recorded" where none exists) and 0 reasoning claims.

## Assumptions

- "Withdrawn" covers outputs taken out of consideration without a decision of the person: superseded, conflict, stale or task cancelled.
- Role order is the order of first appearance in the session's queue.
- The panel is standalone; the Studio 2.0 shell hosts it later.
