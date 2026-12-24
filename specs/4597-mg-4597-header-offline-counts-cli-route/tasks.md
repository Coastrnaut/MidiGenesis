# Tasks: The header's offline line counts the Claude Code route (MG-4597)

**Tests**: required (FR-006, SC-001..SC-003), written first and seen red. Boxes ticked only from the implementer's own logs, by hand.

## Phase 1: Setup (owner gate)

- [ ] T001 Record the owner's yes for the FR-004 label and tooltips (with time) in specs/4597-mg-4597-header-offline-counts-cli-route/spec.md; build nothing shown before it

## Phase 2: Foundational

- [ ] T002 Add the Claude Code badge and its label to include/midigenesis/shell/project_header.h:39-40 and src/shell/project_header.cpp (providerBadgeLabel), with a stopped reason field on HeaderProvider

## Phase 3: User Story 1 - The header tells me Claude Code is in use (P1)

**Independent Test**: tests/gui/test_project_header.cpp, offscreen window, settings file with the route chosen.

- [ ] T003 [P] [US1] Write the four story 1 scenarios as tests in tests/gui/test_project_header.cpp (chosen alone, not chosen, chosen with Claude, untick; no path, program location or account in text, tooltip or accessible name, FR-005); see them red
- [ ] T004 [P] [US1] Write a text-builder test that an entry with the new badge never yields "Offline" or "nothing is sent" in tests/core_standalone/shell_header_check.cpp
- [ ] T005 [US1] In src/gui/project_header_bar.cpp:85-107 add the entry when the studio's Claude Code route is chosen (findStudioAiConnection, AiConnectionWiring::cliRoute())
- [ ] T006 [US1] Connect the route's settings change (AiSettingsPage::settingsChanged) to ProjectHeaderBar::refresh beside src/gui/project_header_bar.cpp:75-79

## Phase 4: User Story 2 - The header says when Claude Code is stopped (P2)

- [ ] T007 [P] [US2] Write the Offline-mode and Local-only tests in tests/gui/test_project_header.cpp; see them red
- [ ] T008 [US2] Fill the stopped reason from the route's network check (src/gui/ai_connection_wiring.cpp:170-175) and show the FR-004 stopped text; also the "program not found" tooltip (Edge Cases)

## Phase 5: Polish

- [ ] T009 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4597-header-ignores-cli.patch (skip the entry in T005); only the T003 "chosen alone" test turns red
- [ ] T010 Join with MG-4598's tooltip change in src/shell/project_header.cpp:286 (one commit or ordered)
- [ ] T011 Run `ctest --preset agent-ninja-release -R "project_header" -j 8` and the studio suite through the test token; tick from that log only
- [ ] T012 Converge table (FR/SC to entry point, file:line, registered test name) for the outside converge

## Dependencies

T001 before T002; T002 before T005/T008; tests before code; US2 after T005.

## Parallel examples

T003, T004 and T007 in different files or test functions.

## Implementation strategy

MVP is US1; US2 follows in the same commit.
