# Feature Specification: MG-303 Task analysis

**Feature Branch**: `worktree-agent-a412c00394fbe84b7` (spec directory `303-mg-303-task-analysis`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-303 Task analysis: Map first song, edit, revise, pause/resume, recover and export journeys. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Task-flow diagrams and failure points for novice and experienced users. Preserve existing functionality and approved Round 3 decisions. Lead brief: map the journeys from the actual MG-302 inventory; task-flow diagrams (Mermaid in docs/round3/ux/task-analysis.md) with step counts and failure points for novice and experienced users; a checker verifies every step references a real inventory action/objectName."

## Clarifications

### Session 2026-11-30

These were answered autonomously with documented, reversible defaults. They are not owner approvals. No owner blocker was found.

- Q: Which inventory does the checker resolve references against: the live studio or the committed file? → A: The committed `docs/round3/ux/inventory.json`. It is drift-checked against the live studio by MG-302's `ux.inventory_drift`, so the task-analysis check needs no Qt build and runs in the Qt-free test set too. The MG-302 drift check also re-resolves the same references.
- Q: How is a step row written so that a checker can read it reliably? → A: As a Markdown table row `| N1 | action | `ref` ... | method | primary |` with step ids `N<k>` (novice), `E<k>` (experienced) and failure ids `F<k>`. References are backticked inventory ids. `primary` is `yes` or `no`.
- Q: How do diagrams map to tables? → A: Each journey has one `mermaid` flowchart. Every step and failure id appears as a node id (`N1[...]`, `E2(...)`, `F1{...}`), and no other `N`/`E`/`F`-numbered node may exist. Context nodes (crash, restart) use ids starting with `C`.
- Q: How is the "primary action" count defined for the targets? → A: The number of step rows marked `primary=yes` (commands, confirmations and choices). The experienced plan is compared with the targets, since targets describe a user who knows the product. Novice counts are reported alongside.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Six journeys mapped on the real studio (Priority: P1)

A Round 3 designer needs to know, for the six core journeys (first song, edit, revise, pause/resume, recover,
export), exactly which controls a musician uses today, in what order, and how many steps it takes. They need
this separately for a novice (menus, visible buttons, no shortcuts known) and an experienced user (shortcuts,
known panel locations). Each journey needs a flow diagram that matches its step lists.

**Why this priority**: the Round 3 targets ("first song in at most 3 primary actions", "resume in at most 2",
"restore in at most 3") need a measured baseline taken from the real product.

**Independent Test**: open the task-analysis document. Each of the six journeys has a diagram plus novice and
experienced step tables. The summary table's step counts equal the table row counts. Every step names a control
that exists in the MG-302 inventory.

**Acceptance Scenarios**:

1. **Given** the task-analysis document, **When** the checker runs, **Then** it finds exactly the six journeys, each with one diagram, one novice table and one experienced table.
2. **Given** any step row, **When** the checker resolves its control references, **Then** each one is an identifier in the committed MG-302 inventory. A step with no reference, or with an unknown reference, fails.
3. **Given** the summary table, **When** the checker counts rows, **Then** the stated novice and experienced step counts match the tables exactly.
4. **Given** a diagram, **When** the checker reads it, **Then** it contains one node per novice step, one per experienced step and one per failure point, using the numbering of the tables.

---

### User Story 2 - Failure points for novice and experienced users (Priority: P1)

The designer needs every place where a journey can fail or mislead today. For each one: where it happens
(control), what goes wrong, who is affected (novice, experienced or both), how the user recovers today, and the
Round 3 feature expected to address it.

**Why this priority**: failure points drive the error and trust language (MG-313), recovery (MG-346) and the
journey gates (MG-466, MG-553..557).

**Independent Test**: each journey lists at least one failure point. Each failure point names a control,
the affected users and a current recovery path. The checker validates references and affected-user values.

**Acceptance Scenarios**:

1. **Given** a journey, **When** checked, **Then** it has at least one failure point, and across all journeys both novices and experienced users are affected by at least one failure point each.
2. **Given** a failure point whose "who" value is not novice, experienced or both, **When** checked, **Then** the checker fails.

---

### User Story 3 - Baseline against Round 3 targets (Priority: P2)

The designer needs the measured baseline set beside the quantitative design targets in the AutoCreator: first
song at most 3 primary actions, resume at most 2, restore at most 3, active-track switch and audition/reject at
most 1. Each is marked met or not met at baseline, or not possible today.

**Independent Test**: a targets table lists each target, the baseline count and the verdict. The checker
recomputes the verdict from the step tables.

### Edge Cases

- A journey that cannot be completed in the current product (e.g. resuming an interrupted AI session after a restart) is recorded as "not possible today": its terminal node is a failure, not a success. Step counts then cover only the steps that can be performed.
- Steps that happen outside the studio (the app crashing, the user restarting it) are context, not steps; they appear as plain text in the diagram, not as counted steps.
- The inventory changes later (MG-302 drift): the checker then fails on a stale reference. This is intended, because the analysis must be updated together with the UI.
- Native OS dialogs are referenced by their inventory dialog ids.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The document MUST contain the journeys J1 first song, J2 edit, J3 revise, J4 pause/resume, J5 recover and J6 export, each with goal, preconditions, a novice plan and an experienced plan.
- **FR-002**: Each step row MUST give: step number, action in plain words, at least one inventory reference, and the input method (menu, button, shortcut, typing, dialog).
- **FR-003**: Each journey MUST have one flow diagram whose numbered nodes correspond one-to-one to the novice steps, the experienced steps and the failure points.
- **FR-004**: Each journey MUST list failure points with: id, control reference, failure description, who is affected (novice / experienced / both), current recovery, and the Round 3 feature(s) expected to address it.
- **FR-005**: A summary table MUST give per journey the novice step count, experienced step count, primary action count and failure point count; the checker MUST recompute and compare them.
- **FR-006**: A targets table MUST compare the baseline with the AutoCreator quantitative targets and state met / not met / not possible today.
- **FR-007**: A checker MUST validate FR-001..FR-006 against the committed MG-302 inventory and fail with a message naming the journey, row and reference at fault; a negative test MUST show each class of defect is caught.
- **FR-009**: The failure points MUST cover at least: loss of unsaved work, the recovery prompt's destructive "No", provider consent on the LLM-planned first song, and an offline alternative.
- **FR-010**: The feature MUST NOT change the UI, locks, revisions or network behaviour; it is documentation plus a checker.
- **FR-008**: The analysis MUST be labelled as an analyst walkthrough of the inventory (no participants, no timing measurements); it MUST NOT claim user success rates.

### Key Entities

- **Journey**: id, name, goal, preconditions, novice steps, experienced steps, failure points, diagram.
- **Step**: number, action, references (inventory ids), input method, primary flag.
- **Failure point**: id, reference, description, who, current recovery, addressed by.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6/6 journeys are mapped, each with both user levels and at least one failure point.
- **SC-002**: 100% of step and failure references resolve to inventory ids; one invented reference makes the check fail.
- **SC-003**: All step counts in the summary match the tables (0 mismatches).
- **SC-004**: Every quantitative target in AutoCreator section 7 that maps to these journeys has a baseline verdict.

## Assumptions

- Novice: knows music, has not used MidiGenesis, discovers features through menus and visible panels, uses no shortcuts. Experienced: knows the panel layout and the shortcuts listed in the inventory.
- "Primary action" means a decision or command the user must deliberately take (a command, a confirmation, a choice); typing text into a field and waiting are steps but not primary actions.
- The baseline is the main branch as inventoried by MG-302. The analysis is an analyst simulation (S303 limitation), not observed user behaviour.
- No owner blocker. The optional owner walkthrough is separate validation.

## Non-goals

- Changing the UI, timing tasks (keystroke-level modelling) or recruiting participants.
- Journeys outside the six named (e.g. extension management), except where they appear as failure points.
