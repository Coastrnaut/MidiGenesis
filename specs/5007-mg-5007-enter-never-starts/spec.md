# Feature Specification: Enter in a window starts, allows, deletes and stops nothing

**Feature Branch**: `feat/mg-4864-judge-fixes` (ledger id MG-5007, spec folder `specs/5007-mg-5007-enter-never-starts`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5007, ruling 299. Evidence: the reading of every window of the program on 2026-12-25, and research's reading of 2026-12-26.

## Background

- In a window with fields and buttons, Enter in a field presses the preset button. If that button sends a paid request, a person who only
  wanted to finish a number has paid for it.
- MG-5007 was opened for the window of Regenerate, Vary and Revise. That window was already repaired under MG-4864 (US1.11 there). The
  reading of the other windows found one real case, Generate > Compose with a plan from an AI, and windows where nothing guarded the rule.
- These parts stood in MG-4864's specification until 2026-12-26 and moved here, so that each id has its own.

## Clarifications

### Session 2026-12-26

Autonomous run: each question is answered with the recommended option (reversible, for the lead to see).

- Q: May Enter still compose when the plan comes from the offline planner, without any AI? → A: Yes, as before; nothing is sent and nothing is paid for.
- Q: Must Enter press nothing at all in the storage window and in the keys window? → A: No. It may apply the storage budget or read the list again; it may not remove or add anything.
- Q: Is a reason in the list enough for a window that no test opens? → A: Yes, when the reason says what its preset button does. "No button is preset" is compared with the source.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Enter sends nothing (Priority: P1)

A person who presses Enter to finish a field sends nothing and starts no paid work.

**Why this priority**: money; a sent request can't be taken back.

**Independent Test**: press Enter in every field of the real window over a stand-in that counts as paid.

**Acceptance Scenarios**:

1. **Given** Generate > Compose with the plan of the connected Claude ticked and consent given for good, **When** the person presses Enter
   in any field or on OK, **Then** the window stays and 0 requests go out; **When** they press the space key on OK, **Then** the plan is requested.
2. **Given** the window before a Claude Code send, **When** the person presses Enter in any field or on Send, **Then** Claude Code isn't started.

---

### User Story 2 - Enter allows, deletes and changes nothing by surprise (Priority: P1)

**Why this priority**: a removed key or candidate can't be brought back, and an extension is foreign code.

**Independent Test**: press Enter in every field of each window and look at what is stored afterwards.

**Acceptance Scenarios**:

1. **Given** the AI page of the settings, **When** the person presses Enter in a field or on a button, **Then** no button is pressed.
2. **Given** the Extensions window, **When** the person presses Enter in the table or on a button, **Then** no extension is turned on or off.
3. **Given** the storage window with a previewed removal, **When** the person presses Enter in any field or list, **Then** no removal is
   asked for and the candidate is still there.
4. **Given** the window with the Claude keys, **When** the person presses Enter in any field or in the table, **Then** no removal is asked
   for, no key is added, and the key and its secret are still there.

---

### User Story 3 - A new window can't slip in unseen (Priority: P2)

**Why this priority**: the rule must also hold for windows that are written later.

**Independent Test**: the test's list is compared with the windows in the program's source.

**Acceptance Scenarios**:

1. **Given** a window of the program that the list doesn't name, or a row without a window, **When** the test runs, **Then** it fails and
   names both.
2. **Given** a row that says "no button is preset", **When** a button of that window is preset or answers to Enter, **Then** the test fails.

### Edge Cases

- Compose without an AI plan: Enter composes on this computer, as before.
- Enter in a field of the storage window applies the storage budget shown there. It is a warning level: it deletes nothing, and it ends a
  removal preview.
- Enter in the keys window reads the list again.
- A window that is on the list with a reason and not with a test: the reason says what its preset button does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In Generate > Compose, while the plan is to come from an AI, Enter in a field or on OK MUST start nothing, and OK MUST say in
  its tooltip and for a screen reader that the space key starts it and that Enter doesn't. Without an AI, Enter composes as before.
- **FR-002**: In the window before a Claude Code send, Enter MUST NOT send, in a field or on Send.
- **FR-003**: In the settings window, Enter in a field MUST press no button, and no button of the AI page MUST answer to Enter.
- **FR-004**: In the Extensions window no button MUST be preset, and Enter MUST turn no extension on or off.
- **FR-005**: Enter in a field, a list or a table of the storage window and of the keys window MUST ask for no removal and add no key.
- **FR-006**: The test MUST hold a list of every window of the program that waits for the person, with the test that presses Enter in it or
  the reason why Enter is harmless there. It MUST fail for a window without a row and for a row without a window.
- **FR-007**: A row whose reason is that no button is preset MUST be compared with the source of that window.
- **FR-008**: No test of this feature may reach a real provider, the real key store or the person's own folders.

### Key Entities

- **List of windows**: one row for each window of the program that waits for the person: its name, and a test or a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Enter in every field of the windows of User Stories 1 and 2 leads to 0 requests, 0 removals, 0 added keys and 0 changed extensions.
- **SC-002**: The space key or a click on the button still does what the button says, once.
- **SC-003**: 100 % of these windows are on the list.
- **SC-004**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- The window of Regenerate, Vary and Revise, and the New song with AI window, are MG-4864 (US1.11 and US1.12 there). Question boxes are its
  list of questions.
- The description field of the start page is no window of its own; MG-4864 names it.
- The keys window is tested with the same content in a window of the test, over a stand-in for the key store, since the program's own
  button opens the person's real key store.
- New words, as a default for the owner: "Press Space to start it. Enter doesn't start it." on OK in Compose.
- "Replace key" in the AI settings, which came with MG-4855, is MG-5100.
