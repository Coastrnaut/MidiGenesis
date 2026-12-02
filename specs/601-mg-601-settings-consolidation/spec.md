# Feature Specification: MG-601 Settings consolidation

**Feature Branch**: `601-mg-601-settings-consolidation` (worked on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-601 Settings consolidation: One settings window with AI, audio/MIDI, appearance,
keyboard and advanced sections; advanced options searchable. Define prioritized user journeys, functional and
nonfunctional requirements, non-goals, error states, data ownership and acceptance: Every former settings dialog
reachable from it; no duplicate settings paths. Preserve existing functionality and approved Round 3 decisions."

Lead brief additions: the AI section holds the MG-591 AI settings page, the MG-588 provider parameters, consent and
budgets; Appearance holds theme, text size and reduced motion; every setting is searchable; reachability and "no
duplicate paths" are checked by a test against the MG-584 catalogue's Settings homes (28 items: AI 10, Audio and MIDI
5, Appearance 6, Keyboard 2, Advanced 5); the window exposes "open this section" for the command palette (MG-598).

**Divergences recorded at specification time**

- The conservative predecessor MG-600 is in this branch; MG-596..599 run in parallel. The palette (MG-598) calls this
  feature through the "open section" request only.

## Clarifications

### Session 2026-12-02

Answered autonomously with documented, reversible defaults; no owner approval is claimed. No owner blocker found.

- Q: Is the Settings window modal, and does it remember the last section? → A: Non-modal (the person can keep working
  and watch a change apply); one window per studio window, raised when opened again; it keeps the last section while
  the studio runs (not stored across launches; nothing new is persisted).
- Q: What counts as "no duplicate settings paths"? → A: Each catalogue Settings item belongs to exactly one entry in
  exactly its catalogue section, and the status-bar AI settings button opens that same entry (no second AI settings
  window). Menu commands stay as shortcuts that run the same command, which the catalogue allows as secondary paths.
- Q: Are settings applied at once or on OK/Apply? → A: At once, through the existing commands and pages (as the menus
  do today); there is no OK/Cancel and nothing to roll back. The window closes with Escape or its close button.
- Q: Does the providers panel move into Settings or stay in its dock? → A: It moves into Settings > AI the first time
  the AI section is shown (one widget in one place, MG-399 pattern); the dock keeps a "Moved to Settings > AI"
  placeholder. Before that, nothing moves.
- Q: Does Settings show only some settings at the Simple level (MG-602)? → A: No; Settings are never hidden by the
  level, so every setting stays reachable at both levels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find any setting in one place (Priority: P1)

A composer wants to change something (the theme, the MIDI output, the Claude key). They open Settings from the Tools
menu or with Ctrl+, and find every setting grouped in five sections: AI, Audio and MIDI, Appearance, Keyboard and
Advanced.

**Why this priority**: Settings today are scattered over menus, dialogs and dock tabs (catalogue: 28 places).

**Independent Test**: Open Settings; for each of the 28 catalogue Settings items, its entry is in the section the
catalogue names and its control or page is shown.

**Acceptance Scenarios**:

1. **Given** the studio is open, **When** Tools > Settings... (or Ctrl+,) is used, **Then** the Settings window opens.
2. **Given** Settings is open, **When** a section is chosen, **Then** its entries are shown with their descriptions.

### User Story 2 - Search every setting (Priority: P1)

A person types "dark" or "midi" in the Settings search field (Ctrl+F) and sees the matching settings of every section,
each with its section name; Enter opens the first one with the keyboard on its control.

**Independent Test**: Every entry is found by its label and by each of its keywords; Enter opens the section and puts
focus in the entry.

### User Story 3 - Connect and manage AI in Settings > AI (Priority: P1)

A person manages the Claude key and local model (MG-591 page), provider parameters (MG-588), providers and the
provider studio, role consent and budgets, and transcripts in Settings > AI. The status-bar "AI settings" button opens
this same section; there is no second AI settings window.

**Independent Test**: The AI settings page appears only when the AI section is first shown (it may look for a local
model then, as MG-591 defines); the status-bar path returns the same page in Settings.

### User Story 4 - Menu and Settings never disagree (Priority: P2)

A person switches to the dark theme from the View menu; Settings shows Dark selected. They turn on Reduce motion in
Settings; the View menu shows it checked. A command that is not available disables its Settings control.

**Independent Test**: Toggle each bound command from the menu and from Settings and compare states.

### Edge Cases

- No song workspace: Storage and clean-up says, as today, that it needs a song workspace (the existing command decides).
- A command missing in this window (classic shell differences): its control is disabled with "Not available in this
  window".
- A search with no match: one line says "No setting matches" with the query.
- Opening an unknown section id: refused, nothing is shown.
- The classic shell: the providers entry links to the Models and Provider studio panels (no merged dock there).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One Settings window MUST have five sections in this order: AI, Audio and MIDI, Appearance, Keyboard,
  Advanced.
- **FR-002**: Each of the 28 catalogue items homed in Settings MUST be served by exactly one entry, in exactly the
  catalogue's section (no duplicate settings paths), and no entry may claim an item homed elsewhere.
- **FR-003**: Every former settings dialog and panel (MIDI devices, keyboard shortcuts, extensions, storage and
  clean-up, transcripts, providers and provider studio, payload inspector, role settings, SoundFont and FluidSynth,
  theme, text size, reduced motion, external MIDI) MUST be reachable from the window: as an embedded page, a control
  bound to the existing command, or a button running the existing command that opens it.
- **FR-004**: Controls MUST act through the existing window commands so the menu and the window always show the same
  state; a disabled command disables its control.
- **FR-005**: The AI section MUST hold the MG-591 AI settings page and the MG-588 provider parameters as pages, plus
  providers (moved in from the AI providers dock on first show, with a placeholder left there), role consent and
  budgets, and transcripts. The status-bar AI settings path MUST open this section and return the same page.
- **FR-006**: A search field (Ctrl+F) MUST find entries of every section by label, description, section name or keyword
  (case-insensitive, every word must match); results name their section; Enter opens the first result and focuses it.
- **FR-007**: The window MUST offer "open section by id" (ai, audio_midi, appearance, keyboard, advanced) for menus
  and the command palette; unknown ids are refused.
- **FR-008**: Tools > Settings... with Ctrl+, MUST open the window; the existing menu commands stay as shortcuts.
- **FR-009**: Opening the window or a section MUST NOT contact a provider by itself; the AI settings page is created
  only when the AI section is shown.
- **FR-010**: Every section, entry, control and the search field MUST have an accessible name and description.

### Non-functional requirements

- **NFR-001**: The section and entry table is Qt-free and checked against the catalogue in every preset.
- **NFR-002**: No credentials are stored or shown by the window itself; the AI page keeps MG-591's key handling.

### Key Entities

- **Settings section**: id, label, purpose.
- **Settings entry**: id, section, label, description, keywords, kind (page, toggle, choice, command), target command(s)
  or page, catalogue items served.

### Non-goals

- Changing what any setting does or where it is stored.
- Removing the existing menu commands (they remain shortcuts).
- A settings import/export or reset-all feature.

## Success Criteria *(mandatory)*

- **SC-001**: 28 of 28 catalogue Settings items reachable from the window, each through exactly one entry in its
  catalogue section.
- **SC-002**: 100% of entries found by their label and by each keyword.
- **SC-003**: For every bound command, the menu state and the window state agree after a change from either side.
- **SC-004**: Zero second AI settings windows; zero provider contacts before the AI section is shown.

## Assumptions

- "Former settings dialog" means the catalogue's Settings homes; settings that live inside other panels (for example
  the SoundFont fields of the instrument preview) are reached through an entry that shows that panel.
- Role consent and budgets are per song and stay in the role views; the Settings entry opens them there.
