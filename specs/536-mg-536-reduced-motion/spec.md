# Feature Specification: MG-536 Reduced motion

**Feature Branch**: `536-mg-536-reduced-motion`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-536 Reduced motion: Disable nonessential animations and configurable playhead following. Acceptance: No required animation for task feedback; preference persists."

**Context**: The classic studio has View > Reduce motion. It turns off menu, combo and tooltip animation and animated docks, but it is only stored by Save layout and only restored when a saved layout is restored, so it does not persist on its own. The Windows "Show animations in Windows" setting is ignored. Playhead following exists in the Studio 2.0 shell (shared playhead, used by both timelines) and in the layered piano roll (MG-428 follow controller, F key), but there is no window-level preference.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: Where does the preference live and when is it written? → A: The studio's per-user settings file (`ui/reducedMotion`, `ui/followPlayhead`), written at the moment of the change; Save layout keeps writing it too for compatibility.
- Q: Which key reaches Follow playhead? → A: View > &Follow playhead (Alt+V, F), no shortcut; the roll's own F key keeps toggling the roll's follow for that view only.
- Q: Does a running window react when Windows' animation setting changes? → A: No (non-goal); the system value is read at window start and when the person returns to following it is not offered as a separate entry, so only the first start without a preference uses it.
- Q: Should reduced motion also turn off follow? → A: No; follow is a separate choice because its paging is a jump, not an animation.
- Q: How is "no required animation" demonstrated? → A: An object scan of the classic and Studio 2.0 windows for animation objects, indeterminate busy indicators and animated images (0 expected), plus the effect flags.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Motion off, remembered (Priority: P1)

A person who is distracted or made unwell by motion has turned off "Show animations in Windows". The studio starts with reduced motion on: no animated menus, combo popups, tooltips, tool boxes or dock moves. If they set it in the studio (View > Reduce motion), the choice is kept from then on without saving a layout.

**Why this priority**: Motion that cannot be turned off is an accessibility barrier (WCAG 2.3.3 and 2.2.2 via A11Y-09, A11Y-20); the acceptance asks for persistence.

**Independent Test**: With the Windows value replaced by "animations off", a new window has reduced motion on and every animated effect off. Toggling it in the menu and opening a new window keeps the choice.

**Acceptance Scenarios**:

1. **Given** no studio preference and Windows animations off, **When** the studio opens, **Then** reduced motion is on and all 6 animated effects are off.
2. **Given** the person turns reduced motion off, **When** a new window opens, **Then** it is off, whatever Windows says.
3. **Given** reduced motion on, **When** a dock is moved, **Then** it is placed without animation.

---

### User Story 2 - Playhead following is a choice (Priority: P1)

View > Follow playhead lets the person decide whether views page along with the playhead during playback. When it is off, the timelines and the layered roll stay where the person put them; the playhead line still moves. The choice is remembered.

**Why this priority**: Automatic paging is moving content that starts by itself; the person needs to be able to stop it (WCAG 2.2.2).

**Independent Test**: Turning Follow playhead off sets the shared playhead's follow flag off and disables the layered roll's follow; a new window starts with it off.

**Acceptance Scenarios**:

1. **Given** the Studio 2.0 shell, **When** Follow playhead is turned off, **Then** the shared playhead does not follow and the layered roll's follow is off.
2. **Given** follow off, **When** a new window opens, **Then** follow is off.

---

### User Story 3 - No task needs an animation to be understood (Priority: P2)

Saving, task progress, refusals and approvals are reported as text (status bar, labels, accessible names) and never only through motion.

**Independent Test**: The window, in classic and Studio 2.0 form, contains no running animation object, no busy indicator without text and no animated image.

### Edge Cases

- Windows setting unreadable or not Windows: animations assumed allowed (reduced motion off) unless the person chose otherwise.
- Toggling the F key in the layered roll still works for that view; the window preference sets the default for every view and is applied again when changed.
- Reduce motion does not change follow: they are separate preferences (paging by follow is a jump, not an animation).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reduced motion MUST turn off all Qt widget effects (animated and faded menus, combo popups, animated and faded tooltips, tool boxes) and animated docks, and turn them back on when off.
- **FR-002**: Without a studio preference, reduced motion MUST follow the Windows "Show animations in Windows" setting.
- **FR-003**: Toggling reduced motion MUST be stored at once as a per-user preference and applied by every new window.
- **FR-004**: View > Follow playhead MUST set whether the shared playhead and every layered roll follow during playback, be stored at once and applied by every new window (default on).
- **FR-005**: No task feedback MAY depend on animation: the window MUST contain no running animation, no indeterminate busy indicator and no animated image.

### Non-functional requirements

- **NFR-001**: GUI only; no song, workspace or network change.
- **NFR-002**: Keyboard map (new action with unique access key), naming scan, studio and shell tests stay green.

### Key Entities

- **Reduce motion preference** (`ui/reducedMotion`): absent = follow Windows, true or false = person's choice.
- **Follow playhead preference** (`ui/followPlayhead`): true by default.

### Non-goals

- Reacting live to a Windows setting change while running; motion inside third-party visualizers (projectM has its own window and setting); a person's review (MG-540).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With reduced motion on, 0 of the 6 effects and dock animation remain enabled.
- **SC-002**: Both preferences survive a restart in 100 % of test runs without Save layout.
- **SC-003**: 0 animation objects or indeterminate busy indicators in the classic and Studio 2.0 windows.

## Assumptions

- The Windows animation setting is read through the documented system parameter (read only).
- Tests replace the system value; no real Windows setting is changed.
