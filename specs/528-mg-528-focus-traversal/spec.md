# Feature Specification: MG-528 Focus traversal

**Feature Branch**: `528-mg-528-focus-traversal`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-528 Focus traversal: Set logical tab order and visible focus across workspaces. Acceptance: QtTest focus path and no trapped keyboard."

**Dependency and divergence**: The predecessor is MG-527 (keyboard action map), which is done in this branch. The playback phase MG-512..MG-526 is pending. The lead moved MG-527..MG-529 ahead, so this feature applies to the current studio window, the only workspace today. The Studio 2.0 workspaces (MG-392+) inherit the same rules and checks. A concurrent agent owns the playback, instrument-preview and mixer files, and this feature does not change them.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults. None of them is an owner approval. There are no owner blockers.

- Q: Which F6 regions count when panels are tabbed together? → A: One region per dock area: the left stack (Tracks), the timeline, the piano roll, the right area and the bottom area. In the right and bottom areas, focus goes to the front panel of the first visible stack in creation order. The Chords dock stands alone on the right, so the right area is split into "Chords" and "right stack" when both are visible. Hidden or closed docks are skipped.
- Q: Is the region order persisted or user-editable? → A: No. The order is fixed by layout and recomputed live, because it follows where docks are. A user who moves docks gets order by dock area. Nothing is stored.
- Q: How is "no trap" demonstrated? → A: An offscreen QtTest focuses every focusable, visible and enabled control in the main window (each right-stack and bottom-stack panel raised in turn) and in the three studio dialogs, sends Tab and then Shift+Tab, and asserts that focus changed each time. It records the Tab cycle path and region order as evidence. This is automation, not user research. A Narrator walkthrough belongs to MG-540.
- Q: What about QTextEdit/QPlainTextEdit that genuinely need tab characters? → A: None in the studio needs them. All text areas switch to Tab moves focus. Ctrl+Tab is reserved (MG-527) and is not repurposed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Never get stuck (Priority: P1)

A keyboard user can always leave any control with Tab or Shift+Tab. This includes text areas, tables and the custom timeline and piano-roll canvases. No control swallows Tab, and no control makes the user press Tab through every cell of a table to get out.

**Why this priority**: A keyboard trap blocks all further work (WCAG 2.1.2; checklist A11Y-07).

**Independent Test**: Focus each focusable control in the window and in each studio dialog. Press Tab once: focus moves to a different control. Press Shift+Tab once: focus moves back to a different control.

**Acceptance Scenarios**:

1. **Given** focus in any text area (the MGL plan, a prompt, the session brief), **When** Tab is pressed, **Then** focus moves to the next control and no tab character is inserted.
2. **Given** focus in a table (tracks, chords, metrics, jobs, proposals), **When** Tab is pressed, **Then** focus leaves the table. The arrow keys still move between cells.
3. **Given** focus on the timeline or piano roll, **When** Tab or Shift+Tab is pressed, **Then** focus leaves the canvas.

---

### User Story 2 - Logical order and pane jumping (Priority: P1)

Tab order follows the visual and task order of the window: the track list, then the timeline, then the piano roll, then the chord panel, then the front panel of the right stack, then the front panel of the bottom stack. F6 and Shift+F6 (View > Next panel and View > Previous panel) jump between these regions, so the user does not have to tab through dozens of controls.

**Why this priority**: The acceptance names a tested focus path. The order is checklist A11Y-10, and F6 pane cycling is a Windows convention (S491, S495).

**Independent Test**: Record the regions visited during one full Tab cycle. Each region appears as one contiguous run, in the documented order. Press F6 repeatedly: the regions come in the same order and wrap. Shift+F6 reverses the order.

**Acceptance Scenarios**:

1. **Given** focus in the Tracks panel, **When** Tab is pressed repeatedly through a full cycle, **Then** the visited regions are, in order: Tracks, Timeline, Piano roll, Chords, the right stack's front panel and the bottom stack's front panel. Each region is visited once as a contiguous run.
2. **Given** focus anywhere, **When** F6 is pressed, **Then** focus moves to the first control of the next visible region, wrapping around at the end. Shift+F6 goes to the previous region.
3. **Given** a closed or hidden panel, **When** cycling, **Then** that region is skipped.
4. **Given** focus moves by Tab or F6, **When** it lands, **Then** no dialog opens, no workspace changes and playback does not start (A11Y-23).

---

### User Story 3 - Always see where focus is (Priority: P2)

The control with keyboard focus always shows a visible indicator. Standard controls use the style's focus frame. The custom timeline and piano roll draw their own focus outline, at least 2 px wide in the theme's highlight colour.

**Why this priority**: Visible focus is checklist A11Y-11 (WCAG 2.4.7). The custom canvases draw no focus outline today.

**Independent Test**: Render the timeline and piano roll with and without focus. The focused images differ along the border, and the outline is at least 2 px thick.

**Acceptance Scenarios**:

1. **Given** the piano roll gains focus, **When** it is painted, **Then** a highlight-colour outline at least 2 px wide surrounds it. **When** it loses focus, **Then** the outline is gone.
2. **Given** a focused control inside a scrolled panel, **When** focus lands, **Then** the focused control is at least partly visible (A11Y-12) for the controls Qt scrolls into view.

### Edge Cases

- Tabbed panels hidden behind another tab are not in the visible tab order. Users reach them with View > Panels (MG-527), which also moves focus into them.
- Disabled controls are skipped by Tab.
- Typing a literal tab character in the MGL editor is no longer possible with Tab. MGL accepts spaces for indentation, so nothing is lost. This is a documented, reversible choice.
- When focus is in a floating (undocked) panel, F6 still cycles through the main window's regions.
- Dialogs: the composition wizard, the extensions dialog and the keyboard shortcuts dialog follow the same rules (no traps). Esc closes them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every focusable, visible and enabled control in the studio window and its dialogs MUST give up focus on Tab and on Shift+Tab (0 traps).
- **FR-002**: Text areas MUST move focus on Tab instead of inserting a tab character. Tables and lists MUST leave on Tab and navigate cells with the arrow keys.
- **FR-003**: The window's Tab order MUST visit the regions in the documented order (Tracks, Timeline, Piano roll, Chords, right stack front panel, bottom stack front panel), each region as one contiguous run.
- **FR-004**: View > Next panel (F6) and View > Previous panel (Shift+F6) MUST move focus to the first control of the next or previous visible region and wrap around. These are window-scoped commands in the MG-527 action map, with access keys.
- **FR-005**: The timeline and piano roll MUST draw a focus outline at least 2 px wide in the theme highlight colour while focused, and none when unfocused.
- **FR-006**: Moving focus MUST NOT open dialogs, switch workspace or start playback.
- **FR-007**: The focus order and the region list MUST be documented in docs/round3/ux/keyboard.md, and a test MUST compare the document with the live order.

### Non-functional requirements

- **NFR-001**: No change to song data, playback or network. Code lives in the GUI layer only. The Qt-free core is untouched.
- **NFR-002**: The MG-302 inventory, the MG-309 capability map and the MG-527 key map stay consistent. F6 and Shift+F6 were reserved in MG-527 and now become bound pane commands. They must report no conflict.

### Key Entities

- **Focus region**: name, root widget, visible flag, and position in the order.
- **Focus path**: the ordered list of controls visited by Tab in one full cycle.

### Non-goals

- Keyboard editing of individual notes in the piano roll (MG-530). Accessible names (MG-529). Contrast measurement of focus indicators against the theme (MG-533). Contents of future Studio 2.0 workspaces.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 keyboard traps across all focusable controls of the window and the three studio dialogs.
- **SC-002**: The full Tab cycle visits 6 regions in the documented order, with 0 out-of-order stops between regions.
- **SC-003**: F6 reaches each of the 6 regions in at most 6 presses, and Shift+F6 traverses them in reverse.
- **SC-004**: Both custom canvases show a focus indicator at least 2 px wide when focused and none when unfocused.
- **SC-005**: 0 dialogs or playback starts are triggered by focus movement.

## Assumptions

- The current studio is the single workspace today. "Across workspaces" is satisfied by a reusable region model that the MG-392 shell will register its workspaces with.
- Within a region, the existing construction order is kept. Panel internal order is already left-to-right and top-to-bottom.
- F6 and Shift+F6 become bound commands. They stay non-assignable to other commands in the MG-527 editor because they are reserved.
