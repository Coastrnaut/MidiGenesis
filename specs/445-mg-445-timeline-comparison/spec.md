# Feature Specification: MG-445 Timeline comparison

**Feature Branch**: `445-mg-445-timeline-comparison`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-445 Timeline comparison: Side-by-side or overlay versions with synchronized scroll. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Clear before/after and no accidental branch mutation. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-444. The versions compared are stored song versions: branch heads
(main, drafts, alternatives such as MG-442 template branches) and earlier versions in the main branch history of the
song workspace. They are only read. The comparison view holds its own read-only copies; it never becomes the open
song, never commits, and never creates, moves or changes a branch, version or checkpoint. Without a workspace the open
song can be compared with its last saved file.

## Clarifications

### Session 2026-11-30

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which versions are offered? → A: Every non-archived branch head (by name) followed by the newest 50 versions of the main branch (by version id with sequence and reason); defaults: before = main, after = the most recently created other branch (or main's previous version).
- Q: What does "synchronized" mean exactly? → A: Both views use the same zoom and the same scroll position in ticks after every change on either view; the follow/playhead behaviour of each view is unchanged.
- Q: In which cell is a note counted? → A: Tracks and notes are matched by stable id; an added or changed note counts in the "after" version's section containing its onset, a removed note in the "after" section that contains its old onset bar (bars beyond the after version are a trailing range).
- Q: What does legacy mode compare? → A: The last saved file of the open song (before) against the open song (after); without a saved file comparison is unavailable.
- Q: Can the person edit in the comparison? → A: No. The views are read-only copies; editing happens in the studio on the open song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Side by side, scrolled together (Priority: P1)

The musician picks a "before" version and an "after" version (for example main and a template alternative) and sees
the two arrangement timelines one above the other, each clearly labelled "Before: <version>" and "After: <version>".
Scrolling or zooming either timeline moves the other to exactly the same bars.

**Why this priority**: Juxtaposed versions on one shared time axis make structural differences visible.

**Independent Test**: After any scroll or zoom on either view, both views show the same tick range; labels name the
chosen versions.

**Acceptance Scenarios**:

1. **Given** two versions, **When** compared side by side, **Then** the upper view is labelled "Before: ..." and the lower "After: ..." with the version names and tokens.
2. **Given** the after view is scrolled or zoomed (keyboard, wheel or scroll bar), **Then** the before view shows the same tick range, and vice versa.

---

### User Story 2 - Overlay and a list of differences (Priority: P1)

In overlay mode only the "after" timeline is shown, with a difference strip over the same bars that marks, per track
and section, notes added (+), removed (-) and changed (~) relative to "before", using symbols and patterns, not colour
alone. In both modes a text list states the differences: per track counts, sections added/removed/moved/resized,
chords, key, tempo and metre changes, or "the two versions are identical".

**Why this priority**: Superposed and explicitly encoded differences make "what changed" unambiguous.

**Independent Test**: For known version pairs the list and the strip cells equal hand-computed differences; identical
versions say so.

**Acceptance Scenarios**:

1. **Given** an after version that moves a section and changes 3 notes, **Then** the list names the move with bar ranges and the 3 changed notes in that track and section.
2. **Given** identical versions, **Then** the list says the versions are identical and the strip is empty.

---

### User Story 3 - Comparing never changes anything (Priority: P1)

Comparing, switching mode, scrolling and zooming never change the open song, its undo history, any branch head,
version or checkpoint.

**Why this priority**: Acceptance - no accidental branch mutation.

**Independent Test**: Record every branch head, the version count and the latest checkpoint and the open song before;
compare, toggle and scroll; all are identical afterwards.

**Acceptance Scenarios**:

1. **Given** a workspace with main and an alternative branch, **When** they are compared and scrolled in both modes, **Then** every branch head, the version list and the open song are unchanged.

### Edge Cases

- Unknown or unreadable version reference: refused with a message; previous comparison kept.
- Versions of different lengths: the shared view extends to the longer one.
- Different metres or tempos: each timeline draws its own bars; the shared axis is ticks; the list reports the difference.
- Tracks only in one version: listed as "only before (removed)" or "only after (added)".
- Without a workspace and without a saved file: comparison is unavailable and says why.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to choose before and after from the stored versions (branch heads and main history; legacy: the last saved file and the open song).
- **FR-002**: Side-by-side mode MUST show both timelines labelled "Before:" and "After:" with version name and token.
- **FR-003**: Scroll and zoom MUST stay synchronized in both directions (same tick range after every change).
- **FR-004**: Overlay mode MUST show the after timeline plus a difference strip aligned to it, with +/-/~ symbols and counts.
- **FR-005**: A text list MUST state all differences (tracks by stable id, notes by stable id, sections, chords, key, tempo, metre) or that the versions are identical.
- **FR-006**: Comparison MUST read versions without writing and MUST NOT change the open song, its history, or any branch, version or checkpoint.
- **FR-007**: Controls MUST be keyboard reachable with accessible names; the views' accessible descriptions name before/after.
- **FR-008**: No network access.

### Key Entities

- **Version reference**: branch name or version id, display label, token, song.
- **Comparison**: per-track counts, per-cell counts, section changes, harmony/tempo/metre flags.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested scroll/zoom steps on either view, both views show the same tick range.
- **SC-002**: 100% of tested differences equal hand-computed values; identical versions report identical.
- **SC-003**: In 100% of tested sessions, branch heads, version count, latest checkpoint and the open song are unchanged.

## Assumptions

- The panel is undocked until the studio shell hosts it; capability-map rows record it.
- Merging or restoring from the comparison is out of scope (history/version features own those actions).
