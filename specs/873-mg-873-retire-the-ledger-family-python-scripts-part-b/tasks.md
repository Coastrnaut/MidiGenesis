# Tasks: Retire the ledger-family Python scripts, part B (MG-873)

**Input**: design documents in `specs/873-mg-873-retire-the-ledger-family-python-scripts-part-b/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/fixture-format.md

Tests: the feature is about tests; fixture and parity tasks are part of each story.

## Phase 1: Setup

- [x] T001 Record the base test-name list (`ctest --preset agent-ninja-release -N` on af078bbb1 plus the build) in build/mg873/ctest-N-before.txt (slot-local)
- [x] T002 Build mg_ledger and mg_repo_check on the branch (agent-ninja-release)

## Phase 2: Foundational (differential run before deletion)

- [x] T003 Run tests/ledger_cpp/bind_diff.cmake with -DPYTHON (both tools) and store the log and report under .autonomy/evidence/MG-873/parity/
- [x] T004 Run tests/ledger_cpp/baseline_negative.cmake with -DPARITY=ON -DPYTHON and store log and parity report under .autonomy/evidence/MG-873/parity/
- [x] T005 Run tests/r6/process/premerge_freshness.cmake, merge_order.cmake and spec_frozen.cmake with -DPYTHON and store logs and parity tables under .autonomy/evidence/MG-873/parity/
- [x] T006 Run tests/ledger_cpp/round_diff.cmake (no Python side since MG-870) and store the log

## Phase 3: User Story 2 - tests keep names and strength (P1)

**Independent test**: converted drivers pass on fixtures; a one-byte fixture change fails them.

- [x] T007 [US2] Add the fixture mode to tests/ledger_cpp/bind_diff.cmake (data-model "Fixture (bind)": exit, stdout, stderr, files outside .specify/ with sha256, Spec Kit template outputs by "name"; -DRECORD=ON writes tests/ledger_cpp/expected/bind/<case>.txt) and remove its Python comparison; keep -DPYTHON only as MG_PYTHON
- [x] T008 [US2] Add the fixture mode to tests/r6/process/planted.cmake (data-model "Fixture (premerge planted)": exit + normalized stdout with @SCRATCH@, @REPO@, @REV@, x.x; cases with CWD = REPO get none) and remove the Python paths from planted.cmake, premerge_freshness.cmake (slot hook), merge_order.cmake and spec_frozen.cmake
- [x] T009 [US2] Record the fixtures with -DRECORD=ON right after T003/T005 (same tree), commit tests/ledger_cpp/expected/bind/ and tests/r6/process/expected/
- [x] T010 [US2] Remove the PARITY mode from tests/ledger_cpp/baseline_negative.cmake
- [x] T011 [US2] Move governance.r6_premerge_freshness, r6_merge_order and r6_spec_frozen_at_gate out of the `if(Python3_FOUND)` block in tests/governance/CMakeLists.txt without -DPYTHON; drop -DPYTHON from governance.r6_ledger_cpp_bind_diff's comment where wrong (keep it as the Spec Kit interpreter)
- [x] T012 [US2] Perturbation check (SC-005): one byte changed in tests/ledger_cpp/expected/bind/ledger_hit.txt and in one premerge fixture fails each driver naming the case; restore; note in parity.md

## Phase 4: User Story 1 - scripts gone, nothing runs them (P1)

**Independent test**: `git ls-files scripts`; governance.r6_no_python_tooling(_selftest).

- [x] T013 [US1] Delete scripts/round6_bootstrap.py, scripts/speckit_feature.py, scripts/premerge_check.py, scripts/baseline_check.py
- [x] T014 [US1] Switch printed hints in tools/ledger/baseline.cpp (page header, STALE line), tools/ledger/round.cpp (amend-apply hint), tools/ledger/round_amend6.cpp (three amend hints), tools/ledger/premerge.cpp (help), tools/ledger/bind.cpp (usage error) to mg_ledger commands; keep the plan-section header and the premerge_check message prefixes (research R5)
- [x] T015 [US1] Regenerate docs/lab/engineering/rounds/round2/baseline.md with `mg_ledger baseline report`; re-record tests/ledger_cpp/expected/reports with reports_diff.cmake -DRECORD=ON and check that only baseline page hash lines changed; update any round_diff expectation naming the hint
- [x] T016 [US1] tools/repo_check/checks/no_python_tooling.cpp: drop the four MG-873 temporary entries, add the four names to deletedScripts(), update the self-test (planted part B script is not-allowed, guarded doc naming one fails, readme text)
- [x] T017 [P] [US1] Update scripts/README.md, docs/lab/engineering/README.md, docs/lab/process/scripts-consolidation-plan.md (done note), comments in tests/ledger_cpp/CMakeLists.txt, tests/governance/CMakeLists.txt and the drivers. Lead decision (reversible): docs/lab/process/scripts-consolidation-plan.md is research-owned (CLAUDE.md: only docs/lab/engineering/ is engineering-owned), so its done note goes to the research session through the lead instead of an edit here
- [x] T018 [US1] git grep for the four names in CMakeLists.txt, *.cmake, tools/, guarded docs: only kept texts remain (list them in parity.md)

## Phase 5: User Story 3 - parity on record (P2)

- [x] T019 [US3] Write specs/873-mg-873-retire-the-ledger-family-python-scripts-part-b/parity.md: every case with mg_ledger exit, Python exit, verdict, fixture yes/no(+reason), log SHA-256, the ctest -N list diff, the kept texts

## Phase 6: Polish

- [x] T020 Run the SC-004 test set, then the full Release suite without governance.r6_holdout_sealed (after the final git merge main)
- [x] T021 Report CLAUDE.md wording changes needed to the lead (CLAUDE.md is lead-owned)

## Dependencies

T001-T002 → T003-T006 → T007-T009 (record on the same tree as the differential run) → T010-T018 → T019 → T020.
US1 and US2 touch different files except tests/governance/CMakeLists.txt (T011 before T017).

## Parallel opportunities

T003-T006 are independent runs; T017 docs edits run beside T014-T016.

## Implementation strategy

MVP is US2 + US1 together (the scripts can be deleted only after the fixtures exist); US3 documents the run.
