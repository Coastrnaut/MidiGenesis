# Feature Specification: MG-2789 Command palette remembers recent commands, focuses what it opens, and opens real panels

**Feature Branch**: `feat/r7-g004-studio-cli`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2789 extends the passed MG-598 command palette (rule-8 addition). AC-1 the palette remembers recent commands and ranks by use (test backlog.r8_516.ac01; planted fault: palette reverted to MG-598 behaviour must fail). AC-2 the requested editor gets focus and the current song remains intact. AC-3 F1 keyboard reference and user-editable shortcuts with conflict and reserved-key refusal (delivered by MG-538/MG-527, prove with named tests). AC-4/AC-5 catalogue size assertions cannot detect inability to open the actual panels: open every available panel entry and check it is visible."

## Clarifications

### Session 2026-12-21

- Q: Is the history kept separately per shell (studio2, classic) or shared? → A: Shared, one history per user; an id the current shell does not list is ignored (recommended default, autonomous run).
- Q: Which entry kinds are recorded in the history? → A: Every entry kind that actually runs from the palette (commands, panels and settings), recorded by entry id (recommended default).
- Q: How does the panel-opening test decide that a panel "really opened"? → A: The opened panel's widget (its dock, the current tab page of its tab widget, the Review hub view, or the placed widget of its class) is visible after the route returns; an entry whose route returns false or whose widget is hidden is a named failure (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recent and frequent commands come first (Priority: P1)

A person who often uses the same few commands opens the palette (Ctrl+K) and sees the commands they ran most recently at the top before typing anything; when they type a query that matches several entries equally well, the one they use most is listed first.

**Why this priority**: This is the one ask (AC-1) the passed MG-598 palette does not meet at all: it stores nothing and ranks only by text match.

**Independent Test**: Run a command through the palette twice and another once, close and reopen the palette (and a new window with the same settings): the empty-query list starts with the most recently run entry; a tied query lists the more used entry first. Planted fault: with the history ignored, the test fails.

**Acceptance Scenarios**:

1. **Given** a fresh settings store, **When** the palette opens with an empty query, **Then** the order equals the MG-598 order (available first, then menu order).
2. **Given** the person ran entry A, then entry B, through the palette, **When** the palette opens again with an empty query, **Then** B is listed first and A second, before every entry never run.
3. **Given** two entries that score the same for a query and one was run three times, **When** the query is typed, **Then** the more used entry is listed first; an entry with a better text score still comes before a more used one with a worse score, and available entries still come before unavailable ones.
4. **Given** the person opens the palette and presses Escape, **When** the settings store is read, **Then** it is unchanged (nothing is stored unless an entry actually runs).
5. **Given** the stored history value is corrupt, **When** the palette opens, **Then** it behaves as with no history and does not fail.

---

### User Story 2 - The opened panel gets focus and the song is untouched (Priority: P1)

A keyboard-only person opens a panel ("Open panel: Track mixer", "Approvals") from the palette and can start using it at once with the keyboard, without the song changing.

**Why this priority**: AC-2; today the palette returns focus to where the person was, so the panel opened has to be reached again by hand.

**Independent Test**: Open a dock panel and a Review hub panel from the palette; the focused widget lies inside the opened panel, and the song content and revision are byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** the editor has focus, **When** "Open panel: Track mixer" runs from the palette, **Then** the keyboard focus is inside the Track mixer panel.
2. **Given** a song is open, **When** any panel is opened from the palette, **Then** the song's content and revision are unchanged.
3. **Given** a command entry (not a panel) runs, **When** the palette closes, **Then** focus returns as in MG-598 (the command decides where focus goes).

---

### User Story 3 - Every listed panel really opens (Priority: P2)

Every "Open panel" entry the palette lists as available opens a visible panel in both shells (studio2 and classic), so a catalogue count can no longer hide a panel that cannot be opened (AC-4, AC-5).

**Independent Test**: For each shell, open each available panel entry through the default route and check that the panel (its dock, tab or widget) is visible afterwards; the test names every panel that failed.

**Acceptance Scenarios**:

1. **Given** each shell, **When** every available "Open panel" entry runs through the default route, **Then** each opened panel is visible and the list of failures is empty.

---

### User Story 4 - Keyboard reference and editable shortcuts (Priority: P3)

F1 opens the keyboard reference, and the person can change shortcuts, with conflicting and reserved keys refused (AC-3). This was delivered by MG-538 and MG-527; this feature names the tests that prove it.

**Acceptance Scenarios**:

1. **Given** the window, **When** F1 is pressed, **Then** the keyboard reference lists the live map (existing test_shortcut_help cases).
2. **Given** the shortcut editor, **When** a reserved or conflicting key is assigned, **Then** it is refused and the map is unchanged (existing test_keyboard_action_map assignClearResetAndRefusals).

### Edge Cases

- An entry in the history that no longer exists (command removed, other shell) is ignored for ranking and never shown.
- The recent list is capped (10 entries); older entries drop off the recent list but keep their use count.
- Use counts are capped at 9999 per id and at most 200 ids are counted (the lowest count drops first, ties by id), so the stored value stays small and ranking stays stable.
- An unavailable entry is never run and so is never recorded.
- A panel that has no focusable child: focus goes to the panel itself; nothing fails.
- A route that reports failure (nothing opened, or the command could not run): nothing is recorded and focus returns to where it was, as in MG-598.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The palette MUST keep a per-user history of the entries it ran (commands, panels and settings, by entry id, one history shared by both shells): an ordered recent list (most recent first, at most 10 ids) and a use count per id. Ids the current shell does not list are ignored.
- **FR-002**: With an empty query the palette MUST order entries: available before unavailable; then recent entries in recent order; then by use count descending; then menu order.
- **FR-003**: With a non-empty query the palette MUST order matches: available before unavailable; then text score descending; then use count descending; then menu order. Use counts never lift an entry above a better text score.
- **FR-004**: The history MUST be recorded and stored only when an entry actually runs from the palette, that is when its command, panel route or settings route reports success (opening, typing, moving the selection, Escape, refusing an unavailable entry or a failed route store nothing).
- **FR-005**: The history MUST be stored as one text value in the studio's per-user settings under the palette group; an unreadable or corrupt value (unknown version prefix, malformed field, a count that is not a positive number, or an id with characters outside letters, digits and `_:/.-`) MUST be treated as an empty history.
- **FR-006**: After a panel entry opens its panel, keyboard focus MUST move into the opened panel; command and settings entries keep the MG-598 focus behaviour.
- **FR-007**: Opening a panel from the palette MUST NOT change the song's content or revision.
- **FR-008**: A test MUST open every available "Open panel" entry through the default route in both shells and fail naming each panel whose route returns false or whose panel widget (dock, current tab page, Review hub view or placed widget of its class) is not visible afterwards.
- **FR-009**: AC-3 MUST be proven by named tests over the existing keyboard reference and shortcut editor (no behaviour change): `backlog.r8_516.ac03_f1_reference_lists_live_map` (test_shortcut_help rowsMatchLiveMap) and `backlog.r8_516.ac03_shortcut_refusals` (test_keyboard_action_map assignClearResetAndRefusals); the F1 binding of the keyboard reference is asserted in `backlog.r8_516.ac02_panel_focus_song_intact`.
- **FR-010**: Nothing is sent over the network; no new dialog, window or action is added.

### Key Entities

- **Palette history**: recent ids (ordered, capped) and use counts (per id, capped); one encoded text value per user. It holds entry ids only, never song content, stays in the local settings file and is never sent.

### Traceability

| Ledger ask | Requirements | Success criteria | Test |
|------------|--------------|------------------|------|
| AC-1 recent and ranked by use | FR-001..FR-005 | SC-001, SC-002 | backlog.r8_516.ac01, backlog.r8_516.ac01_core |
| AC-2 focus, song intact | FR-006, FR-007 | SC-003 | backlog.r8_516.ac02_panel_focus_song_intact |
| AC-3 F1 reference, editable shortcuts | FR-009 | SC-005 | backlog.r8_516.ac03_* |
| AC-4, AC-5 panels really open | FR-008 | SC-004 | backlog.r8_516.ac04_every_panel_entry_opens |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After running an entry from the palette, reopening the palette shows that entry first with an empty query in 100% of runs (test backlog.r8_516.ac01).
- **SC-002**: The planted fault "history ignored" makes backlog.r8_516.ac01 fail.
- **SC-003**: In 100% of palette panel openings tested, the focused widget is inside the opened panel and the song is byte-identical.
- **SC-004**: 100% of available "Open panel" entries in both shells open a visible panel.
- **SC-005**: Existing palette tests (test_command_palette, test_palette_catalogue, shell palette core checks) stay green; no golden changes.

## Assumptions

- The cap of 10 recent ids and a use-count cap of 9999 are reasonable defaults.
- "Requested editor" means the panel or editor the person chose in the palette.
- History is per user in the studio's existing settings file (the same store as the keyboard overrides), so tests with a temporary settings file stay isolated.
- AC-3 needs no new code; MG-538 and MG-527 delivered it.
