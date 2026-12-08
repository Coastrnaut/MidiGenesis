# Tasks: Migrate E02 plan ablation suite to the CLI with its equivalence proof (MG-930)

**Input**: design documents in `specs/930-mg-930-migrate-e02-to-cli/` (plan.md, spec.md, research.md, data-model.md,
contracts/entry-e02.md, quickstart.md)
**Prerequisites**: MG-909, MG-907, MG-918, MG-919, MG-920, MG-923, MG-899, MG-901, MG-902 on main (`git log main`),
then `git merge main` and reconfigure `cmake --preset windows-msvc-ninja` in the slot.
**Tests**: required by the spec (FR-010, FR-013, FR-015).

## Phase 1: Setup

- [X] T001 Merge main once the predecessors are on main, resolve and commit in one go, reconfigure the slot preset; record the oracle revision (merge-base before the script rewrite) in specs/930-mg-930-migrate-e02-to-cli/quickstart.md
- [X] T002 Export the oracle with `mg_evidence equiv export --old-rev <oracle> --out <build>/r7-oracle --path scripts/experiments` and wire a CTest fixture step that makes this export for the old tests in tests/evidence/entries/CMakeLists.txt

## Phase 2: Foundational (shared with MG-931..934)

- [x] T003 Implement the recorded-input reader in tools/evidence/entries/recorded.h and recorded.cpp: listing parse, last attempt per call, refusal order `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing`, `recorded.hash_mismatch`, technical-failure attempt line `{kind: technical_failure, source: recorded_input, path, reason}` (MG-909 FR-010)
- [x] T004 Implement the entry command in tools/evidence/entries/entry.h and entry.cpp: entry table, `entry describe --entry Exx` (mg.entry.describe/1), `entry analyze --entry Exx --run DIR [--test-overrides FILE]`, steps.json loader (`schema` must be `mg.entry.steps/1`, `run_id` must equal the listing's run id), overrides mode (only overridable names; `overrides` in result.json and an `overrides` block in the run's manifest.json; refused with `entry.refused.overrides_registered` in registered mode), Python-compatible run-file writer (canonjson, indent 1, sort_keys, non-finite -> null), and the C13 raw-table writer if MG-904 has not ported `raw_arm_rows`/`write_raw_table`
- [x] T005 Register the sources and the `entry` command in tools/evidence/CMakeLists.txt and tools/evidence/commands.cpp; reconfigure and build through the build token
- [x] T006 Add the registered-result rejection of `overrides` to `mg_evidence result check` (MG-915) or, if that command is not on main, `mg_evidence entry check-result` with a divergence note in tools/evidence/entries/entry.cpp

## Phase 3: User Story 1 - short step list (P1)

- [X] T007 [US1] Implement the E02 analysis in tools/evidence/entries/e02.cpp: constants table (contracts/entry-e02.md describe list), rows from recorded files per steps.json, per-arm values, paired, one_sided (sign test when `fallback_active`), shift, mde_at (bound 5.0 and the old note text), tost_row (margin 0.05), offtarget (CONTROLS excluded), red_team_loop (RT-C15-1, threshold 0.6), red_team_swap (RT-C17-1, threshold 0.1), tempo_metre, counts, checks, seam, strata, raw table, outcome rule and every run file of the old script
- [X] T008 [US1] Rewrite scripts/experiments/e02/analysis.py as the step list (50-120 lines): units (S3 sidecars, S1/S2 via corpus.py), `brief_order`, `mgl ablate` per arm before realisation, per unit/arm/seed the old calls plus `analyze form-score`, `lab perturb --kind swap`, writing steps.json and calling `mg_evidence entry analyze --entry E02`
- [X] T009 [US1] Source check in tests/evidence/entries/test_entries.cpp: the E02 script has 50-120 lines and no statistics, segmentation, MGL rewriting or SMF-writing function (fails on a planted one)

## Phase 4: User Story 2 - equivalence proof (P1)

- [X] T010 [P] [US2] Capture real studio outputs on D inputs (dev plans on a planted root, dev seeds) into tests/evidence/entries/e02/real/ with a sha256 manifest; key-presence test over the contract's key list (condition 9)
- [X] T011 [US2] Point tests/r6/e02/test_e02.py `ANALYSIS` at the oracle export (load path only, no assertion edit)
- [X] T012 [US2] Equivalence step tests/evidence/entries/equiv_entry.cmake: `mg_evidence equiv run --entry E02 --old-rev <oracle> --inputs dev|planted` (3 songs x 2 seeds max) and class I compare of ablated plan text and realised-note hashes; require 0 different fields
- [X] T013 [US2] Failure paths in tests/evidence/entries/test_entries.cpp and equiv_entry.cmake: one planted technical failure, one not_estimable (no S3 full/flat pair), one not_run (runner preflight stop) give the same records old and new; the five refusals and the planted extra and reordered calls (call-log check) give their record
- [X] T014 [US2] Register CTest `research.r7_equiv_e02` (label research, timeout 900) in tests/evidence/entries/CMakeLists.txt
- [X] T015 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e02.md: inputs and classes, per-field verdicts (from `mg_evidence equiv report`), failure records, constants census, code-identity fields (analysis_sha256, scripts hash), proposed path-map rows including the segment_notes -> `studio analyze form-score` row and section

## Phase 5: User Story 3 - constants and pinned behaviours (P2)

- [X] T016 [US3] Tests in tests/evidence/entries/test_entries.cpp: describe equals the old Python constants; overrides appear in result and manifest; planted registered-mode override refused; planted result with `overrides` rejected by the result check
- [X] T017 [US3] Pinned tests: ablation kinds as registered (five kinds -> arms), FOLLOW HARMONY not ablated, form score/boundaries/labels equal the old segmentation on D songs

## Phase 6: Polish

- [X] T018 Regenerate generated catalogs/docs touched by the new command (`mg_evidence --help` listing, docs/cli schema) and check `freeze --check` OK with the frozen text byte-unchanged
- [X] T019 Final `git merge main`, one full Release ctest through the token (`-j 8 --timeout 900`), `ctest -R "^(governance|docs)\."`, checklists 0 unchecked; evidence notes in quickstart.md

## Phase 7: Lead and research rulings of 2026-12-07 (new tasks; relayed by the lead)

- [X] T020 Condition 9/10: classify every studio key the entry reads from its emitter (src file:line) as required or optional; required missing -> exit 5 plus technical-failure record, optional keeps the old default exactly; one planted missing-key case; old silent defaults listed in the entry's equivalence report; condition 5 for E02: one planted case where the old script raised, same unit class (exit 5 technical-failure record)

## Dependencies

- Phase 1 -> Phase 2 -> US1 (T007 before T008) -> US2 (needs US1) ; US3 needs Phase 2 and T007.
- T003-T006 are shared with MG-931..934 and done once (first feature implemented).

## Parallel examples

- T010 runs beside T007/T008 (different files). T016 and T017 are independent of T012.

## Implementation strategy

MVP = Phase 2 + US1 + the equivalence of US2 on D inputs; then failure paths, constants and report.

## Phase 8: Convergence

- [X] T021 Add the planted registered result carrying `overrides` rejected by `mg_evidence entry check-result` (exit 5 `entry.validation.overrides_registered`) to tests/r6/e02/test_e02_entry.py per FR-009 (missing)
- [X] T022 Give docs/lab/engineering/rounds/round7/equivalence/e02.md a constants census table (constant, old value, new value, verdict) and the commit column in the proposed path-map rows per FR-012 (partial)
