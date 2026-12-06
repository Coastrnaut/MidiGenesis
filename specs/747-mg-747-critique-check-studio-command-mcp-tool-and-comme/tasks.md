# Tasks: Critique-check studio command, MCP tool and commentary guard (MG-747, R6-159)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/critique-check.md
**Tests**: required (test-first): `core.r6_commentary_guard`, `cli.r6_critique_check`, `mcp.r6_critique_check`.

## Phase 1: Setup

- [X] T001 Confirm MG-723/741 code from feat/mg-721-741-stats-critique is merged (critique_check.h, critique_check_match.h) and note the divergence in the implement commit
- [X] T002 Create the fixture folder tests/r6/critique/check/ with facts.json (one MG-701 per-song shape: metric, located facts, sections), faithful.txt, planted.txt (one contradicted number, one unknown metric, two supported), planted.json ({"text": ...}) and README.md

## Phase 2: Foundational (guard API, blocks all stories)

- [X] T003 Declare the guard API in include/midigenesis/orchestration/critique_check_guard.h: CritiqueCheck {statements, matches, counts, outcome}, checkCritique(text, facts) with guard-level located-fact ordering (plan D2), critiqueCheckJson (schema mg.critique.check/1, canonical), markCritique(text, check) (" [contradicted: <reason>]" / " [unsupported: <reason>]" after the statement end), critiqueFactsFromScore(score, report) (plan D3)

## Phase 3: User Story 3 - commentary guard (P1, core first)

- [X] T004 [US3] Write tests/r6/critique/check/guard_check.cpp (core.r6_commentary_guard): planted contradicted/unsupported marked and counted, supported bytes identical, faithful commentary unmarked, unknown metric unsupported not removed, listening commentary rejected without a guard block, critic diff expected claims labelled, located-fact ordering, empty text, byte identity across runs; register in tests/core/CMakeLists.txt
- [X] T005 [US3] Implement src/orchestration/critique_check_guard.cpp (checkCritique, critiqueCheckJson, markCritique, critiqueFactsFromScore via registryReport and the critic findings)
- [X] T006 [US3] Add CriticReport.commentaryCheck and diffCheck in include/midigenesis/orchestration/independent_critic.h and call the guard in src/orchestration/independent_critic.cpp after the listening rejection; serialise `commentary_check` only when commentary is non-empty and `diff_check` only when a diff was accepted
- [X] T007 [US3] Record `commentary_check` counts {supported, contradicted, unsupported, not_checkable} in the `studio critique run` payload in src/cli/studio_critique.cpp

## Phase 4: User Story 1 - studio critique check (P1)

- [X] T008 [US1] Write tests/r6/critique/check/r6_critique_check.cmake (cli.r6_critique_check): all_supported and unsupported_present on the fixtures, JSON input equals text input, song mode through --input lists facts, exit 3/4/2 cases (missing file, bad facts JSON, no or two fact sources, file over 1 MiB), two runs byte-identical, one `studio run --script` line running the check (FR-003), golden tests/r6/critique/check/golden-check.json; register in tests/cli/CMakeLists.txt
- [X] T009 [US1] Implement src/cli/studio_critique_check.cpp (`critique check`, songOptional, catalog record, error codes studio.usage.critique_check / studio.io.critique / studio.io.facts / studio.parse.critique / studio.parse.facts); declare addCritiqueCheckCommand in src/cli/studio_core.h and register it in src/cli/studio_commands.cpp; add the error codes to the studio error-code table if it lists families explicitly

## Phase 5: User Story 2 - MCP tool (P1)

- [X] T010 [US2] Write tests/r6/critique/check/critique_check_mcp_check.cpp (mcp.r6_critique_check): tools/call evaluate.critique_support equals checkCritique on the fixtures, read-only registration, absent from every roleToolSets() entry, missing critique gives a schema error; register in tests/cli/CMakeLists.txt (links mg_mcp)
- [X] T011 [US2] Implement src/mcp/critique_check_tools.cpp (registerCritiqueCheckTools: input critique + facts or target; output the studio fields) and call it from src/mcp/tool_registry.cpp

## Phase 6: Polish

- [X] T012 Update goldens and catalogs touched by the new command and tool through their one update path (studio catalog, MCP tool census, audit coverage map) and docs/cli reference where a test requires it
- [X] T013 Test-count check: `ctest -N -R "^(cli\.r6_critique_check|mcp\.r6_critique_check|core\.r6_commentary_guard)"` lists 3; run them (agent-ninja-release)
- [X] T014 Write evidence under .autonomy/evidence/MG-747/ (command, exit code, log sha256, revision); checklist count 0

## Dependencies

T001-T003 -> US3 (T004-T007) -> US1 (T008-T009) and US2 (T010-T011) in either order -> T012-T014. Tests precede their
implementation within each story. [P] none: the stories share studio_core.h/CMake files.

## Implementation strategy

MVP = the guard with its core test (US3 core), then the CLI front end, then MCP.

## Phase 7: Convergence

- [X] T015 State in spec.md FR-011/SC-004 that the `result` member is byte-identical across runs (the envelope revision id of a song import is per run) and add a song-mode (`--input`) repeat check comparing `result` to tests/r6/critique/check/r6_critique_check.cmake per FR-011 (partial)
