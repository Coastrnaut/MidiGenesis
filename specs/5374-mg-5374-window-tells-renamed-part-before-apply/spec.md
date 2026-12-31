# Feature Specification: The studio says before a plan is applied that a renamed part gets new notes

**Feature Branch**: `feat/mg-5371-5375`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5374: the notes that an engine plays depend on the name of the part. A person who renames a part in a plan and applies the plan in the studio gets new notes for it, and nothing says so before. The command
line warns (MG-4160, MG-5373). The MGL window and the workbench are to say it too, before the song changes, by the same rule. Taken out of MG-4160.

## Clarifications

### Session 2026-12-30

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: The workbench loads a plan with one button and has no preview. Where does the line stand? → A: Under the plan field, as soon as the text is there. A second question before loading would make every load slower.
- Q: Is the line shown for a plan that belongs to another song altogether? → A: Yes. The rule goes by names only, and the line is true then too: all those parts are new.
- Q: Does the line also stay in the message after Apply? → A: No. It is about the decision before; the preview keeps it until the next preview.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The preview of the MGL window names the renamed parts (Priority: P1)

A musician changes DRUMS to BEATS in the plan and presses Dry run. The preview says that the notes of BEATS are drawn again, so the musician can go back before the song changes.

**Why this priority**: this is where most plans are changed, and the preview is made to show what Apply will do.

**Independent Test**: press Dry run for a plan with one renamed part; read the preview; the song and the plan are as before.

**Acceptance Scenarios**:

1. **Given** a song with DRUMS, **When** Dry run is pressed for a plan that has BEATS instead, **Then** the preview has one line with both names that says that the notes of BEATS are drawn again.
2. **Given** that preview, **When** nothing else is done, **Then** the song, its versions and the plan text are unchanged, and Apply is possible as before.
3. **Given** two renamed parts, **When** Dry run is pressed, **Then** the one line names all four names.

---

### User Story 2 - The workbench names them before the plan is loaded (Priority: P1)

A musician pastes a plan into the workbench. Load plan replaces the song at once, so the line stands under the plan text before the button is pressed.

**Why this priority**: the workbench has no preview of a loaded plan; without the line the new notes come as a surprise.

**Independent Test**: put a plan with one renamed part into the field; read the line; the song is as before.

**Acceptance Scenarios**:

1. **Given** a song with DRUMS, **When** a plan with BEATS instead is put into the field, **Then** the same line as in the MGL window is shown before Load plan is pressed.
2. **Given** two renamed parts, **When** the plan is put into the field, **Then** the one line names all four names.
3. **Given** the line, **When** the text is changed back, emptied or loaded, **Then** the line goes away.

---

### User Story 3 - No false alarm (Priority: P1)

A musician adds, removes or moves parts. The other parts keep their notes and no line says otherwise.

**Why this priority**: a warning about parts that didn't change makes a person distrust the true one.

**Independent Test**: preview plans with a part added in front, one removed and two in another order.

**Acceptance Scenarios**:

1. **Given** a song with parts A and B, **When** a plan with X, A, B, or with A only, or with B, A is previewed or put into the workbench, **Then** there is no such line.

### Edge Cases

- One part removed and another one added: the names can't tell this from a rename, so the line says "renamed or replaced" (as in MG-5373).
- A plan with errors: the line is shown when the plan can be read, because the names are known; what the errors block stays blocked. A text that can't be read as a plan gives no line.
- An empty song has no names that could be missing: no line.
- Long or strange names from an imported file are shown as plain text, never as formatting.
- The song changes in another window: the line is made anew with the next preview, and in the workbench about 300 ms later.
- A line that is shown never asks a question and never blocks: the person decides by pressing the button or not.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview of the MGL window MUST have the line when the plan has a part name that the song lacks and the song has a part name that the plan lacks, and only then.
- **FR-002**: The workbench MUST show the same line under the same condition for the text in its plan field, before Load plan is pressed, and MUST take it away when the condition ends.
- **FR-003**: The line MUST name every missing name in the order of the song and every new name in the order of the plan, and MUST say that the engine notes of the new ones are drawn again.
- **FR-004**: Both windows MUST use the rule of MG-5373, which exists once.
- **FR-005**: The line MUST be available to assistive technology as text and MUST NOT depend on colour.
- **FR-006**: Showing the line MUST NOT change the song, its versions, the plan or what the buttons allow.

### Key Entities

- **Renamed or replaced parts**: as in MG-5373; the names that the song has and the plan lacks, and the names that the plan has and the song lacks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One and two renamed parts give exactly one line in each window, with every old and new name, before the song changes.
- **SC-002**: Adding in front, removing and moving parts give 0 such lines in each window.
- **SC-003**: The line is found as text by assistive technology in both windows.
- **SC-004**: After the line is shown, the song's version, its notes and the plan text are the same as before.

## Assumptions

- The studio has no choice of the stable mode (`--seed-keys position`), so the line doesn't name it.
- The proposals of the workbench change no part names, so their comparison needs no such line.
- Other places that show a plan (the plan card, the start screen) aren't part of this feature.
- No provider and no network are concerned.
