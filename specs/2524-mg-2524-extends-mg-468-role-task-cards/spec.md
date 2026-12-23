# Feature Specification: MG-2524 Extends MG-468 Role task cards

**Feature Branch**: `feat/spec-ahead-7` (spec folder `specs/2524-mg-2524-extends-mg-468-role-task-cards`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2524 Extends MG-468 Role task cards (rule-8 addition to the passed MG-468). AC-1: show an unreadable task result row on the task cards. Test backlog.r8_251.ac01. AC-2: group the tasks of the task screen by section. Test backlog.r8_251.ac02. Each test fails on a planted fault that reverts the MG-468 behaviour to its passed state."

**Dependency**: MG-468 (pass): role task cards built only from stored records. No unpassed predecessor. This feature only reads stored records; it never assigns, starts, retries, approves or sends anything.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Which read failures become an unreadable-result row rather than failing the load? → A: Any failure to list or read one task's stored candidates (the candidate-store and store-read errors for that task). Failures reading the session record or the attempts of the session still fail the whole load, as in MG-468.
- Q: What is "the task screen" that groups tasks? → A: The Qt-free task card set's grouped view and its text output, which the studio's task cards panel and the CLI show; drawing the headings in the studio widget is the proposed split.
- Q: Where do section labels and bar ranges come from? → A: From the song's main-head sections at the time the view is built; a task's stored region (label and bars) is matched by its start bar.
- Q: Is "done" a stored state? → A: Yes: a task counts as done when its stored state is succeeded; no new state is added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One unreadable result does not hide every card (Priority: P1)

A person opens the task cards of a session. One task's stored result cannot be read (its candidate record is damaged or its version is missing). Today the whole card set fails to load, so the person sees no cards at all. With this feature, every other card shows as before, and the affected card shows a result row that says the result is unreadable, with the reason code and the record it could not read. Nothing is repaired, guessed or rewritten.

**Why this priority**: AC-1 of the ledger; one damaged record must not hide the state of every other task.

**Independent Test**: A session with three tasks; the second task's stored candidate is planted as unreadable. The card set loads with three cards; cards 1 and 3 are byte-identical to the cards built when the damage is absent; card 2 shows an "unreadable result" row naming the reason code and the candidate record hash; the store is byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** one task with an unreadable candidate, **When** the cards are built, **Then** every other card is unchanged and the affected card shows one unreadable-result row with its reason code.
2. **Given** a task with two candidates of which the newest is unreadable, **When** the card is built, **Then** the older readable result is listed, the unreadable one is listed as unreadable, and the "last result" is marked unreadable (it never silently falls back to the older one).
3. **Given** the session record itself cannot be read, **When** the cards are built, **Then** the whole load fails with the existing error, as today (only per-task results degrade to rows).

---

### User Story 2 - Tasks grouped by song section on the task screen (Priority: P2)

On the task screen, the person sees the tasks grouped under the song section their region names (for example "Verse 1", "Chorus"), in song order, with a "Whole song" group for tasks that cover the whole song. Within a group, tasks keep the session queue order. Each group heading shows its task count and how many tasks are done.

**Why this priority**: AC-2 of the ledger; a long session is hard to read as one flat list.

**Independent Test**: A session with five tasks: two on "Verse 1", one on "Chorus", one on the whole song, one on a region whose label is not a section of the song. The grouped view lists "Whole song", "Verse 1", "Chorus" in song order and an "Other regions" group last; each group holds its tasks in queue order with the right counts; the flat card list is unchanged.

**Acceptance Scenarios**:

1. **Given** tasks on several sections, **When** the screen groups them, **Then** groups follow song section order and tasks keep queue order within each group.
2. **Given** a task whose region label names no section of the song, **When** grouped, **Then** it is listed under "Other regions", never dropped.
3. **Given** a session with no tasks, **When** grouped, **Then** the view says "No tasks in this session" and has no groups.

### Edge Cases

- Two sections share one label (for example two "Chorus" sections): tasks are grouped by the section the region's bars fall in, and the headings carry their bar ranges to tell them apart.
- A task's region spans two sections: it is listed under the section where the region starts.
- Every task result of the session is unreadable: every card still loads with its unreadable row.
- A mock provider result that is unreadable: the card's provider and model line still comes from the task's stored attempt records (so a mock stays labelled a mock there); the unreadable row itself claims no model and no mock flag, and never supplies a model name.
- A stored session written before this feature reads and groups with no stored change (grouping is computed when shown, never stored).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Building the task cards MUST NOT fail as a whole when one task's stored candidates cannot be listed or read (see Clarifications for which failures); the error MUST stay limited to that task's card.
- **FR-002**: A card whose result cannot be read MUST show an unreadable-result row with the reason code and the record identity it could not read, and its last result MUST be marked unreadable.
- **FR-003**: Cards of tasks whose records read correctly MUST be byte-identical to the cards MG-468 builds.
- **FR-004**: A failure to read the session itself MUST still fail the whole load with the existing errors.
- **FR-005**: Building cards and the grouped view MUST write nothing to the store.
- **FR-006**: The task screen MUST offer a grouped view: groups in song order ("Whole song" first, then sections by start bar, then "Other regions"), tasks in queue order within each group, each group with its task count and done count.
- **FR-007**: A task MUST be grouped by the section in which its region starts; labels shared by several sections MUST be told apart by bar range.
- **FR-008**: Grouping MUST be computed from the stored session and the song's sections when shown; nothing new is stored, and stored sessions replay unchanged.
- **FR-009**: Tests MUST use stored fixtures and mock records only, with no provider call and no spend; a mock record is never labelled a real model.

### Key Entities

- **Unreadable result row**: task, record identity (candidate record hash or version id), reason code, plain text.
- **Task group**: heading (section label and bar range, "Whole song" or "Other regions"), ordered task list, task count, done count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With one planted unreadable result among N tasks, all N cards load and N-1 are byte-identical to the undamaged build (checked for N = 3).
- **SC-002**: The grouped view places 100% of the fixture tasks in exactly one group, in the specified order.
- **SC-003**: The store is byte-identical before and after building cards and groups.
- **SC-004**: Each acceptance test fails on its planted fault: the whole card load fails on one unreadable result (AC-1); the screen lists tasks flat, ungrouped (AC-2).

## Assumptions

- The grouped view is added to the Qt-free task screen data (the text and data the studio shows); the studio panel change itself is a split for the studio window slot (see Notes).
- "Done" means the task's stored state is succeeded.
- No metric registry rows and no change to what the CHART reads.

## Notes

- Proposed split: the studio widget that draws the grouped headings (src/gui/role_task_cards_panel.cpp) goes to the studio window slot as MG-2524 part 2. This id covers the Qt-free card set and grouped view data plus their text output.
- Estimated about 2-3 hours for this part.
