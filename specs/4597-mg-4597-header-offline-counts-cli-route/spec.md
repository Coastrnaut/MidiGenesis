# Feature Specification: The header's offline line counts the Claude Code route

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft (WAITING FOR OWNER: FR-004 shown text)

**Input**: MG-4597 (T1 privacy; decision 446, dialogue B; research R155 row b2 at fc642405e1). "Header 'Offline, nothing is sent'
ignores the Claude Code route." Repairs the global project header of MG-397 for the Claude Code route of MG-3588.

## Words

- **Project header**: the bar at the top of the studio window that names the song, its storage and the AI providers in use.
- **Providers element**: the part of the header that says "Offline" or names the providers, with its tooltip.
- **Claude Code route**: the opt-in way to send the studio's AI actions through Claude Code on the person's subscription (Models >
  Claude Code, "Use Claude Code (subscription) for the studio's AI actions").
- **Chosen**: the person ticked that box; it is never set by detection.

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- The providers element says "Offline" with the tooltip "Every role uses the built-in algorithms; nothing is sent to a provider."
  when its provider list is empty (src/shell/project_header.cpp:277-279).
- The list is filled from the routing table and the Models-panel provider choice only (src/gui/project_header_bar.cpp:85-107).
- The Claude Code route keeps its own `chosen` state (include/midigenesis/qt/cli_studio_route.h:69, :147), set by the box
  `cliRouteChosen` (src/gui/cli_route_settings_panel.cpp:37). The header never reads it.
- So with Claude Code chosen and no other provider, the header says nothing is sent while the AI verbs send to Anthropic.

## Clarifications

### Session 2026-12-24

Lead decisions, reversible; the shown text waits for the owner's yes.

- Q: What counts? → A: The route counts as soon as it is chosen, also before the first send and before the project's consent,
  because it is where the next AI action goes (FR-001).
- Q: The route is chosen but "Offline" or "Local only" network mode stops it (it refuses to start then)? → A: The header names it as
  stopped, not as Offline-and-nothing-sent; the words say why (FR-003).
- Q: Does a song batch started from the command line (factory) count? → A: No. The header shows the studio's own routes; a command-line
  batch is outside the studio window and has its own plan approval (out of scope, stated so the test does not expect it).
- Q: Does the header change at once when the box changes? → A: Yes, on the same refresh as a Models-panel change (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The header tells me Claude Code is in use (Priority: P1)

A person ticks "Use Claude Code (subscription) for the studio's AI actions" and leaves the Models panel offline. Today the header says
"Offline" and that nothing is sent. With this feature it names Claude Code.

**Why this priority**: the header is the always-visible privacy signal; it is wrong while songs go to Anthropic (T1).

**Independent Test**: offscreen studio window, the box ticked and no other provider: read the providers element's text and tooltip.

**Acceptance Scenarios**:

1. **Given** the Claude Code route chosen and no other provider, **When** the window shows its header, **Then** the providers element
   names Claude Code, and neither its text nor its tooltip says "Offline" or "nothing is sent".
2. **Given** the route not chosen and no other provider, **When** the header shows, **Then** it says "Offline" as today.
3. **Given** the route chosen and Claude in the Models panel, **When** the header shows, **Then** both are named, each once.
4. **Given** the route chosen, **When** the person unticks the box, **Then** the header returns to what the other providers give
   without a restart.

### User Story 2 - The header says when Claude Code is stopped (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the route chosen and the network mode "Offline" or "Local only", **When** the header shows, **Then** it names Claude Code
   as stopped by that mode, and the tooltip says no AI action reaches Anthropic in this mode.

### Edge Cases

- The Claude Code program is not found: the route is chosen but cannot run; the header still names it (the person chose it), and the
  tooltip says the program was not found.
- An accessible name and a screen reader read the same words as the text (the element's accessible text).
- A running Claude Code job counts in "provider jobs running" like other provider jobs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the Claude Code route is chosen, the providers element MUST name it, and MUST NOT say "Offline" or that nothing is
  sent.
- **FR-002**: The element MUST follow the box at once (tick and untick) on the same refresh as Models-panel changes.
- **FR-003**: When a network mode stops the route, the element MUST name it as stopped by that mode.
- **FR-004** (shown text; WAITING FOR OWNER): proposed label `Claude Code`; proposed tooltip "Claude Code (your subscription): the
  studio's AI actions are sent to Anthropic through Claude Code. Each send is shown first and needs your Send."; when stopped, label
  `Claude Code (stopped: Offline mode)` or `(stopped: Local only)` and tooltip "Claude Code is chosen, but this network mode stops
  it; no AI action reaches Anthropic." Not built before the owner's yes, recorded in this spec with its time.
- **FR-005**: The element names no path, key, account or origin (as today for other providers).
- **FR-006**: A test MUST read the element in an offscreen studio window with the route chosen and fail when it says "Offline".

### Key Entities

- **Header provider entry**: badge, label, number of routes; one new badge for the Claude Code route.

## Success Criteria *(mandatory)*

- **SC-001**: In each of the four story 1 scenarios the header text and tooltip are as stated (4 of 4).
- **SC-002**: A planted fault (the header ignores the chosen route) turns exactly the FR-006 test red.
- **SC-003**: With the route not chosen, the header text is byte-identical to today's for the existing header tests.

## Assumptions

- The window can read the route's chosen state and network-mode check without starting Claude Code (no `claude` process in tests).
- MG-4598 changes the tooltip line "Nothing is sent without your consent." in the same file; the two changes are joined in one
  commit or ordered (shared file src/shell/project_header.cpp).
- Only the studio window has the project header; the start screen and the new-song window have no providers element, so they are
  out of scope here (the new-song window's own sentence is MG-4607's).
