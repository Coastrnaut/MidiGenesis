# Tasks: MG-753 quantisation guard checks onsets only (MG-885)

**Input**: specs/885-mg-885-mg-753-quantisation-guard-checks-onsets-only/ (spec, plan, research, data-model, contracts)
**Tests**: requested by the spec (SC-001..SC-004).

## Phase 1: Setup

- [X] T001 Confirm the branch contains main 08c1dddc6 (deviation 1 owner approval) and the slot builds (`git merge-base --is-ancestor`), recorded in the commit message

## Phase 2: Foundational

- [X] T002 Add `enum class QuantisationGuard { V1, V2 }` and `quantisationGuard` (default V1) to CadenceOptions, the `quantisationGuard` member of CadenceModeReport, and declare the `pre/1` onset snap helper (`std::optional<Tick> snapOnsetPre1(Tick, int ppq)`, "nearest PPQ/4 or PPQ/6 point within PPQ/16 inclusive, PPQ/4 first on a tie") in include/midigenesis/theory/checkers_harmony.h
- [X] T003 Implement `snapOnsetPre1` in src/theory/checkers_harmony.cpp (integer grid steps, zero step disables a grid, zero window = exact points)

## Phase 3: User Story 1 and 2 - onset-only guard (P1)

- [X] T004 [US1] Pass the options into the scope computation (`fillVoices`) and implement the V2 rule (onset only, via `snapOnsetPre1`) beside the unchanged V1 rule in src/theory/checkers_harmony.cpp
- [X] T005 [US1] Write `quantisation_guard: "v2_onset_pre1"` in `toJson(CadenceModeReport)` only for V2 (realised and chord-map) in src/theory/checkers_harmony.cpp
- [X] T006 [P] [US1] Add cases to tests/r6/theory/cadence/cadence_checker_check.cpp: 230-tick ends with on-grid onsets in scope under V2 and flagged under V1; onset +3 ticks on grid under V2; onset exactly PPQ/16 off on grid; onset 40 ticks off every grid point flagged under V2 (US2); snap helper values incl. tie to the PPQ/4 point
- [X] T007 [US3] Add a V1 identity case: default options and explicit V1 give identical report bytes without `quantisation_guard`, in tests/r6/theory/cadence/cadence_checker_check.cpp

## Phase 4: User Story 4 - seam reports and deviation 2 (P1)

- [X] T008 [US4] Select `QuantisationGuard::V2` in the seam metrics' `checkCadences` call and write `cadence_quantisation_guard: "v2_onset_pre1"` in the seam report (src/analysis/metric_seam.cpp; constant in include/midigenesis/analysis/seam_metrics.h is NOT added, the header stays frozen; the literal comes from the theory report value)
- [X] T009 [US4] In tests/r6/seams/seam_metrics_check.cpp: every one of the 24 R6-004 songs has `cadence_scope` other than `diagnostic_unquantised` and reports the guard field
- [X] T010 [US4] Amend docs/lab/engineering/rounds/round6/contracts/seam-metrics.md (scope section: MG-885 landed, deviation 2, report field)
- [X] T011 [US4] Build and run `core.r6_seam_metrics` to read the new fixture report sha256; append deviation 2 to docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json (old 0b3d19f9..., new contract sha256 with CR removed, 9-file code map, fixture hash, e17_reference docs/lab/paper/v2/deviation-log.md, approved_by owner text naming MG-885)
- [X] T012 [US4] Add deviation 2 self-tests to tests/r6/seams/seam_contract_frozen.cmake (real record has 2 entries and passes against MG-760's start; stripping only entry 2's approval is refused) and set the pass expression to 53 cases in tests/governance/CMakeLists.txt

## Phase 5: Polish

- [X] T013 Mark B2 fixed with the MG-885 commit in specs/756-mg-756-seam-metrics-frozen-before-any-boundary-aware-en/redteam-dispositions.md (moved 2026-12-06: the gated MG-756 folder is not edited; the B2 record is specs\885-mg-885-mg-753-quantisation-guard-checks-onsets-only/mg756-b2-disposition.md)
- [X] T014 Run `ctest -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller|core\.r6_seam_metrics|governance\.r6_seam_contract_frozen|cli\.r6_seam_metrics_in_analyze)$"` and the governance/docs suite

## Dependencies

T002 -> T003 -> T004 -> T005 -> (T006, T007) -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014. T006 and T007 share a file (sequential).

## Implementation Strategy

MVP: US1/US2 (checker guard). Then US4 (seam wiring and deviation 2) in one commit chain; the deviation hashes are computed last, after every frozen file is final.
