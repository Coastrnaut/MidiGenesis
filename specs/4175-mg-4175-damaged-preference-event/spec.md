# Feature Specification: One damaged preference entry does not block a task's preferences for good (MG-4175)

**Feature Branch**: `fix/recheck-rest-1`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4175 (re-check of MG-504): reading a task's choices stops for the whole task at one damaged entry, also one
an earlier reset retired; reset reads them first and is refused too, so the person can never use or reset that task's
choices again. Dependencies: MG-504 (preference feedback), MG-2546 (section choices).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Do the other readers of the choices (ranking, revision requests, listening import, comparison journey) report damaged entries themselves? → A: No. They get the readable choices and keep their output form; the summary and the panel name the damaged entries (FR-002, FR-003).
- Q: Does the summary text change for a task without damaged entries? → A: No. The damaged sentence is added only when at least one entry was left out (SC-005).
- Q: Where in the panel is a damaged entry named? → A: As its own line at the end of the choice list, so it is read together with the choices; it is never counted as a choice.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The other choices still count (Priority: P1)

A person compares the takes of a task and records choices in the preference panel. One stored choice is damaged (for
example a record a newer or broken build wrote, which this build cannot read). The panel still lists the readable
choices, the summary counts them, and a line names the damaged entry and says it is left out.

**Why this priority**: today the whole list and summary fail for that task, and the person's earlier choices are lost to
every reader (summary, ranking, revision requests) until the entry is gone, which never happens in an append-only store.

**Independent Test**: in the preference panel, offscreen, with two readable choices and one damaged entry of the same
task, the list shows the two choices and one line naming the damaged entry, and the summary counts 2 choices.

**Acceptance Scenarios**:

1. **Given** a task with two readable choices and one damaged entry, **When** the person opens the task in the panel,
   **Then** both choices are listed, a line names the damaged entry by its record id and says it is left out, and the
   summary counts 2 choices.
2. **Given** the same task, **When** the person records a new choice, **Then** it is saved and listed, and the summary
   counts 3.
3. **Given** a damaged entry of another task, **When** the person opens this task, **Then** nothing about it is shown.

---

### User Story 2 - Reset always works (Priority: P1)

The person resets the task's choices. The reset is accepted even when the only entries are damaged, and it retires the
damaged entries with the readable ones: afterwards neither is listed nor named.

**Why this priority**: reset is the person's way out of old choices; today a damaged entry refuses it for good.

**Independent Test**: in the panel, with one readable and one damaged entry, the confirmed reset says it retired one
choice and one damaged entry; the list is empty afterwards. With only a damaged entry the reset is accepted too.

**Acceptance Scenarios**:

1. **Given** one readable choice and one damaged entry, **When** the person confirms the reset, **Then** the status says
   one choice and one damaged entry are no longer used, and the list and summary are empty.
2. **Given** only a damaged entry, **When** the person confirms the reset, **Then** it is accepted (not "nothing to
   reset") and the damaged entry is no longer named.
3. **Given** a damaged entry that an earlier reset already retired, **When** the person opens the task, **Then** the
   choices recorded after that reset are listed and nothing damaged is named.
4. **Given** neither readable nor damaged entries after the last reset, **When** the person resets, **Then** it is
   refused as today ("there are no choices to reset").

---

### User Story 3 - Nothing is deleted (Priority: P2)

Leaving out and retiring a damaged entry never removes it: the song's history keeps every entry, and the reset only adds
one record.

**Independent Test**: the number of stored entries before and after reading and resetting differs by exactly the one
reset record, and the damaged entry is still in the store.

**Acceptance Scenarios**:

1. **Given** a task with a damaged entry, **When** the panel lists it and the person resets, **Then** the store has
   exactly one more entry (the reset) and the damaged entry is unchanged.

### Edge Cases

- A damaged entry is one whose content cannot be read as a choice of this build: not readable data, not a record, a
  different format label, or an unknown choice value. Each is named the same way, by its record id. The reason is
  kept beside it for the program; the panel and the summary do not show it. A record with a known choice that does not
  name both takes still counts as readable, as today: it is listed, and the summary leaves it out.
- When the store itself cannot be read, reading fails as today (nothing is left out silently).
- Several damaged entries are each named; the line gives their number and record ids.
- Section choices (MG-2546) behave the same: a damaged entry is never counted for any section, and a reset retires it.
- The reset record of a task with damaged entries says how many it retired; resets written before keep their form.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading a task's choices MUST leave out each damaged entry after the task's latest reset and keep every
  readable one, in order.
- **FR-002**: Every reader of the choices (the list, the summary, section choices, ranking and revision requests) MUST
  get the readable choices; the summary MUST say how many damaged entries were left out and name their record ids, and
  only when at least one was left out.
- **FR-003**: The preference panel MUST show one line at the end of the choice list naming the damaged entries left
  out (number and record ids); the line is not a choice. Without damaged entries the list is as today.
- **FR-004**: A reset MUST be accepted when the task has readable or damaged entries after its latest reset, and it
  MUST retire both; afterwards neither is listed, counted or named.
- **FR-005**: A reset MUST say how many choices and how many damaged entries it retired; the reset record gains the
  damaged count only when it is above 0, so other resets are written as today.
- **FR-006**: A damaged entry before the latest reset MUST be neither named nor counted.
- **FR-007**: Nothing MUST be deleted or rewritten in the store: reading adds nothing, and a reset adds exactly one
  record.
- **FR-008**: A failure to read the store MUST still fail the read and the reset with its own error.

### Key Entities

- **Choice**: one recorded comparison of two takes of a task by the person (MG-504), optionally for one section.
- **Damaged entry**: a stored choice record of the task that this build cannot read as a choice; it has a record id and
  a reason.
- **Reset**: a record that retires all earlier choices of the task; it gains the number of damaged entries it retired.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With one damaged entry among three, the panel lists 2 choices, names 1 damaged entry, and the summary
  counts 2 choices (today: 0 listed and an error).
- **SC-002**: A reset with damaged entries is accepted in 100% of cases, including a task whose only entry is damaged.
- **SC-003**: The store holds the same entries before and after, plus exactly 1 reset record per reset.
- **SC-004**: The test of SC-001 fails when the present reading (stop at the first damaged entry) is planted back: the
  panel then lists no choice and the reset is refused.
- **SC-005**: Tasks without damaged entries give the same lists, summaries and reset records as today (0 differences
  in the existing checks).

## Assumptions

- The store is append-only; a damaged entry can come from a newer build, a failed write or a hand edit. Repairing it
  is out of scope.
- MG-504's rule that a damaged choice is reported, not hidden, stays: it is now reported by name while the other choices
  count, instead of by an error that hides them all.
- The record id is the person-facing name of an entry (it is what the song's history shows).
- Choices stay local; nothing in this feature sends anything anywhere.
- Out of scope: the bounded event window of the scan (a separate finding of the MG-4169 kind), which this feature does
  not change.
