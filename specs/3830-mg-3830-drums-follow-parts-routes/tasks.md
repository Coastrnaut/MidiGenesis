# Tasks: Drums that follow the parts in the tools and the window

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/routes.md, quickstart.md

## Phase 1: Setup

No task: the rule and its request field exist (MG-2073).

## Phase 2: Foundational

No task.

## Phase 3: User Story 1, the window (P1)

**Independent test**: `backlog.cap_0477c.drums_follow_parts_routes_window`

- [X] T001 [US1] Write the window test in tests/gui/test_provider_entrypoints.cpp, slot `drumsFollowPartsReachesEverySong`: switch off by default with a spoken name and keyboard focus; for the offline, local-model and cloud-model ways (mock adapters) the stored request has the rule on and the song's notes equal the engine's song for that stored request and differ from the same request without the rule; off gives no key; the text sent and the number of requests are the same with and without the rule. Register it in tests/qt/CMakeLists.txt.
- [X] T002 [US1] Add the check box "Drums follow the other parts" (`wizardDrumsFollowParts`, off, not remembered) to `CompositionWizard` in src/gui/panels.h and src/gui/panels.cpp and set the field in `request()`.
- [X] T003 [US1] Give the two model-planned compose functions in src/gui/mainwindow.h and src/gui/mainwindow.cpp a last parameter `drumsFollowParts = false`, set it on the request made from the plan, and pass the switch from the Compose action.

## Phase 4: User Story 2, the tool (P1)

**Independent test**: `backlog.cap_0477c.drums_follow_parts_routes`

- [X] T004 [P] [US2] Write tests/core_standalone/drums_follow_parts_tool_check.cpp: tool drafts with and without the field against the engine's song (track, start, pitch); planted route that ignores the switch is caught; false equals absent; a value that is not true or false is refused with no new branch; main untouched; the result note. Register it in tests/revision_route.cmake.
- [X] T005 [US2] Add the input `drums_follow_parts` ("true or false; anything else is refused by the input check") to `song.compose_draft` in src/mcp/tools/song_workspace_tools.cpp, set the field and extend the result note.

## Phase 5: Polish

- [X] T006 [P] Name both routes in docs/mcp/README.md, docs/cli/README.md, docs/guides/ai-composer.md and docs/guides/engines.md.
- [X] T007 Add both test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv where that list needs them.
- [x] T008 Build, regenerate the schema hash of `song.compose_draft` in tests/cli/studio/toolsafety/census.golden.json and any generated reference that names it, and check the interface index. Done 2026-12-21: schema hash 6b45b14e... to 35c68b5c...; interface index 0 defects.
- [x] T009 Run both feature tests, `core.revision_route_compose`, the MCP, studio and command-line suites, and quickstart.md. Done 2026-12-21: all three pass; the CLI, MCP, studio, catalogue, engine and replay tests pass (629 tests, one skipped: mcp.export_musicxml_xsd).

## Dependencies

T001 before T002 and T003; T004 before T005; the two stories are independent; T008 after T002, T003 and T005; T009 last.

## Parallel example

T001 to T003 and T004 to T005 touch different files.

## Implementation strategy

Either story alone is a usable step; both are needed for AC-1.
