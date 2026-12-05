# Tasks: Checks batch: accessibility review, owner walkthrough and screenshot inventory

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (preamble S5): each planted case is written with its check and fails before the rule that catches
it exists; the Python verdict on the same input is the oracle.

## Phase 1: Setup

- [X] T001 Merge main, configure `cmake --preset windows-msvc`, save `ctest --preset windows-msvc-release -N` names to .autonomy/evidence/MG-847/ctest-names-before.txt
- [X] T002 Record the Python verdicts (exit, defect lines) of the three scripts on the current tree and on their planted cases into out/mg847-parity/py/ (slot-local, gitignored)

## Phase 2: Foundational

- [X] T003 Add Python-compatibility helpers for this batch (sentence split with lookbehind semantics, `sections()`, `table_rows()`, ASCII lowercase) in tools/repo_check/checks/a11y_text.h/.cpp
- [X] T004 [P] Add std-only SHA-256 and the tiny PNG writer (CRC-32, Adler-32, stored deflate) in tools/repo_check/checks/shot_util.h/.cpp, with known-vector self-test cases

## Phase 3: User Story 1 + 2 - accessibility review (P1)

- [X] T005 [US2] Write the 16 planted cases plus the clean copy as the self-test of tools/repo_check/checks/accessibility_review.cpp (fails until the rules exist)
- [X] T006 [US1] Implement `accessibility-review` (rules, summary line, exit 0/1/2) in tools/repo_check/checks/accessibility_review.cpp
- [X] T007 [US3] Parity: run old and new on the current tree and the 16 planted documents (written to out/mg847-parity/a11y/), record in .autonomy/evidence/MG-847/parity.md and tests/repo_check/parity/r6-271.json
- [X] T008 [US3] Switch governance.accessibility_review(_negative) to tests/repo_check/batches/r6-271.cmake, remove them from tests/governance/CMakeLists.txt, give scripts/accessibility_claims_check.py and scripts/round4_accessibility_gate_check.py a private CLAIMS/NEG_RE copy, delete scripts/accessibility_review_check.py, update doc command names (one commit)

## Phase 4: User Story 1 + 2 - owner walkthrough (P1)

- [X] T009 [US2] Write the 15 planted cases plus the clean copy as the self-test of tools/repo_check/checks/owner_walkthrough.cpp
- [X] T010 [US1] Implement `owner-walkthrough` in tools/repo_check/checks/owner_walkthrough.cpp
- [X] T011 [US3] Parity on the current tree and the 15 planted documents; record in parity.md and r6-271.json
- [X] T012 [US3] Switch governance.owner_walkthrough(_negative) to r6-271.cmake, delete scripts/owner_walkthrough_check.py, update doc command names (one commit)

## Phase 5: User Story 1 + 2 - screenshot inventory (P1)

- [X] T013 [US2] Write the 9 manifest and 2 plan planted defects plus the valid synthetic manifest as `screenshot-inventory self-test` in tools/repo_check/checks/screenshot_inventory.cpp
- [X] T014 [US1] Implement `screenshot-inventory build|check|plan-check|self-test` in tools/repo_check/checks/screenshot_inventory.cpp (manifest through checks/ux_json.h)
- [X] T015 [US1] Write tests/repo_check/r6-271/screenshot_driver.cmake (MODE=plan-run offscreen with TIMEOUT 580; MODE=capture manual, never a CTest)
- [X] T016 [US3] Parity: check on the committed MG-302/MG-609 manifests and on each planted manifest (old and new on the same files), build on the same synthetic raw capture (manifest bytes compared), plan-check on a planted plan; record
- [X] T017 [US3] Switch governance.screenshot_inventory, governance.screenshot_inventory_selftest and ux.screenshot_inventory_plan to r6-271.cmake (inside `if(MIDIGENESIS_BUILD_QT)`), remove them from tests/qt/CMakeLists.txt, delete scripts/screenshot_inventory.py, update docs/lab/engineering/rounds/round4/screenshots.md and tests/tools/screenshot_inventory.cpp comment (one commit)

## Phase 6: User Story 3 - parity proof and names (P1)

- [X] T018 [US3] Re-configure, save .autonomy/evidence/MG-847/ctest-names-after.txt and ctest-names.diff (must be empty)
- [X] T019 [US3] Confirm `git ls-files scripts/accessibility_review_check.py scripts/owner_walkthrough_check.py scripts/screenshot_inventory.py` is empty and governance.r6_repo_check_batch_parity passes

## Phase 7: Polish

- [X] T020 Test-count check: `ctest --preset windows-msvc-release -N -R "<section regex>"` reports the 7 named tests; record the listed names (the section regex is a prefix match, so extra matches are listed and explained)
- [X] T021 Run the named tests plus ux.screenshot_inventory_plan, governance.accessibility_claims(_negative) and the Round 4 accessibility gate tests; log .autonomy/evidence/MG-847/named-tests.log
- [X] T022 Core-release build and tests: skipped (B6, gate covers)
- [X] T023 Merge main, Release build, full Release ctest (-j 8, below normal), rerun load failures alone; .autonomy/evidence/MG-847/full-release-ctest.log
- [X] T024 Write .autonomy/evidence/MG-847/summary.md (command, exit code, log sha256, revision); grep committed files for user home paths
- [X] T025 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), final P9 report

## Dependencies

Setup -> Foundational -> Phases 3, 4, 5 (independent, disjoint files) -> Phase 6 -> Phase 7.
Parallel: T004 with T003; phases 3/4/5 touch disjoint check files (shared only r6-271.cmake/json, edited sequentially).

## Implementation strategy

MVP is Phase 3 (smallest complete port with parity and deletion); then Phase 4, then Phase 5 (largest).
