# Research: MG-599 Panel help and empty states

Basis: MG-583 decisions R4-D19 (every panel has a help button resolving to its reference entry; pull-style help, no
tours) and R4-D20 (every empty panel shows what it is for, why it is empty and one primary action), sources S675,
S997, S1005, S1000 already registered. No new source; the reserved range S1080..S1089 is unused.

## Decision 1: Placement of the help line

- **Decision**: A strip reserved above the scrolled panel inside the dock's scroll area (`PanelScrollArea`, viewport
  top margin), created by the two existing dock helpers.
- **Rationale**: Existing tests and tools assert `dock->widget()` is a `QScrollArea` whose `widget()` is the panel
  (MG-534, MG-402, inventory tools); the strip changes neither. The help stays visible while the panel scrolls.
- **Alternatives**: Wrapping the panel in a container (breaks those assertions); a custom dock title bar (loses native
  float/close behaviour); inserting into each panel's own layout (panels use different layouts).

## Decision 2: Tabs

- **Decision**: One header per dock; a second line follows the current tab using the page property already set by the
  studio (`mgTab` for AI providers, AI composer and Compare tabs; `roleView` for Roles).
- **Rationale**: Survives the Roles rebuild and lazy workspace pages without touching each page.

## Decision 3: Empty-state detection

- **Decision**: A table keyed by catalogue panel id with four kinds (never, no workspace, no notes, no stored songs),
  evaluated on document signals and tab changes.
- **Rationale**: Covers the real empty conditions observed in the panels (workspace-hosted placeholders, empty song,
  empty library) without per-panel code; every catalogue panel must be classified (test).
- **Alternatives**: Asking each panel for an `isEmpty()` (60 classes to change).

## Decision 4: Help button

- **Decision**: Shows the help as a What's-this popup and emits `helpRequested(catalogueId)`.
- **Rationale**: Pull-style help now; MG-605 connects the panel reference later.
