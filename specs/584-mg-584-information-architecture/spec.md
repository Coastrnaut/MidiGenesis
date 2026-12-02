# Feature Specification: MG-584 Information architecture

**Feature Branch**: `584-mg-584-information-architecture`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-584 Information architecture: Audit every dock, panel, dialog and command; assign each a purpose, user, frequency and home (Studio tab, Panels tab group, contextual panel, settings, command palette or retire). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Catalogue covers 100% of the UX inventory; no primary task requires View > Panels; checked by a test. Preserve existing functionality and approved Round 3 decisions. Owner requirements 2026-12-01: the GUI must suit Claude integration; offer AI first with an announced offline fallback; features must not hide behind View > Panels; every panel's place and purpose thought out and documented; a main Studio tab plus a second Panels tab where every panel view is anchored, grouped by task, with one-step switching between the two tabs."

**Dependency and divergence**: Depends on MG-583 (AI-first onboarding research), which runs in parallel and was not
merged when this was written; this feature uses the Round 3 research already registered (S380..S383, S388, S723) and
needs no new source. The binder `scripts/speckit_feature.py` did not know Round 4 IDs yet (the MG-582 bootstrap runs in
parallel and extends the ledger), so the directory was created with the Spec Kit `create_new_feature.py` script of the
speckit-specify skill (number 584, slug `mg-584-information-architecture`) instead of the binder. The plan numbers
the command palette MG-598, panel help MG-599 and the panel reference MG-605; the lead brief named panel help MG-598
and the panel reference MG-604. The plan is authoritative; the catalogue uses the plan numbers.

This is a design feature: it produces a catalogue, a design document and a checker. It changes no GUI code.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. Owner questions that stay
open are listed in the design document section "Open questions for the owner"; none blocks this feature.

- Q: What counts as "the UX inventory" that must be 100% covered? → A: The union of (a) menus, actions, docks and dialogs of the committed docs/round3/ux/inventory.json (classic window enumeration of MG-302), (b) actions and docks found by the static scan `scripts/ux_gui_inventory.py` (both shells), and (c) the Studio 2.0 dock tabs read from the source catalogues (AI composer tabs, AI providers tabs, Compare tabs, Roles views). Controls and local shortcuts are covered through their owner (dock, dialog or central area), not one row each.
- Q: How does the checker know an item is "homed only in the View menu"? → A: Each item has a `primary` flag and a structured `home` (type + target) plus `routes` (other ways in). A primary item fails when its home type is `panels`, `palette` or `retire`, or when its home target starts with `View >`. Routes are second ways in and may stay View-menu paths (converge T017: an all-View-routes rule would fail page-homed items that keep their menu shortcut).
- Q: Which home types are allowed and how are Panels groups named? → A: `studio` (Create, Edit, Arrange, Review), `contextual` (page + region), `settings` (AI, Audio and MIDI, Appearance, Keyboard, Advanced), `panels` (group), `palette`, `retire`. Every panel additionally carries `panels_group`. Groups are fixed in the catalogue's `panels_groups` list; an unknown group fails.
- Q: What is a valid feature reference? → A: An ID with a `#### MG-NNN` heading in docs/round4/round4-plan.md (MG-582..MG-610); items already in place reference the feature that will verify them (normally MG-596 or MG-597). Anything else fails.
- Q: Is the catalogue rewritten by a generator or edited by hand? → A: Hand-edited JSON is the single source; the readable Markdown is rendered from it by the checker (`--write-md`) and the checker fails when the committed Markdown is stale, so the two never diverge.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner sees where every panel and command will live (Priority: P1)

The owner opens the readable catalogue and the design document and finds, for every dock, panel, tab, dialog and menu
command of both shells (Studio 2.0 and classic), what it does, who needs it, how often, which task it serves and its
Round 4 home (a Studio task page, a Panels tab group, a contextual panel, a Settings section, the command palette only,
or retired), with its keyboard path and the Round 4 feature that moves it.

**Why this priority**: The owner asked that every panel's place and purpose be thought out and documented before the
layout is rebuilt (MG-596..MG-602 depend on it).

**Independent Test**: Every inventory item can be looked up by id in the catalogue and has all fields filled.

**Acceptance Scenarios**:

1. **Given** the committed UX inventory and the static GUI inventory, **When** the checker runs, **Then** every menu, action, dock and dialog id is a catalogue item or is covered by one, and every inventory control belongs to a catalogued owner.
2. **Given** a catalogue item, **When** the owner reads it, **Then** it states purpose, users, frequency, task, home, keyboard path, help text and the moving feature.

---

### User Story 2 - No primary task depends on the View menu (Priority: P1)

A new user who wants to create a song with AI (or offline), edit notes, arrange, review a proposal or export can do so
from the Studio tab without opening View > Panels or any other View submenu.

**Why this priority**: Owner requirement "features must not hide behind View > Panels"; plan acceptance.

**Independent Test**: The checker fails when an item marked primary has only View-menu routes in its Round 4 home.

**Acceptance Scenarios**:

1. **Given** an item marked primary, **When** its home is a Panels tab group only, the command palette only, or a View-menu path, **Then** the checker fails naming the item.
2. **Given** the committed catalogue, **When** the checker runs, **Then** every primary item lives on a Studio task page, in a contextual panel of a page, or in Settings reached from the Studio header.

---

### User Story 3 - Every panel has a Panels tab anchor and help text (Priority: P2)

Every panel (dock or dock tab) has an anchor in a named Panels tab group and a concise, user-facing help text that
MG-599 (panel help) and MG-605 (panel reference) will reuse.

**Independent Test**: The checker fails on a panel without a Panels group or without help text.

**Acceptance Scenarios**:

1. **Given** a panel item, **When** its `panels_group` is empty or unknown, **Then** the checker fails.
2. **Given** any item that is not retired, **When** its help text is empty, too long or names internal ids, **Then** the checker fails.

---

### User Story 4 - The checker cannot be fooled (Priority: P2)

A developer who adds a dock, action or dialog without cataloguing it, duplicates an id, names an unknown Round 4
feature or leaves a home empty gets a failing CTest `governance.ia_catalogue`.

**Independent Test**: The negative self-test mutates a copy of the catalogue for each rule and expects a failure.

### Edge Cases

- Classic-only items (e.g. the classic Models and Provider studio docks replaced in Studio 2.0 by the AI providers dock) are catalogued with their Round 4 home and the shell they belong to.
- Built panels that no menu opens today (region locks, arrangement templates, timeline compare, AI work overlay, provider hand-off) are catalogued with a home, marked as not reachable today.
- Placeholders left by MG-399 (old docks in Studio 2.0) are covered by the merged dock and must not get a second home.
- Standard confirmation and file dialogs are catalogued as contextual (they appear where their command runs); they are never primary destinations.
- An inventory file missing or unreadable: the checker fails with a clear message, never passes silently.
- A Round 4 feature reference outside the plan (typo, Round 3 ID): the checker fails.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST be a machine-readable JSON file with one item per dock, panel, dock tab, Studio page, dialog and menu command of both shells, plus a readable Markdown rendering of the same data.
- **FR-002**: Each item MUST record: id, kind, shells, name, purpose, users (new user, composer, producer, reviewer, developer), frequency (every session, sometimes, rare), task, primary flag, current location, Round 4 home, keyboard path, help text, moving feature, and the inventory ids it covers.
- **FR-003**: A home MUST be one of: a Studio task page (Create, Edit, Arrange, Review), a named Panels tab group, a contextual panel inside a page, a Settings section (AI, audio/MIDI, appearance, keyboard, advanced), the command palette only, or retire (with a reason and a replacement).
- **FR-004**: The catalogue MUST cover 100% of the menu, action, dock and dialog ids of the committed UX inventory (docs/round3/ux/inventory.json) and of the static GUI inventory (actions and docks of `scripts/ux_gui_inventory.py`), plus the dock tabs of the Studio 2.0 shell (AI composer, AI providers, Compare candidates, Roles); every inventory control and local shortcut MUST belong to a catalogued owner.
- **FR-005**: No item marked primary may be homed only in a Panels tab group, the command palette or a View-menu path.
- **FR-006**: Every panel MUST have a Panels tab group in addition to its home; groups are named and ordered by task.
- **FR-007**: Every non-retired item MUST have help text of at most 200 characters, written for users, naming no object ids.
- **FR-008**: The moving feature MUST be a Round 4 feature present in docs/round4/round4-plan.md.
- **FR-009**: The design document MUST describe the navigation model (Studio | Panels top-level tabs, Studio task pages, Panels tab layout and anchoring, switching that keeps song, selection and transport, the start screen entry, the command palette), conceptual wireframe descriptions per page, what moves where compared with today, and the rules (no primary task depends on the View menu; every panel has help text).
- **FR-010**: The design MUST place AI first: Create (AI flow) is the first Studio page, with the offline path shown beside it and the fallback announced; provider setup and consent stay explicit and never open or connect automatically.
- **FR-011**: A checker MUST fail on: an inventory item missing from the catalogue, a missing home or purpose, a primary item homed only in the View menu (or only in the Panels tab or palette), a duplicate id, and an unknown feature reference; it MUST have a negative self-test and be registered in CTest as `governance.ia_catalogue`.
- **FR-013**: The readable catalogue MUST be rendered from the JSON by the checker; a stale rendering fails the check.
- **FR-012**: Approved Round 3 decisions MUST be preserved: one song workspace for all views, MG-399 consolidation, MG-406 default shell with classic kept, stable dock object names, existing shortcuts.

### Non-functional requirements

- **NFR-001**: The checker reads files only; no network, no GUI, no build needed; runs in under 10 seconds.
- **NFR-002**: Help text is plain English, short sentences, consistent with the MG-310 glossary.
- **NFR-003**: Nothing in the documents claims usability or measured performance; wireframes are labelled conceptual.

### Non-goals

- No GUI change, no new panel, no removed feature, no renamed object (the moves are made by MG-586..MG-602).
- No user research; no screenshots.
- No per-control catalogue rows (controls are covered by their owning panel, as in MG-309).

### Error states

- Missing or malformed inventory or catalogue: checker exits 1 with the file and reason.
- Inventory gains an item: checker exits 1 naming it until it is catalogued.

### Key Entities

- **Catalogue item**: one user-facing surface (panel, tab, page, dialog, command) with the fields of FR-002.
- **Home**: the Round 4 destination (type plus target).
- **Panels group**: a named, task-ordered group of anchored panels in the Panels tab.
- **Inventory**: the generated lists of menus, actions, docks, dialogs, controls and shortcuts the catalogue must cover.

### Data ownership

The catalogue and documents are design data owned by the repository. They store no song data, no credentials and no
user settings. The song stays owned by the song workspace (AutoCreator section 5).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of inventory menus, actions, docks and dialogs (both inventories) and Studio 2.0 dock tabs are catalogued; 0 orphans reported.
- **SC-002**: 0 primary items depend on a View-menu route; checked by the test.
- **SC-003**: 100% of panels have a Panels group and help text of at most 200 characters.
- **SC-004**: The negative self-test triggers each of the five failure rules at least once.
- **SC-005**: The design document lets a reader place any panel from the catalogue in one Studio page or Panels group without further questions (reviewed by the lead and owner).

## Assumptions

- The Studio 2.0 shell stays the default; the classic shell stays an option and its items share the same catalogue (with `shells`).
- "Review" replaces the Round 3 Analyze and History workspaces in the Studio tab (MG-600 review hub); History actions stay in the Edit menu and Review page.
- Panels tab groups follow the Studio pages plus AI setup and Song and files: Create and AI, Edit, Arrange and sound, Review and compare, AI roles, AI setup and cost, Song, files and history, Status and tasks.
- Settings consolidation (MG-601) owns the provider, audio/MIDI, appearance and keyboard surfaces; provider setup remains reachable from the Studio header connection status (MG-590).
