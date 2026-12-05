# Tasks: Checks batch: round 3-5 research and the round 3 guides (MG-850, R6-274)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (preamble S5); every planted case is written before the check body it guards.

## Phase 1: Setup

- [ ] T001 Record `ctest --preset windows-msvc-release -N` names before the change in .autonomy/evidence/MG-850/ctest-names-before.txt
- [ ] T002 Create the batch helper header and source tools/repo_check/checks/r6_274_text.h and tools/repo_check/checks/r6_274_text.cpp (sections, cells, tables, findall, Python-compatible lower/strip, legacy register writer)

## Phase 2: Foundational

- [ ] T003 Port `load_register` to tools/repo_check/helpers/source_register.h (precedence: dir with register/ -> register; dir with header.json -> files; dir -> dir/sources.json; missing sources.json beside register/ -> register; else read the file; sources and feature_map ordered by the first number of the relative path)
- [ ] T004 Add a `source-register` dump option for parity (canonical JSON of the loaded register) inside tools/repo_check/checks/round5_research.cpp (`--dump-register`), used only by the parity run

## Phase 3: User Story 1 + 2 - checks in C++ with unchanged verdicts and planted cases (P1)

**Independent test**: the 15 batch names pass; parity on the current tree identical.

- [ ] T005 [P] [US2] Write the 20 Round 5 planted mutations (self-test) in tools/repo_check/checks/round5_research.cpp before the check body; `docs.round5_research_negative` fails until T006
- [ ] T006 [US1] Implement `round5-research` in tools/repo_check/checks/round5_research.cpp (`docs.round5_research_mg613`)
- [ ] T007 [P] [US2] Write the 24 Round 4 planted cases (20 note, 3 register mutations, missing note) in tools/repo_check/checks/round4_research.cpp
- [ ] T008 [US1] Implement `round4-research` in tools/repo_check/checks/round4_research.cpp (`docs.round4_research_mg583`)
- [ ] T009 [P] [US2] Write the Round 3 planted cases (35 seeded defects, missing note exit 2, live and clean passes) in tools/repo_check/checks/round3_research.cpp
- [ ] T010 [US1] Implement `round3-research` common rules and the MG-304..MG-308 profiles in tools/repo_check/checks/round3_research.cpp (`research.round3_mg304`..`research.round3_mg308`)
- [ ] T011 [P] [US2] Write the 48 guide planted cases (MG-572 12, MG-573 10, MG-574 8, MG-604 18) in tools/repo_check/checks/round3_guides.cpp
- [ ] T012 [US1] Implement `round3-guides` (schema, menus, keys, tests, trace, shots, links, flow, obsolete; `--tests-file`, `--ctest-json`, static scan) in tools/repo_check/checks/round3_guides.cpp
- [ ] T013 [US1] Write the CTest-list driver tests/repo_check/r6-274/guides_driver.cmake (execute_process ctest --show-only=json-v1, then mg_repo_check round3-guides --ctest-json; a failed listing prints `round3 guide MG-XXX: cannot list tests: ...` and fails)
- [ ] T014 [US1] Add `--plant DIR` to the four subcommands (planted roots for the parity run; legacy sources.json bytes as json.dumps(indent=2, ensure_ascii=False))
- [ ] T015 [US1] Build Release (`cmake --preset windows-msvc`, belownormal -j 8) and run each subcommand and self-test by hand on the current tree

## Phase 4: User Story 3 - parity before deletion (P1)

**Independent test**: governance.r6_repo_check_batch_parity passes; names diff empty; files gone.

- [ ] T016 [US3] Parity runner (out/mg850-parity/run.py, Python run once, not registered): Python script and subcommand on the current tree and every planted root; write .autonomy/evidence/MG-850/parity.md (full lines, home paths redacted) and tests/repo_check/parity/r6-274.json; reader parity (canonical JSON) included
- [ ] T017 [US3] Switch registrations: create tests/repo_check/batches/r6-274.cmake with the 15 names and old pass expressions; remove the moved add_test blocks and the round4/round5 includes from tests/governance/CMakeLists.txt; delete tests/round4_research.cmake, tests/round5_research.cmake, the four scripts and the three harnesses in the same commit
- [ ] T018 [US3] Re-configure, record names after in .autonomy/evidence/MG-850/ctest-names-after.txt and the diff in ctest-names.diff (must be empty)
- [ ] T019 [US3] Update references to deleted scripts that would break checks (inventory, docs outside docs/lab research-owned files) and report research-owned references

## Phase 5: Polish

- [ ] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(research\.round3_mg304|docs\.round4_research_mg583|docs\.round5_research_mg613|docs\.round5_research_negative|docs\.round4_guide_mg604|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 6
- [ ] T021 Run the named tests and all 15 batch names in windows-msvc-release; log to .autonomy/evidence/MG-850/named-tests.log
- [ ] T022 Core-release build and tests: skipped (B6, the lead gate covers); portability grep (no windows.h, cmd, powershell, system(), popen, CreateProcess) of the new files
- [ ] T023 Merge main, Release build, full Release ctest (-j 8, belownormal) to .autonomy/evidence/MG-850/full-release-ctest.log
- [ ] T024 Write .autonomy/evidence/MG-850/summary.md (command, exit code, log sha256, revision per evidence file); grep evidence for home paths
- [ ] T025 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final P9 report

## Dependencies

T001-T004 before Phase 3; within Phase 3 each [US2] case task precedes its implementation task; T014 after T006/T008/T010/T012; Phase 4 after Phase 3; Phase 5 last.

## Parallel examples

T005, T007, T009, T011 touch disjoint files and can be written in parallel.

## Implementation strategy

MVP: round5-research (smallest, self-test already in the check), then round4, round3, guides; parity and switch-over in one commit at the end.
