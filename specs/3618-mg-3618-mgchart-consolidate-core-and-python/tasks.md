# Tasks: Consolidate core validation and the review package (F11)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/chart-patch-profile.md](contracts/chart-patch-profile.md)

## Phase 1: Native check (US1, FR-001..003, FR-008) - commit A

- [X] T001 [US1] Add `checkPatchProfile` in include/midigenesis/mgl/patch_profile.h and src/mgl/patch_profile.cpp
- [X] T002 [US1] Add `chart-patch-profile` to src/cli/main.cpp (option table, usage, dispatch) and to tests/cli/studio/audit/coverage-map.json
- [X] T003 [US1] Add tests/cli/patch_profile.cmake (21 reasons, valid case, SHA-256, exit 2/3/5) and register cli.chart_patch_profile in tests/cli/CMakeLists.txt

## Phase 2: Python calls the native check (US2, FR-004, FR-005) - commit B

- [X] T004 [US2] chart_review.patch_profile calls the command from --bin-dir, keeps the echo, cross-checks the SHA-256

## Phase 3: Guides (US3, FR-006) - commit C

- [X] T005 [US3] 17-module inventory in scripts/experiments/README.md; location rule in scripts/README.md

## Phase 4: Verify

- [X] T006 Build midigenesis (token, -j 8, below normal); run `ctest -R "^(cli\.chart_patch_profile|core\.experiment_entry_points)$"` once

## Phase 5: Thin wrappers (FR-009, lead scope addition)

- [X] T007 `mg_evidence review-serve` in tools/evidence/review_serve.cpp
- [X] T008 review_evidence client (`canonical`, `fingerprint`, `file_hash`, `bytes_hash`); modules and review tests use it; CTest MG_BIN_DIR
- [X] T009 Run governance.r7_thin_wrappers, the entry-point pack and the review tests once
