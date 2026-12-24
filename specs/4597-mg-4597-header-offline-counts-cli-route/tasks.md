# Tasks: The header's offline line counts the Claude Code route (MG-4597)

**Tests**: required (FR-006, SC-001..SC-003), written first and seen red. Boxes ticked only from the implementer's own logs, by hand.

## Phase 1: Setup (owner gate)

- [ ] T001 Record the owner's yes for the FR-004 label and tooltips (with time) in specs/4597-mg-4597-header-offline-counts-cli-route/spec.md; build nothing shown before it

## Phase 2: Foundational

- [ ] T002 Add the Claude Code badge and its label to include/midigenesis/shell/project_header.h:39-40 and src/shell/project_header.cpp (providerBadgeLabel), with a stopped reason field on HeaderProvider

## Phase 3: User Story 1 - The header tells me Claude Code is in use (P1)

**Independent Test**: tests/gui/test_project_header.cpp, offscreen window, settings file with the route chosen.

- [ ] T003 [P] [US1] Write the four story 1 scenarios as tests in tests/gui/test_project_header.cpp (chosen alone, not chosen, chosen with Claude, untick; no path, program location or account in text, tooltip or accessible name, FR-005; with Claude in the Models panel, two separate entries, Claude Code never merged into the Claude one, FR-007); see them red
- [ ] T004 [P] [US1] Write a text-builder test that an entry with the new badge never yields "Offline" or "nothing is sent" in tests/core_standalone/shell_header_check.cpp
- [ ] T005 [US1] In src/gui/project_header_bar.cpp:85-107 add the entry when the studio's Claude Code route is chosen (findStudioAiConnection, AiConnectionWiring::cliRoute())
- [ ] T006 [US1] Connect the route's settings change (AiSettingsPage::settingsChanged) to ProjectHeaderBar::refresh beside src/gui/project_header_bar.cpp:75-79

## Phase 4: User Story 2 - The header says when Claude Code is stopped (P2)

- [ ] T007 [P] [US2] Write the story 2 tests in tests/gui/test_project_header.cpp: Offline, Local only and a stored mode that can no longer be read (each names its stop, FR-003), and scenario 3 (mode "Online" then "Offline" stored: the stopped form on the next refresh, no restart, FR-002); see them red
- [ ] T013 [US2] Connect the stored network mode change (`ProviderStudio::modeChanged`, src/gui/provider_studio.h:155) to ProjectHeaderBar::refresh, and map NetworkHold Offline, LocalOnly and ModeLost (include/midigenesis/qt/offline_watch.h:19) to the three stopped forms (FR-002, FR-003)
- [ ] T008 [US2] Fill the stopped reason from the route's network check (src/gui/ai_connection_wiring.cpp:170-175) and show the FR-004 stopped text; also the "program not found" tooltip (Edge Cases)

## Phase 5: Polish

- [ ] T009 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4597-header-ignores-cli.patch (skip the entry in T005): the T003 and T007 rows that choose the route turn red, and no other test; keep the CTest log beside it
- [ ] T014 Write and run the other plants beside T009, each with its CTest log: planted-4597-no-mode-refresh.patch (T013's connect left out; T007 scenario 3 red), planted-4597-mode-lost-as-chosen.patch (ModeLost shown as plain chosen; T007 unknown-mode row red), planted-4597-merged-with-claude.patch (Claude Code merged into the Claude entry; T003 FR-007 row red), planted-4597-path-in-tooltip.patch (the program path in the tooltip; T003 FR-005 row red); never in the repository
- [ ] T010 Join with MG-4598's tooltip change in src/shell/project_header.cpp:286 (one commit or ordered)
- [ ] T011 Run `ctest --preset agent-ninja-release -R "project_header" -j 8` and the studio suite through the test token; tick from that log only
- [ ] T012 Converge table (FR/SC to entry point, file:line, registered test name) for the outside converge

## Dependencies

T001 before T002; T002 before T005/T008/T013; tests before code; US2 after T005; T009 and T014 after all code.

## Parallel examples

T003, T004 and T007 in different files or test functions.

## Implementation strategy

MVP is US1; US2 follows in the same commit.
