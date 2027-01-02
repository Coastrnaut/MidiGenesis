# Feature Specification: MG-2585 Panel help and empty states, second pass (extends MG-599)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-599 (source R8-312; units CX015-0105, RR07-0011, NA-0827, NA-0828, NA-0834). AC-1: empty section vs empty song; a help view with home, Panels group and keys, where Escape returns focus; composer Session tab guidance. AC-2: the empty-state registry assigns Jobs "Never" explicitly, and guidance is proven by what the person sees, not by the rule's presence. AC-3: a rendered empty library with zero rows shows the reason and action.

## Clarifications

### Session 2026-12-22

- Q: Is a new help key added? → A: No. The help view opens from the panel's help button, which is already reachable with Tab; no menu or shortcut changes.
- Q: What does "home" show? → A: The catalogue item's "current" text (for example "Shown on the Edit page (professional level)") when present, otherwise the home type in words (Studio page, shown where needed, Settings: <place>, Panels tab, command palette).
- Q: How is the section named in the empty-section text? → A: By its label, else "Section N" (1-based position).
- Q: What counts as a session existing for the Session tab? → A: The song's composer session service has a live session or a restored saved session.
- Q: What kind of window is the help view? → A: A small non-modal popup next to the help button, one at a time, closed by Escape or by clicking elsewhere; focus returns on Escape.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An empty section is not called an empty song (Priority: P1)

A person whose song has notes selects a section that has none in the Section inspector. The panel says the section is empty and that other sections have notes, not that the song has no notes. When the whole song is empty, the panel says so, as today.

**Why this priority**: "The song has no notes yet" over a song full of notes is wrong and sends the person to Compose for the whole song.

**Independent Test**: Open a song with notes in sections A and B and none in C; select C in the Section inspector: the empty state reads that section C has no notes and other sections do; select A: no empty state; clear the song: the empty-song text returns.

**Acceptance Scenarios**:

1. **Given** a song with notes outside the selected section, **When** the section-scoped panel shows that section, **Then** its empty state names the section and says other sections have notes.
2. **Given** a song with no notes and no chords, **When** the panel shows, **Then** its empty state reads "The song has no notes yet." with the Compose action, as today.
3. **Given** a selected section with notes, **When** the panel shows, **Then** no empty state is shown.

---

### User Story 2 - A help view that says where the panel lives and how to reach it (Priority: P1)

A person presses a panel's help button (reached with the mouse or with Tab) and sees the panel's name, its help, where it lives (its page or settings place), its Panels tab group and its keyboard path. Escape closes the view and puts focus back where it was.

**Why this priority**: Help that only repeats the header line does not tell a keyboard user how to come back to the panel.

**Independent Test**: Focus a control in the Tracks panel, open its help, read the five fields, press Escape: the view closes and focus is back on that control.

**Acceptance Scenarios**:

1. **Given** a catalogued panel, **When** its help opens, **Then** it shows name, help, home, Panels group and keys from the catalogue, each labelled in words; a missing field reads "not listed".
2. **Given** an open help view, **When** the person presses Escape, **Then** it closes and focus returns to the widget that had it before (the help button when the view was opened with it).
3. **Given** a tabbed panel with a tab shown, **When** help opens, **Then** it shows the tab's fields after the panel's.
4. **Given** the help view, **When** it is read by a screen reader, **Then** it has an accessible name and its text is readable without colour.

---

### User Story 3 - The composer Session tab guides a first session (Priority: P2)

A person opens the composer Session tab in a song where no session has run. The tab says no session has run yet and how to start one (from a brief or from the MGL plan in this tab). Once a session exists (live or restored), the guidance goes away.

**Why this priority**: The tab is an editor that is never "empty", but a first-time person sees controls with no explanation.

**Independent Test**: Open a new song, open the Session tab: the guidance shows; start an offline session from a plan: it clears; reopen a song with a saved session: no guidance.

**Acceptance Scenarios**:

1. **Given** a song with no live or saved session, **When** the Session tab shows, **Then** the guidance reason is shown with no extra action button (the start controls are in the tab).
2. **Given** a running, finished or restored session, **When** the tab shows, **Then** no guidance is shown.

---

### User Story 4 - Proof by what is shown: Jobs and the empty library (Priority: P2)

The Jobs panel's rule is explicitly "never empty" (a status list) and shows no empty state with zero jobs. The Library panel, opened with zero stored songs, shows the reason ("No songs are stored on this computer yet.") and the New song action in the rendered panel.

**Why this priority**: The existing all-panels test checks that each panel has a rule, not what the person sees.

**Independent Test**: In a studio with an empty library folder, show Library: the rendered table has 0 rows, the empty state is shown with the reason and a working New song button; show Jobs with no jobs: no empty state, and the rule's reason is the status-list reason.

**Acceptance Scenarios**:

1. **Given** zero stored songs, **When** the Library panel shows, **Then** its table has 0 rows and its header shows the reason and the New song action, and pressing the action runs New song.
2. **Given** zero jobs, **When** the Jobs panel shows, **Then** no empty state is shown and its registry entry is "Never" with the status-list reason.

### Edge Cases

- A song with chords but no notes counts as not empty (the existing rule); a section with chords but no notes is treated the same way: not empty.
- No section selected in the Section inspector: the song rule applies.
- A section index past the end (song shortened): the song rule applies.
- Help for an id missing from the catalogue: the view shows the header text and "not listed" for the other fields.
- Opening help twice: one view at a time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Section-scoped panels (the Section inspector) MUST tell an empty section apart from an empty song: a song with content outside the selected section and none inside it gives "Section <name> has no notes yet; other sections do." (<name> is the section label, else "Section N"); an empty song gives the existing empty-song state.
- **FR-002**: The panel help view (a non-modal popup beside the help button) MUST show name, help, home (the item's current placement text, else its home type in words), Panels group and keys from the catalogue (tab fields after panel fields), with "not listed" for a missing field, and MUST have an accessible name.
- **FR-003**: Escape MUST close the help view and return focus to the widget that had focus when it opened; only one view is open at a time.
- **FR-004**: The composer Session tab MUST show the first-session guidance when the song's composer session service has no live and no restored session, with no action button, and clear it when a session exists.
- **FR-005**: The Jobs panel's registry entry MUST stay "Never" with the status-list reason, and a test MUST check that zero jobs shows no empty state.
- **FR-006**: A test MUST check the rendered Library panel with zero stored songs: 0 rows, the reason and the New song action shown, and the action runs New song.
- **FR-007**: Existing empty states, help headers, saved layouts and songs MUST stay unchanged apart from the cases above; stored songs replay unchanged.
- **FR-008**: Planted cases MUST show each check can fail: an empty section reported as an empty song, a help view missing a field, Escape leaving focus in the closed view, guidance shown after a session exists, an empty library rendered without the action.
- **FR-009**: No menu or shortcut is added (the help button is reached with Tab), so keyboard.md and the menu letters are unchanged. No provider calls in tests.

### Key Entities

- **Empty-state rule**: catalogue id, kind (never, no workspace, no notes, no section notes, no library songs, no session), reason when never.
- **Help view fields**: name, help, home, Panels group, keys (panel then tab).

## Success Criteria *(mandatory)*

- **SC-001**: In the three-section fixture, the empty section shows the section text in 1 of 1 cases and the empty-song text in 0 cases.
- **SC-002**: For every catalogued panel, the help view shows 5 labelled fields; Escape returns focus in 100% of tested panels (Tracks, Library, Composer with a tab).
- **SC-003**: The Session tab shows guidance in the no-session case and in 0 of the 3 session cases (running, finished, restored).
- **SC-004**: The rendered empty Library has 0 rows and shows the reason and action; Jobs with 0 jobs shows no empty state.
- **SC-005**: Each planted case in FR-008 fails a named test. (Decision 494, 2026-12-31: outside money, keys, consent, privacy
  and lost work an ordinary test is enough, so the planted cases are not run.)

## Assumptions

- "Home" is shown as the catalogue's home type and target in words (for example "Studio page: Edit", "Settings: Providers"), from the existing catalogue fields; no catalogue text changes.
- A section without a label reads "Section 4 has no notes yet; other sections do."; the Home text is shown without the feature ids that the catalogue keeps in it.
- The empty-section rule applies to the Section inspector only (the one section-scoped panel with an empty rule today); Punch joins (MG-3030) can adopt it later.
- AC-2 and AC-3 are already implemented (r8_covered); this feature adds the tests that prove them by what is shown.
- No metric registry rows and nothing the CHART reads.
- GUI parts go to the studio window slot. About 3.5 h; proposed split 2585a (US1, US3, US4) / 2585b (US2 help view).
