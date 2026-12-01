# Feature Specification: MG-534 DPI scaling

**Feature Branch**: `534-mg-534-dpi-scaling`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-534 DPI scaling: Test 100/125/150/200% native Windows scaling and font changes. Acceptance: No clipped critical controls; coordinate hit tests correct."

**Dependency and divergence**: Depends on MG-533. The layered piano roll (`src/pianoroll`, `src/gui/pianoroll*`) is
edited concurrently by the MG-530 agent and is not edited here; its hit tests are covered by that module's own tests.
This feature tests the studio window, the legacy piano roll and timeline editors, the piano keyboard strip and the
arrangement timeline view. Scale and font are per-user display settings; nothing touches the song.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker; real
monitors are owner-pending by design.

- Q: How is each display scale produced in an automated run? → A: One test executable registered four times in CTest, each with the toolkit scale factor set in its environment (1, 1.25, 1.5, 2) on the offscreen platform; each run asserts that its device pixel ratio equals the requested scale, so a run that silently ignored the setting fails.
- Q: Which window size is used? → A: 1280x800 logical pixels at every scale (a 1920x1200 laptop at 150%); at 200% this is 2560x1600 device pixels.
- Q: What exactly is "clipped"? → A: A visible control narrower or lower than its own minimum size hint, or a non-wrapping, non-eliding text label narrower than the width of its text in its current font; each finding names the scale, font factor, control path and both sizes.
- Q: Which panels are checked? → A: The default layout's visible panels, with every tabbed panel raised in turn (as MG-529), plus the menu bar and the status bar; floating and closed panels are not part of the default layout.
- Q: What happens to findings in the concurrent piano-roll files? → A: They are reported for the MG-530 owner in an explicit exclusion list that must keep matching the finding; none expected because the layered roll is not docked in the default layout.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Everything fits at every display scale (Priority: P1)

A musician on a laptop at 150% or a 4K display at 200% opens the studio: every button, field, list and label of the
default layout shows its whole text, nothing is cut off, and the same holds when the system text is made larger.

**Why this priority**: Clipped controls hide commands and labels (WCAG 1.4.4/1.4.10 as design targets; Windows
guidance on DPI and text scaling).

**Independent Test**: Start the studio at 100, 125, 150 and 200% scale, and at the larger text setting, and check each
visible control of the default layout against the space its content needs.

**Acceptance Scenarios**:

1. **Given** 200% scale, **When** the studio opens at its default size, **Then** no critical control is smaller than its content needs.
2. **Given** a 150% larger application font, **When** the studio opens, **Then** the same holds.

---

### User Story 2 - Clicks land where the user sees things (Priority: P1)

At every scale, clicking a note, a piano key, a section marker or a track lane acts on exactly the item drawn under
the pointer, and what is drawn appears at the position the hit test expects.

**Independent Test**: At each scale, click the centre of a drawn note, key, marker and lane and check the selected
item; render the widget and check the pixel under the item's position shows the item's colour.

### Edge Cases

- Fractional scales (125%, 150%) round pixel edges; hit tests use logical coordinates and must not drift by a whole item.
- Elided labels (deliberately shortened with "...") are not clipping; they keep their full text as a tooltip or spoken name.
- Controls hidden behind tabs are checked after their tab is raised (as MG-529 does).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST be checked at 100%, 125%, 150% and 200% display scale, each in its own run, and at a 1.5x application font at 100% and 200%.
- **FR-002**: Critical controls (every visible button, check box, combo box, line edit, spin box, label with text, tab, the menu bar and the status bar's transport status) of the default layout MUST NOT be smaller than their minimum content size in either dimension, and text labels that do not wrap or elide MUST fit their text.
- **FR-003**: Click hit tests on the legacy piano roll, the piano keyboard strip, the arrangement timeline markers and lanes MUST select the item drawn at the clicked logical point at every scale.
- **FR-004**: Rendered output MUST place each tested item at its hit-test position: the pixel at the item's centre (scaled by the device pixel ratio) shows the item's colour.
- **FR-005**: Any clipping found MUST be fixed in the owning (editable) file or recorded with its owner if the file belongs to the concurrent piano-roll work.
- **FR-006**: The scales, font sizes and results MUST be recorded; real monitors and Windows display settings stay owner-pending.

### Non-functional requirements

- **NFR-001**: No song change; no network; the piano-roll module is not edited.
- **NFR-002**: Runs on the offscreen platform with the toolkit's scale factor; no physical monitor needed.

### Key Entities

- **Clip finding**: scale, font factor, widget path, actual size, needed size.
- **Hit probe**: scale, surface, item, logical point, selected item, pixel colour.

### Non-goals

- Resizable text controls inside the studio (MG-535). Per-monitor DPI change while running (owner-pending, needs two monitors).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 clipped critical controls at 4 scales and 2 font sizes.
- **SC-002**: 100% of hit probes select the drawn item at every scale.
- **SC-003**: 100% of rendered probes show the item's colour at its scaled position.

## Assumptions

- The toolkit's scale factor on the offscreen platform reproduces the logical-to-device mapping of Windows scaling for layout and hit testing; real monitor rendering and font hinting remain owner-pending.
- The studio's default window size is used (1280x800 logical) at every scale, as a laptop at 150% shows about 1280x800 logical pixels.
