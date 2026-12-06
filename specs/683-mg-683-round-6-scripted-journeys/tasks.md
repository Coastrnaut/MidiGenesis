# Tasks: Round 6 scripted journeys (MG-683)

**Input**: specs/683-mg-683-round-6-scripted-journeys/ (spec.md, plan.md, research.md, data-model.md, contracts/journeys.md, quickstart.md)
**Tests**: test-first; the named test is `cli.r6_journeys`.

## Phase 1: Setup

- [ ] T001 Create tests/journeys/r6/ with goldens/ and a README.md stating what runs, the inputs and the `-DUPDATE_GOLDENS=ON` switch (tests/journeys/r6/README.md)

## Phase 2: Foundational

- [ ] T002 Write the script skeleton in tests/journeys/r6/journeys.cmake: argument checks (WS, MCP, LEGACY, REPO, WORK), work folder reset, helpers to run a command with a fixed clock, parse the `mg.studio.cli/1` envelope with string(JSON), append summary lines and transcript lines, and stop on an unexpected exit naming journey and step
- [ ] T003 Register `cli.r6_journeys` in tests/cli/CMakeLists.txt (arguments from target files, PASS_REGULAR_EXPRESSION "r6_journeys: OK", TIMEOUT 600, Qt bin on PATH as the other studio CLI tests), and run it to see it fail before goldens exist (test-first)

## Phase 3: User Story 1 - command-line journey (P1)

**Independent test**: the cli part passes alone against goldens/cli.txt.

- [ ] T004 [US1] Workspace A steps a-create .. a-song-mgproj (create, info, plan lint, plan apply against head, snapshot song.mid, adherence, screen, reproduce, snapshot song.mgproj) in tests/journeys/r6/journeys.cmake
- [ ] T005 [US1] Step a-export-report: legacy `midigenesis export song.mgproj --dir OUT --name song --no-audio` and the export_report.json summary (exists, item count) in tests/journeys/r6/journeys.cmake
- [ ] T006 [US1] Workspace B steps b-create .. b-info-after (offline compose seed 7 rounds 0, branch list, info, promote dry run, promote, info; assert main content hash equals the proposal hash and provider calls 0) in tests/journeys/r6/journeys.cmake
- [ ] T007 [US1] Generate tests/journeys/r6/goldens/cli.txt with `-DUPDATE_GOLDENS=ON`, review every line (outcomes pass/clear/reproduced, exit 0) and commit it

## Phase 4: User Story 2 - MCP journey (P1)

**Independent test**: the mcp part passes alone against goldens/mcp.txt.

- [ ] T008 [US2] MCP request-file helper and the three server phases on workspace C (m-info, m-lint, m-replay, m-compose; m-branches; m-promote-preview, m-promote, m-info-after) in tests/journeys/r6/journeys.cmake
- [ ] T009 [US2] Cross-path assertions: m-replay plan_sha256 and smf_sha256 equal a-reproduce's; m-compose proposal hash equals b-compose's; every provider_calls 0 (tests/journeys/r6/journeys.cmake)
- [ ] T010 [US2] Generate and review tests/journeys/r6/goldens/mcp.txt

## Phase 5: User Story 3 - broken journey detected (P2)

- [ ] T011 [US3] Line-by-line comparison naming journey, step and field; self-test with one planted changed value in a copy of the cli golden on every run; UPDATE_GOLDENS writes and prints `goldens updated`, otherwise goldens are never written (tests/journeys/r6/journeys.cmake)
- [ ] T012 [US3] Success line per contracts/journeys.md with step counts, cross-path 3/3, provider calls 0, self-test 1/1

## Phase 6: Polish

- [ ] T013 Build through the token and run `ctest -R "^cli\.r6_journeys$"` twice (stable goldens), plus `^(governance|docs)\.`; record results in quickstart.md
- [ ] T014 Check the transcripts hold no home path and no credentials (specs/683-mg-683-round-6-scripted-journeys/quickstart.md evidence)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T007) -> US2 (T008-T010, needs a-reproduce and b-compose values) -> US3 (T011-T012) -> Polish. All tasks touch journeys.cmake, so none run in parallel.

## Implementation strategy

MVP is US1 (command-line journey with goldens); US2 adds the MCP path and cross-path checks; US3 hardens the failure reporting.
