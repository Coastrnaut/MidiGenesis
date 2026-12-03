# Tasks: MG-642 Real song production check

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/production-command.md](contracts/production-command.md)

Tests are required (constitution V, test-first). Mock providers only; the real run is the lead's step (Phase 7).

## Phase 1: Setup

- [ ] T001 Configure the slot (`cmake --preset windows-msvc`, `windows-msvc-core`) and build Release once to get a warm baseline; logs in .autonomy/evidence/MG-642/

## Phase 2: Foundational (test first)

- [ ] T002 Write the mock-only Qt test tests/qt/test_real_song_production.cpp (dry run accepted/refused, full mock run, interrupt+resume after result, held request after send, abandon resolve, budget stop with offline finish, mock labels, privacy scan, cap static_assert 91.711733, clamp of --cap 1000) and register it in tests/CMakeLists.txt (link mg_real_validation, RUN_SERIAL, TIMEOUT 300)
- [ ] T003 Update the cap pin in tests/qt/test_real_validation_connect.cpp (71.711733 -> 91.711733, spend fixture near the new cap)
- [ ] T004 Record the red phase (build failure / failing test) in .autonomy/evidence/MG-642/red-phase.log

## Phase 3: User Story 4 - cap constant (P2, foundational for every story)

- [ ] T005 [US4] Move `kHardCapUsd` to tests/tools/real_validation.h as `mgrv::kHardCapUsd = 91.711733` with a comment citing the owner approval of 2026-12-03; extend the approval string and the header comment in tests/tools/real_validation.cpp

## Phase 4: User Story 1 - preflight (P1)

- [ ] T006 [US1] Stage table (S0, S1, S1.5, S2, S3, S4, S5a, S5b, S6, S7a, S7b, S8, optional AB) with lanes, output limits and repair turns in tests/tools/real_validation.cpp
- [ ] T007 [US1] Bounded request builders for every provider stage (spec 6000, plan 48000, facts 4000, critique 4000 bytes) in tests/tools/real_validation.cpp
- [ ] T008 [US1] Preflight: worst case per Claude stage from a synthetic bounded context with the wire-guard formula x (1 + repair turns), committed total, remaining cap, allowance = min(budget, cap - committed), stop line 0.8 x allowance, album decision, verdict; `preflight.json` and printed table; `--dry-run yes` exits without workspace, key read or provider in tests/tools/real_validation.cpp

## Phase 5: User Story 2 - full song (P1)

- [ ] T009 [US2] Lanes: Claude and Qwen chains from ChainBuilder bound to `campaign:<label>` roles claude/qwen with a wire log per lane; mock adapter per stage (`--mock yes`) in tests/tools/real_validation.cpp
- [ ] T010 [US2] Stage checks (S0 JSON, S1 checkLlmPlanReply with lint errors refusing, S2/S5a/S5b/S7/AB optional with unusable outputs) in tests/tools/real_validation.cpp
- [ ] T011 [US2] Offline stages (S1.5 lint, S3 compile seeds, S4 guards, S6 apply diff and rank, S8 export .mgl/.mgproj/.mid with hashes) in tests/tools/real_validation.cpp
- [ ] T012 [US2] Run summary, stages.json, campaign-view.json, single workspace commit of the selected song in tests/tools/real_validation.cpp

## Phase 6: User Story 3 - resume, held, stop (P1/P2)

- [ ] T013 [US3] Work-dir state (`production.json`), campaign resume, `--stop-at` test seam (mock only), held request listing, `--resolve` with the duplicate-charge acknowledgement in tests/tools/real_validation.cpp
- [ ] T014 [US3] Offline finish after a budget stop or a held/failed brief (announced, source offline_finish) in tests/tools/real_validation.cpp
- [ ] T015 Build Release, run the new and regression tests, save logs in .autonomy/evidence/MG-642/

## Phase 7: Polish and the lead's real run

- [ ] T016 [P] Runbook docs/round5/mg642-real-run.md (exact command with --key-file as a path, cost bound, evidence to commit, resume/resolve, stop rule)
- [ ] T017 [P] Core-release build and `core.batch_campaign` regression; governance/docs checks; evidence README in .autonomy/evidence/MG-642/
- [ ] T018 Lead (not this agent): real run per the runbook, evidence under .autonomy/evidence/MG-642/, record SC-006

## Dependencies

T001 -> T002-T004 -> T005 -> T006-T008 -> T009-T012 -> T013-T014 -> T015 -> T016/T017 -> T018 (lead).
Parallel: T016 and T017. All harness tasks touch one file, so they are sequential.

## Implementation strategy

MVP is US1 (preflight) plus US4 (cap); then the full mock song (US2) and resume/held/stop (US3).
