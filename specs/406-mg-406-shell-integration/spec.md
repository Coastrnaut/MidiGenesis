# Feature Specification: MG-406 Shell integration

**Feature Branch**: `worktree-agent-af76bc302c08bd6af` (spec directory `406-mg-406-shell-integration`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-406 Shell integration: Migrate menus/shortcuts and old preferences; preserve feature access. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Native GUI end-to-end and legacy action tests; no duplicate provider transport. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell (MG-392..MG-405) was built behind the migration flag `--shell=studio2`; the classic
studio stays the default "until parity and recovery tests pass" (autocreator.md section 7). This feature is the shell
phase's integration gate: it proves on the live windows that every classic command and panel is reachable in the
Studio 2.0 shell with the same keys, that per-user preferences carry over, that the provider pipeline is not
duplicated and that the main journey works end to end. It records the parity decision and, only if the gate passes,
makes Studio 2.0 the default with the classic studio still available behind `--shell=classic`.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults (no owner blocker):

- Q: Which classic commands does the parity comparison cover? → A: Every named command reachable from the classic
  window's menu bar (recursively through submenus); unnamed separators and Qt-internal actions are excluded.
- Q: Where does the default flip take effect, and what do existing tests start? → A: Only at application startup
  (the command line); windows built programmatically keep the classic studio unless they ask for Studio 2.0, so every
  existing classic test keeps testing the classic studio (FR-007).
- Q: What does an unknown shell name do? → A: The default shell starts and the status bar names the unknown value and
  the accepted names; it never fails to start.
- Q: Which preferences are shared? → A: Key overrides, theme choice, reduced motion, follow playhead, MIDI devices,
  export assistant choices and window geometry are shared; the dock arrangement is per shell (classic keeps its saved
  arrangement, Studio 2.0 its own per workspace and level).
- Q: Two read-only revision label accessors exist on the song document (display label with pending marker, committed
  head); keep both? → A: Keep both: they answer different questions (what to show versus the committed head); the
  display label is derived from the committed head so there is one source, documented in the header.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing is lost by moving to Studio 2.0 (Priority: P1)

A musician used to the classic studio starts Studio 2.0 and finds every command they used (in a menu, with the same
keys, including their own key overrides) and every panel (in its own dock or, for a consolidated panel, in its merged
dock tab), with their theme choice and reduced-motion choice carried over.

**Why this priority**: Switching the default must not take any capability away.

**Independent Test**: For every menu command and panel of the classic window, the Studio 2.0 window has a route (menu
path or merged dock) and the same default and overridden keys; preferences saved in one shell apply in the other.

**Acceptance Scenarios**:

1. **Given** the classic window's menu commands, **When** the Studio 2.0 window is built, **Then** each command exists
   there, is reachable from its menu bar and has the same key sequences.
2. **Given** a key override saved in the classic studio, **When** Studio 2.0 starts with the same settings, **Then** the
   command has the overridden key there (and the other way round).
3. **Given** a classic panel that MG-399 consolidated, **When** it is requested in Studio 2.0, **Then** its merged dock
   and tab are shown instead.
4. **Given** the theme choice and reduced motion saved in one shell, **When** the other shell starts, **Then** both apply.

### User Story 2 - One provider pipeline (Priority: P1)

AI entry points reached from the Studio 2.0 window obtain their provider from the window's single provider factory;
consolidating panels never creates a second transport.

**Why this priority**: A duplicate transport would bypass consent, budget, privacy and audit.

**Independent Test**: With mock adapters, every provider entry point reached from the Studio 2.0 window is recorded by
the one factory, and offline mode builds nothing.

**Acceptance Scenarios**:

1. **Given** Studio 2.0 offline, **When** compose, provider check and composer session are attempted, **Then** nothing
   is built or sent.
2. **Given** a mock provider ready, **When** each entry point runs from Studio 2.0, **Then** the one factory records it
   with the full layer chain.

### User Story 3 - End to end in Studio 2.0 (Priority: P1)

Create a song offline in Compose, edit it in Edit, look at Arrange, Analyze and History, undo, save to a song
workspace and reopen it, all in Studio 2.0.

**Why this priority**: The default shell must carry the whole main journey.

**Independent Test**: The journey runs on the native GUI (offscreen) with each step's result checked.

**Acceptance Scenarios**:

1. **Given** Studio 2.0 with a new song workspace, **When** the journey runs, **Then** each workspace page shows the
   song, the edit is one undo step, and the reopened workspace holds the saved song.

### User Story 4 - Studio 2.0 by default, classic on request (Priority: P2)

When the parity gate passes, the studio starts in Studio 2.0; `--shell=classic` starts the classic studio; an unknown
shell name starts the default shell and says so.

**Why this priority**: The default flip is the visible outcome, but only after stories 1-3 hold.

**Independent Test**: The startup choice table for no flag, both flag forms, both names, repeated flags and an unknown
name.

**Acceptance Scenarios**:

1. **Given** no flag, **When** the studio starts, **Then** the default shell recorded by the gate is used.
2. **Given** `--shell=classic` or `--shell classic`, **When** the studio starts, **Then** the classic studio opens.
3. **Given** `--shell=other`, **When** the studio starts, **Then** the default shell opens with a status message naming
   the unknown value.

### Edge Cases

- A classic command or panel with no Studio 2.0 route: the gate fails, the default stays classic and the failure is
  recorded with the missing objects.
- Classic dock arrangement: not applied to Studio 2.0 (different panel set); Studio 2.0 keeps its own arrangement per
  workspace and level, so switching shells never scrambles either arrangement.
- A key override that conflicts with a Studio 2.0-only command: reported and skipped by the existing key editor rules.
- Settings written by an older build (no theme choice, no shell-specific arrangement): defaults apply, nothing fails.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every classic menu command MUST exist in the Studio 2.0 window as the same command, reachable from its
  menu bar, with the same default and overridden key sequences.
- **FR-002**: Every classic panel MUST be reachable in the Studio 2.0 window, directly or through its MG-399 merged
  dock tab.
- **FR-003**: Per-user key overrides, theme choice, reduced motion, follow playhead, MIDI devices, export assistant
  choices and window geometry MUST apply in both shells; the dock arrangement MUST be kept separately per shell; the
  carry-over rules MUST be documented.
- **FR-004**: All provider entry points of the Studio 2.0 window MUST use the window's single provider factory;
  offline mode MUST build nothing.
- **FR-005**: The parity decision MUST be recorded with its evidence; when it passes, the studio MUST start in Studio
  2.0 unless `--shell=classic` is given; an unknown shell name MUST start the default shell with a message.
- **FR-006**: An end-to-end journey MUST run on the native GUI in Studio 2.0.
- **FR-007**: Existing tests that exercise the classic window MUST keep running against the classic studio.

### Non-Goals

- Removing the classic studio or changing its layouts and menus.
- A usability study (no human-participant study in scope).

### Data ownership

Settings stay per user on this computer; nothing enters a song; no credentials are read or written by the migration.

### Key Entities

- **Shell choice**: the shell to start, whether a flag chose it, and an unknown requested name.
- **Preference rule**: a per-user setting (or group) and whether it is shared by both shells.
- **Parity row**: a classic command or panel and how Studio 2.0 reaches it (same menu command, merged dock, missing).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 classic menu commands or panels without a Studio 2.0 route; 0 key differences.
- **SC-002**: 100% of provider entry points reached from Studio 2.0 go through the one factory; 0 sends offline.
- **SC-003**: The end-to-end journey passes.
- **SC-004**: The startup choice table passes for at least 8 command lines.
- **SC-005**: All existing shell, keyboard, focus and provider tests pass.

## Assumptions

- The parity gate is an automated reachability and key comparison on the live windows plus the existing recovery and
  shell suites; it is not a usability study.
- Window geometry is shared (the same main window); only the dock arrangement differs between shells.
