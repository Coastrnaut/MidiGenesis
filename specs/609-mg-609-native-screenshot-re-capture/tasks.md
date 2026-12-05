# Tasks: Native screenshot re-capture (MG-609)

**Input**: Design documents from `specs/609-mg-609-native-screenshot-re-capture/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/screenshot-inventory-cli.md

Test-first: the self-test and plan-check are written and run red before the tool and build changes. The native
capture is never run by these tasks (lead run with owner agreement; optional real validation, listed last).

## Phase 1: Setup

- [X] T001 Record the MG-302 check baseline (`python -I scripts/screenshot_inventory.py check`) in .autonomy/evidence/MG-609/baseline-check.log

## Phase 2: Foundational (tests first)

- [X] T002 Add `self-test` subcommand skeleton and synthetic raw-capture generator (zlib PNGs, capture.json with MG-302 + Round 4 shots) in scripts/screenshot_inventory.py
- [X] T003 Add `plan-check --plan PATH` subcommand (18 surfaces planned; Round 4 coverage planned or reasoned; `mode` "dry-run"; no PNG; no path leak) in scripts/screenshot_inventory.py
- [X] T004 Register CTests `governance.screenshot_inventory_selftest` and `ux.screenshot_inventory_plan` (tool `--dry-run --round4-only`, then plan-check; RUN_SERIAL, TIMEOUT 600) in tests/CMakeLists.txt
- [X] T005 Run self-test and plan-check red (no MG-609 build profile, no dry-run yet) and save .autonomy/evidence/MG-609/red-phase.log

## Phase 3: User Story 1 - plan without showing (P1)

**Goal**: dry-run walks every Round 4 state offscreen and writes plan.json. **Independent test**: `ux.screenshot_inventory_plan`.

- [X] T006 [US1] Add `--dry-run` (force offscreen before QApplication, refuse other platforms, record planned shots without writing images, write plan.json, settle scaled 0.25) and `--round4-only` in tests/tools/screenshot_inventory.cpp
- [X] T007 [US1] Add mock seams (empty credential store, failing scripted ClaudeModelsPort `isMock()`, scripted detect runner Found/NoServer) in tests/tools/screenshot_inventory.cpp
- [X] T008 [US1] Implement `runRound4`: start screen, guided tour steps, Connect Claude (empty key), announced fallback, connection indicator, local model offer in tests/tools/screenshot_inventory.cpp
- [X] T009 [US1] Implement main-window Round 4 states: pages x levels x themes, Review sections, level toggle, Panels tab per group, command palette, Settings sections, AI activity, contextual AI actions menu/toolbar (no attached editor: toolbar only plus a note), composer tools checkbox, Roles cost note, AI song flow in tests/tools/screenshot_inventory.cpp
- [X] T010 [US1] Tag shots with `r4_surface` and `catalogue_id`; no-network-object check per scenario in tests/tools/screenshot_inventory.cpp
- [X] T011 [US1] Build Release target screenshot_inventory and run `ux.screenshot_inventory_plan` green; save .autonomy/evidence/MG-609/plan-dry-run.log

## Phase 4: User Story 2 - build the Round 4 manifest (P1)

**Goal**: `build --feature MG-609`. **Independent test**: self-test builds a synthetic MG-609 manifest that passes.

- [X] T012 [US2] Add `--feature` to build: MG-609 manifest fields (`feature`, `related`, `round4_surfaces`, `round4_coverage`, `catalogue_summary`, `human_visual_review` "owner-pending (MG-609)"), Round 4 priority for the 5 MB representative set, README template in scripts/screenshot_inventory.py
- [X] T013 [US2] Add `R4_REASONS` (recorded reasons for catalogue items one run cannot reach) and generic reasons by kind in scripts/screenshot_inventory.py

## Phase 5: User Story 3 - check both manifests (P2)

**Goal**: check keeps MG-302 valid and verifies MG-609 when present. **Independent test**: self-test defects all fail; governance.screenshot_inventory passes.

- [X] T014 [US3] Refactor check into shared shot rules + MG-302 rules + MG-609 rules; MG-609 absent prints the pending line in scripts/screenshot_inventory.py
- [X] T015 [US3] Self-test injects defects (hash mismatch, missing reason, absolute path, review not pending, missing surface, missing theme, uncommitted PNG present, budget exceeded) in scripts/screenshot_inventory.py
- [X] T016 [US3] Run `ctest -R "^(governance|docs)\.|screenshot"` green; save .autonomy/evidence/MG-609/ctest-targeted.log

## Phase 6: Polish

- [X] T017 [P] Write docs/round4/screenshots.md (lead's capture/build/check commands, owner agreement, owner review pending, coverage summary)
- [X] T018 Release and core-release builds; logs in .autonomy/evidence/MG-609/
- [X] T019 Merge latest main; rerun targeted tests (main still at 557d4729, the branch base: already up to date, the targeted runs above are on it)
- [x] T020 (optional real validation, lead only, with owner agreement) run the native capture and build `.autonomy/evidence/MG-609/native-<stamp>/`; owner visual review stays pending (done 2026-12-03 with owner agreement: native-20261203T012311Z, 289 shots, 0 errors)

## Dependencies

T001 -> T002..T005 (red) -> US1 (C++ tool, T006..T011) in parallel with US2 (script, T012..T013) -> US3 (T014..T016,
needs the US2 manifest shape) -> Polish.

## Parallel examples

- T006..T010 (C++ tool) in parallel with T012..T013 (script).
- T017 docs in parallel with any phase.

## Implementation strategy

MVP = US1 (proves the plan offscreen); then US2/US3 for the manifest and check; T020 is the lead's later step.
