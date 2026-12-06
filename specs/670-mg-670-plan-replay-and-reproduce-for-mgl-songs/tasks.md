# Tasks: Plan replay and reproduce for MGL songs (MG-670, R6-009)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/replay.md, quickstart.md
**Tests**: required (preamble S5, test-first): `cli.r6_studio_reproduce_mgl`, `mcp.r6_plan_replay`.

## Phase 1: Setup

- [X] T001 Register `cli.r6_studio_reproduce_mgl` in tests/cli/CMakeLists.txt (Qt test `r6_studio_reproduce` in mg_qt_tests, MG_WS_EXE, MG_EXE and MG_R6_SONGS_DIR defines, RUN_SERIAL, TIMEOUT 600, offscreen, report env `MG_R6_STUDIO_REPRODUCE_REPORT`) and `mcp.r6_plan_replay` (program `r6_plan_replay_check` in mg_core_tests linking mg_mcp, argument the songs dir, PASS_REGULAR_EXPRESSION `r6_plan_replay_check: OK`, TIMEOUT 300); re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T002 Core replay API include/midigenesis/mgl/replay.h and src/mgl/replay.cpp: `replayPlan`, `smfTrackHashes`, `compareTracks`, `buildMatch` (Qt-free, no I/O)

## Phase 3: User Story 1 - Reproduce a plan file (P1)

- [X] T003 [P] [US1] cli test in tests/cli/studio/reproduce/test_r6_studio_reproduce.cpp: main-01..03 at seed 20261203 recorded with `midigenesis mgl compile --out` reproduce with `--recorded` and `--expect-sha256` (outcome reproduced, sha256 equal); a recorded SMF of seed 7 gives not_reproduced with listed tracks that really differ; no expectation gives not_compared; two fresh `midigenesis_ws` processes with `--clock` give byte-identical stdout; invalid plan 4/5; bad hash 2; recorded file missing 3, not SMF 4; report written
- [X] T004 [US1] Studio command `reproduce` in src/cli/studio_reproduce.cpp (file mode, expectations, outcome, catalog record with outcomes); option forwarding `recorded`, `expect-sha256` -> `expect_sha256` and `addReproduceCommand` in studio_core.h/.cpp and studio_commands.cpp

## Phase 4: User Story 2 - Stored workspace plan (P2)

- [X] T005 [P] [US2] cli test: a workspace imported from main-02 with seed 20261203 reproduces (`build_match` same, seed 20261203); a song imported from the recorded MIDI (no plan) exits 2 `studio.usage.plan`; malformed `--revision` exits 2
- [X] T006 [US2] Workspace mode in src/cli/studio_reproduce.cpp (attached plan, stored seed, stored score SMF as recorded, revision provenance and build match)

## Phase 5: User Story 3 - MCP plan.replay (P3)

- [X] T007 [P] [US3] mcp check in tests/cli/studio/reproduce/plan_replay_mcp_check.cpp: `plan.replay` through `tools/call` equals `mgl::replayPlan` (SMF and track hashes) for main-01..03; expected-hash mismatch gives not_reproduced; invalid source gives ok false with diagnostics; the tool is read_only; compareTracks units (differs, missing, extra) and buildMatch units (same, different with a planted compiler, unknown)
- [X] T008 [US3] Tool `plan.replay` in src/mcp/mgl_tools.cpp; regenerate docs/mcp/tool-catalog.md and tests/fixtures/mcp/interop/tools.catalog.txt

## Phase 6: Polish

- [X] T009 Regenerate docs/lab/reference/cli/command-catalog.md; list `reproduce` in docs/cli/README.md
- [X] T010 Test-count check: `ctest -N -R "^(cli\.r6_studio_reproduce_mgl|mcp\.r6_plan_replay)"` reports Total Tests: 2
- [X] T011 Run the named tests plus `^(core|cli|governance)\.r6_studio` and `^mcp\.` in Release
- [X] T012 Merge main, rebuild, full Release ctest once for the group (lead's group rule)
- [X] T013 Evidence under .autonomy/evidence/MG-670/ (report, logs, revision); core-release build/tests by the lead's gate (B6)
- [X] T014 Checklist count 0 and report (P9)

## Dependencies

T001 -> T002 -> US1 (T003 before T004) -> US2 (T005 before T006) -> US3 (T007 before T008) -> Polish.
