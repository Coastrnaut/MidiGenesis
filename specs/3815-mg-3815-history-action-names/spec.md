# Feature Specification: Undo and history actions have distinct names (MG-3815)

**Feature Branch**: `feat/g-workspace-4` (group branch; spec folder `specs/3815-mg-3815-history-action-names`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3815 (split from MG-2255, source CAP-0614; extends passed MG-379 and MG-386 without reopening them).
AC-1: menu and keyboard names differ; previous head restored. Test
`backlog.cap_0614.ac04_show_history_action_distinctly` [fail: planted revision history where the step is skipped].

## Background

Two actions can bring back the version before the last change: Undo, and Restore version with that version chosen. They
are not the same: Undo steps back and offers Redo; Restore version copies any earlier version forward as a new version.
The Edit menu names both, but only Undo has keys, so the keyboard reference does not list Restore version, and nothing in
the menu says how they differ.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Are Undo and Redo renamed? → A: No. The platform names are kept; Restore version gets its missing keys.
- Q: Which keys does Restore version get? → A: Ctrl+Alt+R, beside Ctrl+Alt+B (Switch branch) and Ctrl+Alt+H (Search
  history).
- Q: Does Restore version ask before it changes anything? → A: Yes, as today: choose the version, read the summary, confirm.
- Q: Where is the one-line description shown? → A: In the status bar and the tooltip of the menu entry.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tell the two actions apart (Priority: P1)

A musician who wants the earlier music back sees two entries with different names, different keys and one line each that
says what it does.

**Why this priority**: First half of the acceptance.

**Independent Test**: `backlog.cap_0614.ac04_show_history_action_distinctly`, first part.

**Acceptance Scenarios**:

1. **Given** the Edit menu, **When** the history actions are read, **Then** Undo, Redo, Restore version, Switch branch and
   Search history each have their own name, their own keys and, for Undo, Redo and Restore version, their own one-line
   description.
2. **Given** the keyboard reference, **When** it is opened, **Then** it lists Undo and Restore version as separate rows
   with different command names and different keys.

### User Story 2 - Both bring the previous version back (Priority: P1)

A musician gets the version before the last change back with either action, by keyboard.

**Why this priority**: Second half of the acceptance.

**Independent Test**: Same test, second part.

**Acceptance Scenarios**:

1. **Given** a song with two edits, **When** Undo is used by its keys, **Then** the music equals the version before the last
   edit and Redo is available.
2. **Given** the same song, **When** Restore version is used by its keys and the version before the last edit is chosen,
   **Then** the music equals that version and the version history holds one more version.
3. **Given** either action was used, **When** the version history is read, **Then** the new entry says undo or restore, and
   every earlier version is still there.

### Edge Cases

- A song that is not in a workspace: Restore version says that it needs a song workspace, as today; Undo works as today.
- The person closes the version list or answers No: nothing changes.
- The chosen version equals the current one: refused as today, nothing is added.
- Nothing to undo: Undo changes nothing, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Undo and Restore version MUST have different names in the menu, in the command palette and in the keyboard
  reference.
- **FR-002**: Restore version MUST have its own keys (Ctrl+Alt+R), used by no other command of the studio, and opening it by keys MUST
  show the same version list as the menu.
- **FR-003**: Undo, Redo and Restore version MUST each have a different one-line description that says what happens to the
  versions.
- **FR-004**: Undo, and Restore version of the version before the last change, MUST both give exactly the music of that
  version.
- **FR-005**: The version history MUST name the entry made by Undo and the entry made by Restore version differently, and
  no earlier version may be lost.
- **FR-006**: The names and keys of the existing actions MUST stay as they are.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 names and 0 key combinations are shared among the five history actions of the Edit menu.
- **SC-002**: Both actions give a version whose content is identical to the version before the last change (100%).
- **SC-003**: After either action the number of stored versions is one higher and all earlier ones are present.

## Assumptions

- The names "Undo" and "Redo" follow the platform's convention and are kept.
- The single-track undo of the piano roll has its own name and keys already and is not part of this feature.
