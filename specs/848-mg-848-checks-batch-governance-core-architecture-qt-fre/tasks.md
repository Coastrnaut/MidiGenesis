# Tasks: Checks batch: governance core (architecture, Qt-free core, privacy, threat model)

**Input**: Design documents from `specs/848-mg-848-checks-batch-governance-core-architecture-qt-fre/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (preamble S5). Each subcommand's planted self-test is written with the port and is seen failing on
a deliberately broken check before the port is trusted (red step recorded in `red-planted.log`).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Record the before list of `ctest --preset windows-msvc-release -N` names in .autonomy/evidence/MG-848/ctest-names-before.txt
- [X] T002 Merge main (pick up MG-845 helpers if merged) and re-run `cmake --preset windows-msvc` in the slot

## Phase 2: Foundational

- [X] T003 Write the shared helpers (universal newlines, Python sorted(rglob) order, code-point strip/slice, the three C++ strippers, plant support) in tools/repo_check/checks/gov_text.h (header-only, so the batch adds no entry to a shared source list)

## Phase 3: User Story 1 + 2 - guards in C++ with planted negatives (Priority: P1)

**Goal**: each guard runs as a subcommand with the same output and its planted self-test catches every defect.
**Independent Test**: `mg_repo_check <sub> --root .` prints the old pass line; `mg_repo_check <sub> --self-test` passes.

- [X] T004 [P] [US1] [US2] Port architecture with the 41 planted cases of tests/scripts/test_arch_check.py in tools/repo_check/checks/architecture.cpp (tests governance.architecture, governance.architecture_negative)
- [X] T005 [P] [US1] [US2] Port qt-free-core with its built-in injected cases in tools/repo_check/checks/qt_free_core.cpp (tests governance.qt_free_core, governance.qt_free_core_selftest)
- [X] T006 [P] [US1] [US2] Port qt-forward-decl with the fixture self-test in tools/repo_check/checks/qt_forward_decl.cpp (tests governance.qt_forward_decl, governance.qt_forward_decl_negative)
- [X] T007 [P] [US1] [US2] Port workspace-access with planted cases mirroring the two fixtures in tools/repo_check/checks/workspace_access.cpp (tests governance.workspace_access, governance.workspace_access_negative, governance.workspace_access_negative_sql)
- [X] T008 [P] [US1] [US2] Port accessibility-claims with its 12 built-in cases in tools/repo_check/checks/accessibility_claims.cpp (tests governance.accessibility_claims, governance.accessibility_claims_negative)
- [X] T009 [P] [US1] [US2] Port provider-privacy with the 23 planted cases (clean, 1 allowed, 21 defects) of tests/scripts/test_provider_privacy_check.py in tools/repo_check/checks/provider_privacy.cpp (tests governance.provider_privacy, governance.provider_privacy_negative)
- [X] T010 [P] [US1] [US2] Port threat-model (with --write) with the 23 planted cases of tests/scripts/test_threat_check.py in tools/repo_check/checks/threat_model.cpp (tests governance.threat_model, governance.threat_model_negative)
- [X] T011 [US2] Red step: break one detection per subcommand on purpose, run `--self-test`, see it fail, restore; plant a core Qt include and a core Qt link in a copied tree and see qt-free-core and architecture fail; log in .autonomy/evidence/MG-848/red-planted.log
- [X] T012 [US1] Re-run `cmake --preset windows-msvc`, build windows-msvc-release (below-normal, -j 8) and run every new subcommand and self-test

## Phase 4: User Story 3 - parity, switch and deletion (Priority: P1)

**Goal**: parity proven, registrations switched, Python files deleted, names unchanged.
**Independent Test**: governance.r6_repo_check_batch_parity passes; ctest -N diff empty.

- [X] T013 [US3] Write .autonomy/evidence/MG-848/parity_run.py (old vs new on the current tree, on every `--plant` fixture and on the two workspace fixtures; threat model byte comparison) and run it with the old scripts present; output .autonomy/evidence/MG-848/parity.md and tests/repo_check/parity/r6-272.json with all cases equal
- [X] T014 [US3] Register the fifteen tests in tests/repo_check/batches/r6-272.cmake with the old pass expressions, remove the old registrations from tests/governance/CMakeLists.txt, and in the same commit delete the seven scripts and the three harnesses (scripts/*.py, tests/scripts/test_arch_check.py, test_threat_check.py, test_provider_privacy_check.py)
- [X] T015 [US3] Give scripts/guide_facts_check.py a private verbatim copy of the blanket phrase list (same switch commit)
- [X] T016 [US3] Update references in docs/architecture/boundaries.md, docs/architecture/dependency-rules.json, docs/guides/build.md, docs/guides/developer-architecture.md, docs/guides/privacy-security.md, docs/guides/provider-operations.md, docs/mcp/protocol.md and the fixture comment lines (same line numbers)
- [X] T017 [US3] Re-configure and record the after list and diff in .autonomy/evidence/MG-848/ctest-names-after.txt and ctest-names.diff (must be empty)

## Phase 5: Polish & verification

- [X] T018 Portability scan of the new code (no windows.h, Win32, COM, cmd, powershell) in .autonomy/evidence/MG-848/portability.log
- [X] T019 Test-count check: `ctest --preset windows-msvc-release -N -R "<section regex>"` lists all 12 named tests (prefix matches add the other batch tests); run them plus the other four negatives; log .autonomy/evidence/MG-848/named-tests.log
- [X] T020 Core-release build and tests: skipped in the slot (B6, the lead's gate covers)
- [X] T021 Merge main (commit at once), Release build and the full Release ctest (-j 8, below-normal); rerun load timeouts alone; logs in .autonomy/evidence/MG-848/
- [X] T022 Write .autonomy/evidence/MG-848/summary.md (commands, exit codes, log sha256, revision); grep evidence for home paths
- [X] T023 Confirm `grep -c "\- \[ \]" specs/848-*/checklists/*.md` prints 0 for each file
- [X] T024 Final report (P9)

## Dependencies

- T003 before T004-T010; T004-T010 are independent files ([P]); T011-T012 after them; T013 before T014 (parity before
  deletion); T014-T016 in one commit; T017-T024 in order.

## Implementation strategy

MVP = Phase 3 for the two CLAUDE.md guards (T005 qt-free-core, T004 architecture) first, then the others; parity and
the switch happen once for the whole batch.
