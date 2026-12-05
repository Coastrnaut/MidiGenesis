# Tasks: Checks batch: research register, source register and research review

**Input**: Design documents from `specs/854-mg-854-checks-batch-research-register-source-register-a/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (preamble S5, test-first). Named tests: governance.research_register,
governance.source_register_duplicates, research.review_gate, governance.protocol,
governance.r6_repo_check_batch_parity; preserved names governance.source_register_negative,
research.review_gate_negative, governance.protocol_negative.

## Phase 1: Setup

- [ ] T001 Record the `ctest --preset windows-msvc-release -N` names before the change in .autonomy/evidence/MG-854/ctest-names-before.txt
- [ ] T002 Merge main and confirm tools/repo_check/helpers/source_register.h (MG-850) is present in the slot

## Phase 2: Foundational

- [ ] T003 Write the planted-case lists of the four harnesses (39 research register, 23 fixtures + 19 harness cases + 2 git cases source register, 20 review, 25 protocol) as `cases()` tables first, with the self-test entry points of tools/repo_check/checks/research_register.cpp, source_register.cpp, research_review.cpp and protocol.cpp returning failures (red) before the check bodies exist; record the red run in .autonomy/evidence/MG-854/red-planted.log

## Phase 3: User Story 1 - checks run in C++ with unchanged verdicts (P1)

**Independent test**: the four live-tree tests pass and parity current-tree cases are equal.

- [ ] T004 [P] [US1] Implement `research-register` (check, Markdown drift, last Round 6 id from the id map, `--file`, `--register`, exit 2 messages) in tools/repo_check/checks/research_register.cpp
- [ ] T005 [P] [US1] Implement `source-register` (JSONL, legacy and folder records, check_records, Markdown view rules, DOI/arXiv/title keys, text and JSON output, `--strict`, stderr usage/io errors) in tools/repo_check/checks/source_register.cpp
- [ ] T006 [P] [US1] Implement `research-review` (fields, count, inventory, cocreation, plan-source, decision, sections, clearance, summary) in tools/repo_check/checks/research_review.cpp
- [ ] T007 [P] [US1] Implement `protocol check|freeze|manifest` (versions, prompts, holdout and leaks, human evidence, human-study status, freeze index rewrite, manifest rules, error exits) in tools/repo_check/checks/protocol.cpp
- [ ] T008 [US1] Re-run `cmake --preset windows-msvc`, build windows-msvc-release and run each subcommand on the live tree beside its Python original

## Phase 4: User Story 2 - negative tests still catch every planted defect (P1)

**Independent test**: the four negative/self-test registrations pass and every planted case is rejected.

- [ ] T009 [P] [US2] Complete the research register self-test (live check + 39 cases, TempTree file cases) in tools/repo_check/checks/research_register.cpp
- [ ] T010 [P] [US2] Complete the source register self-test (23 fixtures, directory layout, legacy beside, JSON output, Markdown files, CRLF, io/usage errors, reader agreement, canonical files) in tools/repo_check/checks/source_register.cpp
- [ ] T011 [P] [US2] Write the merge driver (self-test, union-merge damage repo, add/add conflict repo) in tests/repo_check/r6-278/merge_driver.cmake
- [ ] T012 [P] [US2] Complete the review self-test (20 mutations) in tools/repo_check/checks/research_review.cpp
- [ ] T013 [P] [US2] Complete the protocol self-test (25 TempTree cases incl. freeze) in tools/repo_check/checks/protocol.cpp
- [ ] T014 [US2] Add `--plant DIR` to the four subcommands (one folder per planted case)

## Phase 5: User Story 3 - parity proven before the Python files go (P1)

**Independent test**: governance.r6_repo_check_batch_parity passes; names identical; old files gone.

- [ ] T015 [US3] Run the parity runner (out/mg854-parity/run.py, not committed) over the live tree and every planted case; write .autonomy/evidence/MG-854/parity.md and tests/repo_check/parity/r6-278.json (0 differences required)
- [ ] T016 [US3] In one commit: add tests/repo_check/batches/r6-278.cmake with the 7 registrations, remove the old registrations from tests/governance/CMakeLists.txt, delete tests/round3_research.cmake and its include, delete the 4 scripts, the 4 harnesses and scripts/source_register_replay.py, update the .gitattributes comment and the protocol docs' freeze command
- [ ] T017 [US3] Re-configure, record names after in .autonomy/evidence/MG-854/ctest-names-after.txt and the empty diff in ctest-names.diff
- [ ] T018 [US3] Confirm `git ls-files` lists none of the replaced files and grep scripts/ and tests/ for imports of the deleted modules (0 hits)

## Phase 6: Polish

- [ ] T019 Portability grep of the new files (no windows.h, Win32, COM, cmd, powershell) into .autonomy/evidence/MG-854/portability.log
- [ ] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.research_register|governance\.source_register_duplicates|research\.review_gate|governance\.protocol|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 5
- [ ] T021 Run the named tests and the three preserved negative tests (named-tests.log); core-release build/tests skipped (B6, the gate covers)
- [ ] T022 Merge main, Release build, full Release ctest (-j 8, below normal) into full-release-ctest.log
- [ ] T023 Write .autonomy/evidence/MG-854/summary.md (command, exit code, log sha256, revision per log; no home paths)
- [ ] T024 Checklist count 0 for every file under checklists/ and the final P9 report

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish. Within US1 and US2 the four check files are independent ([P]).

## Implementation strategy

MVP is US1 (the live-tree verdicts); US2 restores the negative strength; US3 deletes the old files only after parity.
