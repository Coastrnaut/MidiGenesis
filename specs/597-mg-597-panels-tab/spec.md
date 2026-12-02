# Feature Specification: Panels tab (MG-597)

**Feature Branch**: `597-mg-597-panels-tab`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "Owner request 2026-12-01: a second top-level tab beside the Studio tab where every panel is anchored, grouped by task, each with its name, purpose and when it is needed; one click or one shortcut switches between the Studio and Panels tabs, and a panel opened there stays in place. Acceptance: every catalogued panel has an anchored home in the Panels tab; switching keeps song, selection and transport; keyboard switch shortcut; tested."

Owner decisions of 2026-12-02 apply: opening a panel in the Panels tab moves it there (one place, state kept) and it
goes back when opened from its page; switching is Ctrl+Tab plus a visible tab bar; F6 region jumps stay. Design source:
docs/round4/ux/information-architecture.md section 2.3 and the catalogue's Panels groups. Builds on MG-596 (pages).

## Clarifications

### Session 2026-12-02

Answered autonomously with documented, reversible defaults (no owner blocker).

- Q: Does returning to the Studio tab put an open panel back on its page? → A: No. Owner decision: it stays in the
  Panels tab until opened from its page, another panel is opened there, or the layout is reset; its dock shows "Show
  here" meanwhile.
- Q: What happens to the Studio docks while the Panels tab is shown? → A: They are hidden and remembered; returning shows
  exactly the same set (and the moved panel's dock keeps its placeholder).
- Q: Does Ctrl+Tab ever reach a focused tab widget's own tab switching? → A: No; Ctrl+Tab is the window's Studio/Panels
  switch everywhere (owner decision); the tabs inside a panel are changed with Left/Right on their focused tab row (the usability task harness steps them that way).
- Q: Is the open panel restored after a restart? → A: No. On start the Panels tab is empty and the Studio tab is in front;
  a panel moves only by a person's choice. Nothing about the Panels tab is stored.
- Q: How does a page key or a page-side show command behave from the Panels tab? → A: It switches to the Studio tab first
  (page keys) or returns the panel and switches (show commands).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find any panel in one place (Priority: P1)

A person who does not know where a panel lives switches to the Panels tab and sees every panel of the studio in eight
task groups (Create and AI composer, Edit, Arrange and sound, Review and compare, AI roles, AI setup and cost, Song,
files and history, Status and tasks), each with its name and a one-line purpose.

**Why this priority**: The owner asked that no feature hide behind menus; this is the catalogue of everything.

**Independent Test**: Switch to Panels; compare the listed panels and groups with the catalogue items that have a
Panels group: every one present, in its group, with its catalogue name and purpose.

**Acceptance Scenarios**:

1. **Given** the Studio tab, **When** the person presses Ctrl+Tab or clicks Panels, **Then** the Panels tab shows the
   eight groups with every catalogued panel.
2. **Given** the Panels tab, **When** a panel is picked, **Then** it opens in the main area with its name, "What it is
   for" and "When you need it" from the catalogue on top.

---

### User Story 2 - Open a panel there and keep working (Priority: P1)

The person opens a panel in the Panels tab; it is the same panel with the same contents (moved, not copied). It stays
there when the person switches to Studio and back, until another panel is opened there, the panel is opened from its
page, or the layout is reset.

**Independent Test**: Put state into a panel, open it in the Panels tab, check the same widget and state; switch tabs;
open it from its page (menu mirror, the "Show here" placeholder, "Show on its page") and check it is back in its dock.

**Acceptance Scenarios**:

1. **Given** a panel on its page, **When** it is opened in the Panels tab, **Then** its dock on the page says it is open
   in the Panels tab and offers "Show here".
2. **Given** a panel open in the Panels tab, **When** it is opened from its page, **Then** it moves back to its dock and
   the Studio tab is shown.
3. **Given** a tab of a dock (for example the composer's Plan card), **When** it is opened in the Panels tab, **Then**
   the dock's content moves there with that tab in front.

---

### User Story 3 - Switching never changes music (Priority: P1)

**Independent Test**: With a song, a selection and playback running, switch tabs and open panels repeatedly; song,
revision, selection, locks, the Studio page and transport position and playback are unchanged.

**Acceptance Scenarios**:

1. **Given** playback running, **When** the person switches Studio/Panels four times, **Then** playback continues and
   nothing in the song changes.

---

### User Story 4 - Keyboard and reset (Priority: P2)

Ctrl+Tab switches in both directions; the tab bar is reachable and named for assistive technology; page keys (Ctrl+1..5)
from the Panels tab go back to Studio on that page; F6 keeps working; View > Reset layout returns every moved panel.

**Acceptance Scenarios**:

1. **Given** the Panels tab, **When** Ctrl+2, **Then** the Studio tab shows the Edit page.
2. **Given** a panel moved to the Panels tab, **When** Reset layout, **Then** it is back in its dock and the defaults apply.

### Edge Cases

- A panel whose dock is missing in the session (the Library without its database): the anchor stays; opening it says
  so in words and moves nothing.
- Opening a second tab of the same dock keeps the content in the Panels tab and switches the tab.
- Docks open in the Studio tab are hidden while Panels is shown and come back exactly when returning.
- Closing the window with a panel in the Panels tab returns it first (saved dock layouts stay valid).
- A later feature adds a panel: it can anchor it in a catalogue group.
- Opening a panel never contacts a provider.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Studio 2.0 window MUST show a top-level tab bar with Studio and Panels, accessible names, tooltips
  naming Ctrl+Tab.
- **FR-002**: Ctrl+Tab and one click MUST switch between Studio and Panels; the command is in the keyboard action map.
- **FR-003**: Every catalogue item with a Panels group MUST have an anchor in that group, with catalogue name, purpose and
  help.
- **FR-004**: Opening a panel MUST move its dock's content into the Panels tab (state kept); its dock shows a "Show here"
  placeholder; a tab anchor selects its tab.
- **FR-005**: Opening a panel from its page (show-panel commands, menu mirror, placeholder, "Show on its page") MUST move
  it back and show the Studio tab.
- **FR-006**: Switching tabs MUST NOT change song, revision, selection, locks or transport; the Studio page is kept.
- **FR-007**: Studio docks MUST be hidden while Panels is shown and restored exactly when returning; automatic folding
  MUST NOT act while Panels is shown.
- **FR-008**: Page keys from the Panels tab MUST return to Studio on that page; F6 region keys stay.
- **FR-009**: Reset layout and closing the window MUST return moved panels to their docks.
- **FR-010**: An anchor API MUST let later features anchor panels in catalogue groups.
- **FR-011**: The classic shell MUST have no top-level tabs.
- **FR-012**: Catalogue, keyboard reference, capability map and IA document MUST describe the built Panels tab
  (area:studioPanelsTabs reachable; Ctrl+Tab).

### Key Entities

- **Anchor**: catalogue id, group, name, purpose, help, dock, optional tab.
- **Held panel**: the dock whose content is in the Panels tab and its placeholder.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of catalogued panels (67+) anchored in their groups.
- **SC-002**: Any panel reachable in 2 actions from any Studio page (switch tab, pick panel).
- **SC-003**: 0 changes to song, revision, selection or transport across 4 switches while playing.
- **SC-004**: After returning to Studio, the set of open docks equals the set before leaving.
- **SC-005**: Classic shell and shell parity suites pass.

## Assumptions

- One panel at a time in the Panels tab (owner decision: one place; picking another returns the previous one).
- Nothing about the Panels tab is stored; on start it is empty and Studio is in front.
- The whole dock content moves for tab anchors (the dock is the movable unit; its tabs keep their own logic).

## Non-goals

- Command palette (MG-598), per-panel help and empty states in Studio (MG-599), Review hub (MG-600), Settings (MG-601).
