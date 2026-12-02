# Feature Specification: Main window layout redesign (MG-596)

**Feature Branch**: `596-mg-596-main-window-layout-redesign`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-596 Main window layout redesign: implement the information architecture in the Studio tab: task pages (Create, Edit, Arrange, Review) with the contextual panels placed where they are used. Acceptance: no primary workflow depends on the View menu; layout tests per page; classic shell kept as an option."

Design sources: `docs/round4/ux/information-architecture.md` (MG-584) and `docs/round4/ux/ia-catalogue.json` (single
source of every item's home, Panels group, help text and keys). Owner decisions of 2026-12-02 override the IA document
where they differ:

1. Opening a panel from the Panels tab moves it there (one place, state kept); it goes back when opened from its page.
2. One Review page absorbs Analyze, History, Compare, Approvals and the review role views; Ctrl+5 opens Review > History.
3. Studio/Panels switching is Ctrl+Tab (tab-style) plus a visible tab bar; F6 region jumps (MG-528) stay.

MG-597 (Panels tab) builds on this feature; MG-598..MG-602 plug into the page seam defined here.

## Clarifications

### Session 2026-12-02

Answered autonomously with documented, reversible defaults (owner rule: resolve routine decisions; no owner blocker).

- Q: Should the five persisted workspaces be replaced by four page ids? → A: No. Keep the five workspace ids and
  action object names; pages are views (Review = Analyze or History). Saved Round 3 values keep working.
- Q: Which Review section does Ctrl+4 open when History is current? → A: The overview ("analyze") section; Ctrl+5 is
  the only way the key opens History.
- Q: Where does the AI flow sit on Create? → A: A "Compose with AI" card at the start of the Create page centre opens
  the MG-592 flow in the AI composer (the composer is in the Create layout at the professional level; at Simple the card
  opens it, so the Simple page keeps the window width as before); the offline form sits beside the card.
- Q: How is "no primary workflow depends on the View menu" demonstrated? → A: (1) the catalogue checker refuses a
  primary item homed in the View menu, Panels tab, palette or retired; (2) a GUI test reaches every primary page and
  panel with page keys and page buttons only, never triggering a View menu action; (3) the layout test asserts each
  page's panels at both levels.
- Q: What happens to saved dock arrangements from the five-workspace layout? → A: Discarded once (layout version 596);
  defaults apply; per-page saving works as before.

- Amendment (2026-12-02, after MG-600..MG-602 merged; lead join request): the Review page's content is the MG-600
  Review hub (built with adoptPages); its seven sections replace the interim Overview/History tabs; Ctrl+4 from History
  opens the hub's default section (Approvals); the hub follows the MG-602 level; Quality, Evaluation, Variations,
  Compare and the Roles views open in Review; the timeline comparison is the hub's own panel.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create a song with AI first (Priority: P1)

A musician opens the studio (default Studio 2.0 shell) and lands on the Create page. The page offers "Compose with AI"
first (the MG-592 AI song flow, the same entry the MG-586 start screen uses), with the offline path beside it.

**Why this priority**: Creating a song is the first task; the Round 4 goal is AI-first with the offline path announced.

**Independent Test**: Start the studio offscreen, press Ctrl+1, check the Create page shows the AI choice before the
offline form, that "Compose with AI" brings the AI composer (Compose with AI tab) into view without any menu, and that
the offline Create song form is beside it and works as before.

**Acceptance Scenarios**:

1. **Given** the Studio tab on any page, **When** the person presses Ctrl+1 or clicks the Create tab, **Then** the
   Create page shows "Compose with AI" (recommended) first and "Compose offline" beside it.
2. **Given** the Create page, **When** the person activates Compose with AI, **Then** the AI composer is shown on the
   Compose with AI step; nothing contacts a provider until the person agrees (MG-585 policy).
3. **Given** no AI connection, **When** Create is shown, **Then** the offline form still creates a song and the AI card
   says in words that nothing is connected.

---

### User Story 2 - Work on four task pages with their panels in place (Priority: P1)

The person moves between Create (Ctrl+1), Edit (Ctrl+2), Arrange (Ctrl+3) and Review (Ctrl+4). Each page shows the
panels used there (per the catalogue): Edit shows tracks, chords, the context inspector and region locks; Arrange shows
the track manager, section inspector, arrangement templates, sound and mixer panels and lanes; Review shows quality,
evaluation, alternatives, compare and history.

**Why this priority**: The acceptance of the plan item: no primary workflow depends on the View menu.

**Independent Test**: For each page and level, switch to it and compare the visible panels with the page table; check
every primary catalogue item has a page, header or start-screen home reachable without the View menu.

**Acceptance Scenarios**:

1. **Given** any page, **When** the person presses Ctrl+2/Ctrl+3/Ctrl+4, **Then** that page and exactly its default
   panels for the current level are shown.
2. **Given** the region lock and arrangement template panels (built but unreachable before), **When** Edit or Arrange is
   shown at the professional level, **Then** they are visible on that page.
3. **Given** a song with a selection and the transport playing, **When** the person switches pages repeatedly, **Then**
   song, revision, selection, locks and transport position and playback are unchanged.

---

### User Story 3 - One Review page (Priority: P2)

The person reviews in one place. Review has sections; the earlier Analyze workspace is its overview and History is a
section. Ctrl+4 opens Review, Ctrl+5 opens Review > History.

**Why this priority**: Owner decision 2; MG-600 fills the hub; this feature provides the page and sections.

**Independent Test**: Press Ctrl+5, check Review is current with the History section; press Ctrl+4, check the overview.

**Acceptance Scenarios**:

1. **Given** any page, **When** Ctrl+5, **Then** the Review page is shown with the History section and its revision list.
2. **Given** Review > History, **When** the person selects the overview section, **Then** the Analyze state is shown and
   saved as the current workspace; restarting restores it.

---

### User Story 4 - Classic shell unchanged (Priority: P2)

A person who starts with `--shell=classic` gets the classic window exactly as before.

**Independent Test**: The classic shell regression suites and the shell parity test pass; the classic window has no page
tabs and no top-level tabs.

**Acceptance Scenarios**:

1. **Given** `--shell=classic`, **When** the window starts, **Then** no page or top-level tabs exist and every classic
   command keeps its key.

---

### User Story 5 - Later features plug into pages (Priority: P3)

A developer of MG-598..MG-602 adds a panel to a page or a section to Review through one documented interface.

**Independent Test**: A test adds a named dock to the Arrange page and a section to Review and checks layout and switching.

**Acceptance Scenarios**:

1. **Given** a named dock, **When** it is added to a page, **Then** that page's layout shows it and other pages hide it.

### Edge Cases

- A saved workspace value "analyze" or "history" from Round 3 restores to Review (overview or History).
- Saved dock arrangements from the five-workspace layout are discarded once (layout version change) and defaults apply.
- A dock missing in this session (the Library without its database) is skipped without error.
- Panels in a folded area: a page switch restores the page's folds (MG-402 rules unchanged).
- The View > Panels submenu still works as a mirror: it shows the panel (switching to its page is not required).
- The second "Return to start" command (shell duplicate) is retired; Ctrl+Home keeps the classic command.
- A read-only song (another window edits it): page switching still works and changes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Studio 2.0 shell MUST show four page tabs Create, Edit, Arrange, Review with keys Ctrl+1..Ctrl+4;
  Ctrl+5 MUST open Review > History.
- **FR-002**: Existing command object names (actionWorkspaceCompose, Edit, Arrange, Analyze, History) and persisted
  workspace ids MUST be kept; Analyze and History MUST map to Review sections. Ctrl+4 opens the Review overview even
  when History is current.
- **FR-003**: The Create page MUST present Compose with AI first (entry to the MG-592 flow, as the start screen) and the
  offline Create song form beside it, with the connection state in words.
- **FR-004**: Each page MUST show the contextual panels of the catalogue homes at each level (page table, documented);
  region locks (Edit) and arrangement templates (Arrange) MUST be hosted; the AI work overlay (Arrange) and timeline
  comparison (Review > History) MUST be hosted so every built panel is reachable.
- **FR-005**: No primary catalogue item MAY depend on the View menu: each is homed on a page, the header or the start
  screen and is reachable without opening the View menu (checked by script and test).
- **FR-006**: View > Panels MUST remain as a mirror (secondary path); the duplicate Transport > Return to start
  command MUST be retired from the Studio 2.0 menus.
- **FR-007**: Switching pages or Review sections MUST NOT change the song, revision, selection, locks or transport.
- **FR-008**: The classic shell (`--shell=classic`) MUST be unchanged and keep passing its tests.
- **FR-009**: A page API MUST let later features add a named dock to a page (both levels or professional only) and add
  Review sections.
- **FR-010**: The keyboard reference (keyboard.md), capability map, UX inventory and the catalogue's current-location
  and reachable fields MUST be updated; governance.ia_catalogue MUST report the moved items as reachable.
- **FR-011**: Page tabs MUST have accessible names and tooltips naming their key; every page MUST be reachable by
  keyboard alone (keyboard journey and accessibility gate).
- **FR-012**: The page model (page ids, workspace mapping, built-panel docks, page table) MUST be Qt-free in mg_core.

### Key Entities

- **Studio page**: one of Create, Edit, Arrange, Review; a view of one workspace (Review: Analyze or History).
- **Page table**: default panels per page and level (view preference, never song data).
- **Catalogue item**: name, purpose, help, home, Panels group, current location, reachable flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the primary catalogue items are reachable without the View menu (checker count 0 violations).
- **SC-002**: Every page reachable in 1 key press from any page; Review > History in 1 key press.
- **SC-003**: 100% of page/level combinations have a layout test comparing visible panels to the table.
- **SC-004**: 0 changes to song, revision, selection or transport across 3 rounds of switching all pages while playing.
- **SC-005**: Classic shell suites and parity pass with every intended difference documented.
- **SC-006**: The 4 built panels that were unreachable are reachable (catalogue reachable flag true).

## Assumptions

- The five workspaces stay as persisted view state; pages are views over them (keeps Round 3 tests and saved values).
- The Analyze workspace is Review's overview section; other Review sections (MG-600) also belong to it.
- Moving docks between pages keeps their object names; the layout version changes once so stale arrangements do not
  hide the new page panels.
- Settings consolidation (MG-601), header activity (MG-595) and simple/professional levels (MG-602) may move further
  items later; this feature keeps their current homes.
- No usability study (owner decision); step counts are design targets checked by script.

## Non-goals

- The Panels tab itself (MG-597), command palette (MG-598), help/empty states (MG-599), Review hub content (MG-600),
  Settings window (MG-601), level redesign (MG-602).
- Any change to the song model, provider behaviour or classic shell.
