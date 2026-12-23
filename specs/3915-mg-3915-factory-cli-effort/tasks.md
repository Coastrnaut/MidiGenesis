# Tasks: The factory passes the arm's effort to Claude Code, or refuses (MG-3915)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/effort-control.md, quickstart.md
**Tests**: requested (spec SC-003): `cli.factory_cli_effort`.

## Phase 1: Setup

- [X] T001 Spec folder and .specify/feature.json point to specs/3915-mg-3915-factory-cli-effort (the lead binds the id in .autonomy/ledger.json)

## Phase 2: Foundational

- [X] T002 [P] Add `CliOptionalSupport::effortLevels` and `cliEffortLevels()` (levels on the `--effort` line or the next, in parentheses; only low, medium, high, xhigh, max; CRLF reads the same) in include/midigenesis/ai/claude_cli.h and src/ai/provider/claude_cli_args.cpp
- [X] T003 [P] Reserve `CLAUDE_CODE_EFFORT_LEVEL` in `buildCliEnvironment` so extra variables cannot add it, in src/ai/provider/claude_cli_args.cpp
- [X] T004 Add `CliProgram::helpRead` and `CliStudioRoute::probeHelp()` (local `--help`, same live-call refusal and 10 s / 20 s limits as the version probe; fills support.effort and effortLevels only, support.maxTurns unchanged); `findProgram` calls it, in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp
- [X] T005 [P] Fake help lists `--effort <level>` and "(low, medium, high, xhigh, max)" on the next line as 2.1.355; `FAKE_CLAUDE_HELP` = no_effort | no_level | empty | fail, in tests/tools/fake_claude_cli.cpp

## Phase 3: User Story 1 - an effort arm's cells carry the effort (P1)

**Independent test**: high, xhigh and max cells through `factory run` with the fake; argv and record read back.

- [X] T006 [US1] For the fake route, probe the fake's help when the arm names an effort (pass `FAKE_CLAUDE_HELP` through), in src/cli_ws/factory_host.cpp
- [X] T007 [P] [US1] Cell record field `effort`: "the level passed, \"\" when effort_control is not \"passed\"", in src/qt/claude_cli_provider.cpp
- [X] T008 [US1] Test: the exact full argument list for high, xhigh, max (printed), exactly one `--effort`, the only difference from the no-effort arm; request, system and plan hashes unchanged; record effort_control "passed" and the level; high and max argv_sha256 differ; no effort passes none, in tests/cli/factory/test_factory_cli_effort.cpp and tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - an unsupported effort is never sent silently (P1)

- [X] T009 [US2] Refuse with `factory.cli_effort_unavailable` (reasons: could not be read, does not list --effort, does not list that level) before consent and any send, in src/cli_ws/factory_host.cpp
- [X] T010 [US2] Test: planted no_effort, no_level (xhigh, max), empty, fail refuse with zero sends; a listed level under no_level is sent; an arm without effort under fail runs, in tests/cli/factory/test_factory_cli_effort.cpp

## Phase 5: User Story 3 - no other path carries the effort (P2)

- [X] T011 [US3] Test: a planted parent `CLAUDE_CODE_EFFORT_LEVEL` is absent from the fake's recorded child environment; `buildCliEnvironment` drops it from parent and extra, in tests/cli/factory/test_factory_cli_effort.cpp

## Phase 6: Polish

- [X] T012 Build the drop targets through the critical build token (-j 5): midigenesis_ws, mg_qt_tests, mg_core_tests, mg_studio_tests and the other drop programs
- [X] T013 Targeted tests: `cli.factory_cli_effort` plus the factory, claude_cli, cli_send, usage_reader and proof_d suites (test pool, groups side by side)
- [X] T014 Publish MidiGenesis-tmp/build-proto-<sha> with SHA256SUMS and a README naming the commit range since add1430e30 and the test that prints the full argument list; update build-proto-LATEST.txt; push integ/music-drop-3907

## Dependencies

T002-T005 before T006-T011; T012 after all code; T013 after T012; T014 after T013. US1, US2, US3 share one test file, so their test tasks are sequential.

## Strategy

MVP is US1 + US2 together (Music needs both); US3 is a test of an existing rule plus one reserved name.

## Results

- Code 78665c5bff and 9ee2d6c421; test fix 8b394ac43a (a replied cell may leave the run paused for its after-send
  reading, exit 4; the factory's system text travels on stdin per MG-3719, so there is no --system-prompt argument and
  the stdin hash covers both request and system bytes).
- Build: the drop targets through the critical token at -j 5, rc 0.
- cli.factory_cli_effort passed (9.9 s): high, xhigh and max each send exactly one `--effort <level>` immediately after
  `--strict-mcp-config`, and that pair is the only difference from the no-effort list. The planted no_effort, no_level
  (xhigh and max), empty and fail listings refuse with zero sends.
- Targeted run: 70 of 71 passed. The failure, governance.r6_test_honesty, is the same 23 build-scope defects as drop
  add1430e30.
- Drop: C:/GIT/MidiGenesis-tmp/build-proto-8b394ac43a (SHA256SUMS verified, 121 files); integ/music-drop-3907 pushed.

## Phase 7: Convergence

Re-check 2026-12-22 (C:/GIT/MidiGenesis-tmp/spec-handover/recheck-batch-o.md, part MG-3915). Table: requirement, code, assertion, gap.

| Item | Code | Assertion | Gap |
|---|---|---|---|
| FR-001 | src/qt/cli_studio_route.cpp findProgram -> probeHelp | tests/qt/test_claude_cli_live_guard.cpp findProgramFillsEffortSupport (new, not run) | partial (G2): T017 |
| FR-002 | probeHelp fills effort only | none for max-turns | partial: T018 |
| FR-003, US2/1, US2/2 | src/cli_ws/factory_host.cpp refusal; src/ai/factory/factory_interleave.cpp pre-check of every open run (new) | test_factory_cli_effort.cpp: run cases; rerun, before-consent, mixed interleave (new, not run) | partial (G1, G3): T015, T016 |
| FR-004, SC-001, US1/1 | src/ai/provider/claude_cli_args.cpp | test_factory_cli_effort.cpp high/xhigh/max lists | none |
| FR-005, US1/3 | src/qt/claude_cli_provider.cpp | effort_control asserted; empty `effort` not | partial: T019 |
| FR-006, US3/1 | buildCliEnvironment | child env and unit check | none |
| FR-007 | tests/tools/fake_claude_cli.cpp | planted modes | none |
| FR-008, US1/4 | no plan change | request hash only | partial: T020 |
| SC-002 | as FR-003 | planted modes through run; rerun, interleave, before consent (new) | partial: T016 |
| SC-003, SC-004 | - | targeted suites | not run on the fix: T022 |
| contract | - | docs/cli/README.md | missing: T021 |

- [X] T015 Build and verify that `factory interleave` resolves every run with a cell still to send before its first position, so a refused arm stops the interleave with zero sends in every run (src/ai/factory/factory_interleave.cpp), per FR-003, US2/2 (partial)
- [X] T016 Pass the new refusal cases in tests/cli/factory/test_factory_cli_effort.cpp: rerun refused, refused before consent (not consent.required), mixed interleave (high listed, max not) refused for run b with zero sends, per FR-003, SC-002, US2/1 (partial)
- [X] T017 Pass findProgramFillsEffortSupport in tests/qt/test_claude_cli_live_guard.cpp: on the real findProgram path, helpRead true, effort true, levels low..max; a listing without --effort leaves effort off, per FR-001 (partial)
- [X] T018 Add `--max-turns` to the planted help of findProgramFillsEffortSupport and assert support.maxTurns stays false, per FR-002 (partial)
- [X] T019 Assert that the no-effort cell record holds `effort` "" in tests/cli/factory/test_factory_cli_effort.cpp, per FR-005, US1/3 (partial)
- [X] T020 Assert that the plan sha256 of each effort arm equals the no-effort arm's, in tests/cli/factory/test_factory_cli_effort.cpp, per FR-008, US1/4 (partial)
- [X] T021 Document factory.cli_effort_unavailable (three reasons; run, rerun and interleave; before consent; interleave checks every run first) and the record field `effort` in docs/cli/README.md, per contracts/effort-control.md (missing)
- [X] T022 Build the drop targets at -j 5 through the reserved token and run cli.factory_cli_effort, test_claude_cli_live_guard, core.factory_interleave and the factory, claude_cli, cli_send and usage_reader suites, per SC-003, SC-004 (partial)

Convergence results (2026-12-22, fix/mg-3915-converge on 512f3d6169, logs in C:/GIT/MidiGenesis-tmp/mg3915-logs):
- Own tests: core.factory_interleave, test_claude_cli_live_guard (findProgramFillsEffortSupport), cli.factory_cli_effort:
  "100% tests passed out of 3".
- Planted proof for G1 (the pre-check loop skipped): cli.factory_cli_effort failed with "interleave: refused with
  factory.cli_effort_unavailable for run b" and "interleave: zero sends in either run (none of run a's cells went out)";
  reverted and rebuilt.
- Area run (factory, claude_cli, cli_send, usage_reader, send_guard, proof_d, interface_index, r6_test_honesty, MCP
  catalog): "100% tests passed out of 71".
