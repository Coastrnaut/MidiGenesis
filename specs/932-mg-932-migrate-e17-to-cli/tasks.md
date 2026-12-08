# Tasks: Migrate E17 seam baseline to the CLI with its equivalence proof (MG-932)

**Input**: design documents in `specs/932-mg-932-migrate-e17-to-cli/` (plan.md, spec.md, research.md, data-model.md,
contracts/entry-e17.md, quickstart.md)
**Prerequisites**: MG-909, MG-907, MG-921, MG-902, MG-899 on main (`git log main`), the shared entry command and step
mode of MG-930/MG-931 (T003-T006 of MG-930, T003 of MG-931), then `git merge main` and reconfigure
`cmake --preset windows-msvc-ninja` in the slot.
**Tests**: required by the spec (FR-007, FR-009, FR-011, FR-013).

## Phase 1: Setup

- [X] T001 Merge main once the predecessors are on main, resolve and commit in one go, reconfigure the slot preset; record the oracle revision (merge-base before the E17 rewrite) in specs/932-mg-932-migrate-e17-to-cli/quickstart.md
- [X] T002 Reuse the oracle export fixture of MG-930 (tests/evidence/entries/CMakeLists.txt) for scripts/experiments/e17 and add the E17 oracle harness that sets the module SEEDS constant to the development seed list exactly as tests/r6/e17/test_e17.py does (F2)

## Phase 2: Foundational

- [X] T003 Confirm the shared entry command, recorded-input reader and `entry step` mode (tools/evidence/entries/entry.cpp, recorded.cpp) cover listed step files (SMF and record files under steps/ with sha256 and producer, MG-931 E2); extend only if E17 needs a step kind they lack
- [X] T004 Write the seam-table adapter in tools/evidence/entries/e17.cpp that maps the recorded snapshot/analyze envelopes and the SMF step file to the MG-921 core inputs (src/analysis/seam_table*, not edited) (F1)

## Phase 3: User Story 1 - short step list (P1)

- [X] T005 [US1] Implement `entry step --entry E17 --step record` in tools/evidence/entries/e17.cpp: every FR-003 record field (smf sha256, assert_ok, notes_sha256, smf_notes_match, identity_same, overlap_rewrites, identity_check, scope, default_scope, sep1, boundary rows with PAC/IAC/HC hits and undefined counted 0, SMF density, metrics, transition_counts null when absent or empty, track notes, transition fallback, density problems, mg766_differs, mg766_reason) written as a listed step file
- [X] T006 [US1] Implement `entry analyze --entry E17` in tools/evidence/entries/e17.cpp: refusals (`no_binaries`, `seeds_differ`, `studio_route_missing`), song tables, void songs, Wilcoxon exact, Hodges-Lehmann, percentile bootstrap, TOST (margin 0.05), Holm inputs, MG-766 check (null with the C14 reason without transition_counts), attribution, secondaries, definability (shift 0.10), bounds (MDE 0.55), sensitivity, strata, raw table and the exploratory TRANSITION block without p
- [X] T007 [US1] Port the plan scan (transition_engines, plan_engines, plan_scan over docs/lab/reference/catalog/strategies.md) and the variant-set check (docs/lab/round6/e17-transition-variants/manifest.sha256 against VARIANT_SET_SHA256 and plan hashes) into tools/evidence/entries/e17.cpp (F3)
- [X] T008 [US1] Constants table in tools/evidence/entries/e17.cpp (the FR-006 list: SEEDS 20261203..07, MODES, HITS, PAIRS, ALPHA 0.05, VARIANT_DIR, VARIANT_SET_SHA256, MDE 0.55, MARGIN 0.05, DEFINABILITY_SHIFT 0.10, GLOBAL_OPTIONS, SNAPSHOT_PARAMS, ANALYZE_PARAMS, SECONDARIES, CATALOG, BY_CONSTRUCTION, NO_MG766_CHECK and the method notes) with `describe`; SEEDS overridable for test mode only
- [X] T009 [US1] Rewrite scripts/experiments/e17/analysis.py as the step list (50-120 lines): preconditions, per plan/seed/mode the old studio calls with `--seed S`, the transition-off snapshot, `entry step --step record` after each realisation, the exploratory variant loop, steps.json, then `mg_evidence entry analyze --entry E17`
- [X] T010 [US1] Source check in tests/evidence/entries/test_entries.cpp: the E17 script has 50-120 lines and no seam-analysis, statistics, plan-scan or SMF-reading function (fails on a planted one)

## Phase 4: User Story 2 - equivalence proof (P1)

- [X] T011 [P] [US2] Capture real studio outputs on D inputs (at most 4 development plans on a planted root, development seeds 9201..9202, both modes) into tests/evidence/entries/e17/real/ with a sha256 manifest; key-presence test over the contracts/entry-e17.md key list including `seams.cadence_voice_separation` and `realisation.notes_sha256` (F4, condition 9)
- [X] T012 [US2] Point tests/r6/e17/test_e17.py `ANALYSIS` at the oracle export (load path only, no assertion edit); `research.r6_e17` keeps its 58 assertions passing
- [X] T013 [US2] Equivalence step in tests/evidence/entries/equiv_entry.cmake: `mg_evidence equiv run --entry E17 --old-rev <oracle> --inputs dev|planted --dev-bin` with the SEEDS override on both sides; class I compare of R6-004 seam rows and realised-note hashes (no statistic); require 0 different fields besides the listed `overrides` block
- [X] T014 [US2] Failure paths in tests/evidence/entries/test_entries.cpp and equiv_entry.cmake: one planted technical failure (crash exit N / timeout), one not_estimable, one not_run give the same records old and new; the five MG-909 refusals (including step files) and the planted extra and reordered calls give their record
- [x] T015 [US2] Seam-table cross-check test: the step record for a development plan, seed and mode equals `studio lab seam-table` for the same input (F1)
- [X] T016 [US2] Register CTest `research.r7_equiv_e17` (label research, timeout 900) in tests/evidence/entries/CMakeLists.txt
- [X] T017 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e17.md: inputs and classes, per-field verdicts (from `mg_evidence equiv report`), failure records, constants census, code-identity fields, proposed path-map rows

## Phase 5: User Story 3 - pinned behaviours and constants (P1)

- [X] T018 [US3] Six pinned tests in tests/evidence/entries/test_entries.cpp, each with a planted violation: `--seed S` on every call and no `--seeds`; `m4a_assertion_missing` (humanize on, groove not 0, other seed, no scored-notes sha256); `notes_sha256_mismatch`; `mg766_differs` null with the C14 reason without transition_counts; `sep1_missing` with strata and out-of-scope exclusion with sep/1; TRANSITION variants only in the exploratory block without p
- [X] T019 [US3] Tests: describe equals the old Python constants; overrides appear in result.json and manifest.json; planted registered-mode override refused (`entry.refused.overrides_registered`); planted result with `overrides` rejected by the result check

## Phase 6: Polish

- [X] T020 `freeze --check` OK with entry text, claim-table rules, multiplicity registry, decision-rules.md, pre-run rows, the variant folder and its manifest byte-unchanged; final `git merge main`, one full Release ctest through the token (`-j 8 --timeout 900`), `ctest -R "^(governance|docs)\."`, checklists 0 unchecked; evidence notes in quickstart.md

## Phase 7: Lead and research rulings of 2026-12-07 (new tasks; relayed by the lead)

- [X] T021 Condition 9/10: classify every studio key the entry reads from its emitter (src file:line) as required or optional; required missing -> exit 5 plus technical-failure record, optional keeps the old default exactly; one planted missing-key case; old silent defaults listed in the entry's equivalence report

## Dependencies

Setup -> T003/T004 -> T005 -> T006/T007/T008 -> T009 -> US2; US3 after T005-T008. T011 runs beside T005-T008.

## Parallel examples

- T011 (captures) beside T005-T007 (different files). T018/T019 independent of T013.

## Implementation strategy

MVP: T004-T009 with the D equivalence of T013; then failure paths, pins, constants, report.

## Phase 8: Convergence

- [x] T022 Update docs/lab/engineering/rounds/round7/equivalence/e17.md: decision 1 and the open item now name the test-only `entry step --step records` and the T015 cross-check in tests/r6/e17/test_e17_entry.py per T015 (partial)
