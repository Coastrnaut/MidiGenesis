# Tasks: Checks batch: UX glossary, trust language, task analysis, journeys and task success (MG-846, R6-270)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/subcommands.md, quickstart.md
**Tests**: required (preamble S5). Each check's planted cases are written first and run red against a stub `run`
(returning 0) before the port is implemented.

## Phase 1: Setup

- [x] T001 Configure the slot (`cmake --preset windows-msvc`), build Release, record `ctest -N` names before the switch in .autonomy/evidence/MG-846/ctest-names-before.txt
- [x] T002 Add batch-local Python-semantics helpers in tools/repo_check/checks/pystyle.h (strip/strip chars, split, repr of str/list, Python whitespace, universal-newline read, code point truncation, Python truthiness and numeric equality for JSON)

## Phase 2: Foundational

- [x] T003 Add the shared glossary declarations in tools/repo_check/checks/ux_glossary.h (parse glossary, avoided words, find avoided) used by ux-glossary and ux-trust

## Phase 3: User Story 2 - planted defects detected (P1, test-first)

Independent test: `ctest -R "^(ux\.glossary_negative|ux\.trust_language_negative|ux\.task_analysis_negative|governance\.keyboard_journey_negative|usability\.task_success_checker)$"`

- [x] T004 [P] [US2] Write the 16 planted cases of test_ux_glossary_check.py as the selfTest of tools/repo_check/checks/ux_glossary.cpp; run red against a stub run
- [x] T005 [P] [US2] Write the 24 planted cases of test_ux_trust_check.py as the selfTest of tools/repo_check/checks/ux_trust.cpp (mutate messages.json, render, check); run red
- [x] T006 [P] [US2] Write the 13 planted cases of test_task_analysis_check.py as the selfTest of tools/repo_check/checks/task_analysis.cpp; run red
- [x] T007 [P] [US2] Write the baseline plus 16 plants of the old keyboard self-test as the selfTest of tools/repo_check/checks/keyboard_journey.cpp; run red
- [x] T008 [P] [US2] Write the fixture self-test (`--selftest DIR`, 14 cases on tests/fixtures/usability) in tools/repo_check/checks/task_success.cpp; run red

## Phase 4: User Story 1 - same verdicts under the same names (P1)

Independent test: `ctest -R "^(ux\.glossary|ux\.trust_language|ux\.task_analysis|governance\.keyboard_journey|usability\.autonomous_record|usability\.collaborative_record)$"`

- [x] T009 [P] [US1] Port ux_glossary_check.py run logic into tools/repo_check/checks/ux_glossary.cpp (sections, terms, mapping, relationships, workflows, label contexts; same lines and summary)
- [x] T010 [P] [US1] Port ux_trust_check.py check and render into tools/repo_check/checks/ux_trust.cpp (render output byte-identical, Python note kept for parity)
- [x] T011 [P] [US1] Port task_analysis_check.py into tools/repo_check/checks/task_analysis.cpp (--doc, --inventory)
- [x] T012 [P] [US1] Port keyboard_journey_check.py into tools/repo_check/checks/keyboard_journey.cpp
- [x] T013 [P] [US1] Port task_success_check.py into tools/repo_check/checks/task_success.cpp (REPORT, --require, --record, --require-acceptance)
- [x] T014 [US1] Re-configure, build mg_repo_check Release; every self-test green (`mg_repo_check self-test`) and each subcommand passes the current tree

## Phase 5: User Story 3 - parity recorded, Python files gone (P2)

Independent test: `ctest -R "^governance\.r6_repo_check_batch_parity$"`; `git ls-files` of the eight files is empty.

- [x] T015 [US3] Write the throwaway parity driver under out/mg846/ (gitignored) that replays the harness mutations into out/mg846/ trees and runs Python and C++ side by side; write .autonomy/evidence/MG-846/parity.md (home paths redacted) and tests/repo_check/parity/r6-270.json
- [x] T016 [US3] Register the 16 tests in tests/repo_check/batches/r6-270.cmake; remove the old registrations from tests/round3_ux.cmake, tests/governance/CMakeLists.txt and tests/usability.cmake; point tests/usability/task_success_smoke.cmake at `mg_repo_check task-success`; delete scripts/{ux_glossary,ux_trust,keyboard_journey,task_success}_check.py and tests/scripts/test_{ux_glossary,ux_trust}_check.py in the same commit
- [x] T017 [US3] Switch ux-trust's render note to the subcommand, regenerate docs/lab/engineering/rounds/round3/ux/trust-language.md with `mg_repo_check ux-trust render`, update docs prose naming the old commands (glossary.md, task-analysis.md, keyboard-journey.md, records/README.md, task-success.md, messages.json note); record the post-switch current-tree runs in parity.md
- [x] T018 [US3] After main contains MG-845: switch ux.task_analysis(_negative) and delete scripts/task_analysis_check.py and tests/scripts/test_task_analysis_check.py in one commit (done in the switch commit d20b3b80e: main already contained MG-845)
- [x] T019 [US3] Re-configure; record `ctest -N` names after in ctest-names-after.txt and the diff in ctest-names.diff (must be empty); write ls-files.txt

## Phase 6: Polish and verification

- [x] T020 Portability scan of the new files (no windows.h, Win32, COM, cmd, powershell, process start) recorded in .autonomy/evidence/MG-846/portability.txt
- [x] T021 Merge main (commit at once), configure, build Release, test-count check `ctest -N -R "<section regex>"` = 8 (anchored with `$`: 8; the unanchored form also lists the 3 `_negative` tests, 11)
- [x] T022 Run the named tests and the 16 switched tests plus the smoke (Qt, via ctest) in windows-msvc-release; then the full Release ctest (-j 8, below normal); rerun load timeouts alone
- [x] T023 Core-release build and tests: skipped (B6, the lead's gate covers)
- [x] T024 Write .autonomy/evidence/MG-846/summary.md (command, exit code, log sha256, revision per log); checklist count 0
- [x] T025 Final report (P9)

## Dependencies

T001-T003 before all; US2 tests (T004-T008) before their ports (T009-T013); T014 before T015; T015 before T016-T018;
T019 after T016-T018; Phase 6 last. US1 and US2 share files per check, so each check's pair is sequential; checks are
parallel to each other.

## Implementation strategy

MVP: the glossary check end to end (T004, T009). Then the other four in parallel files, then parity and the switch.

## Phase 7: Convergence

- [x] T026 Copy the configure, Release build, named-test, full-suite and rerun logs from out/mg846/ into .autonomy/evidence/MG-846/logs/ (no home paths) and point summary.md at them per FR-009 (partial)
