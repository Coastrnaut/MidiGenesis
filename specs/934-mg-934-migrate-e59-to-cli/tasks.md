# Tasks: Migrate E59 trivial-generator contrast to the CLI with its equivalence proof (MG-934)

**Input**: design documents in `specs/934-mg-934-migrate-e59-to-cli/` (plan.md, spec.md, research.md, data-model.md,
contracts/entry-e59.md, quickstart.md)
**Prerequisites**: MG-909, MG-907, MG-919, MG-902, MG-899, MG-901 on main (`git log main`), the shared entry command of
MG-930 (its T003-T006), then `git merge main` and reconfigure `cmake --preset windows-msvc-ninja` in the slot.
**Tests**: required by the spec (FR-006, FR-008, FR-010, FR-012).

## Phase 1: Setup

- [x] T001 Merge main once the predecessors are on main, resolve and commit in one go, reconfigure the slot preset; record the oracle revision (merge-base before the E59 rewrite) in specs/934-mg-934-migrate-e59-to-cli/quickstart.md
- [x] T002 Reuse the MG-930 oracle export fixture (tests/evidence/entries/CMakeLists.txt) for scripts/experiments/e59 and add the E59 oracle harness that sets the module SONGS (and, if the comparator refuses them, SEEDS) to development values, as the old test sets module constants (H7)

## Phase 2: Foundational

- [x] T003 Confirm the shared entry command and recorded-input reader (tools/evidence/entries/entry.cpp, recorded.cpp) read steps.json `items`, `controls` and `cards_call` ("MG-909 call numbers or null"); extend the loader only if E59 needs it
- [x] T004 Make the analysis envelope able to carry `cluster_bootstraps` and the step list hand them to the runner's MG-721 check (tools/evidence/entries/entry.cpp, scripts/experiments/e59/analysis.py) (H5)

## Phase 3: User Story 1 - short step list (P1)

- [x] T005 [US1] Implement items in tools/evidence/entries/e59.cpp: score status from the listing exit code and envelope (`observed`, `no_report`, `excluded:timeout`, `excluded:exit N`, `refused:exit N`), metric values from `result.report.metrics[]`, the old composite reader (`result.composite.score`, else a `composite` report metric), directions from `metrics card --all` (conformance and guard claim higher)
- [x] T006 [US1] Implement controls.json in tools/evidence/entries/e59.cpp from the recorded `lab control` results (unit, old kind name, song, seed, shape {tempo_usec, metre, quarters in Python float form}, sha256; `generator_seed_family` BOOT_SEED; indent 1, sort_keys) (H3)
- [x] T007 [US1] Port `separation`, `rank_auc` and the bootstrap loop literally in tools/evidence/entries/e59.cpp (one RandomStream(BOOT_SEED) per row, ref then ctrl draws, clusters then units when clustered, 10,000 resamples, quantile7 at 0.025/0.975, Python round to 6 places, share at or below 0.75, method text) (H4)
- [x] T008 [US1] Implement `table`, the recorded-plan sets per provider (never pooled; prompt counts and notes against 30), per-metric.json, the secondaries with ids and raw p, the secondary block (headline list and source, headline_not_estimable, prompt clusters, permutation note D4, composite_by_generator), coverage, and the outcome rule with every old reason text in tools/evidence/entries/e59.cpp
- [x] T009 [US1] Constants table and `describe` in tools/evidence/entries/e59.cpp (contracts/entry-e59.md list, deviations D1-D8); SONGS and SEEDS overridable in test mode only
- [x] T010 [US1] Rewrite scripts/experiments/e59/analysis.py as the step list (50-120 lines): reference snapshots (old argv), one declared `lab control --kind constant|arpeggio|random --like REF.mid --seed S --out controls/<kind>-<song>-s<seed>.mid` per control in the old order, keep_song for controls, `metrics card --all`, `analyze --all --input` per item (no `--composite`), recorded plans through corpus.py, steps.json, then `mg_evidence entry analyze --entry E59`
- [x] T011 [US1] Source check in tests/evidence/entries/test_entries.cpp: the E59 script has 50-120 lines and no SMF-writing, generator, shape, AUC, bootstrap, table or outcome function (fails on a planted one)

## Phase 4: User Story 2 - equivalence proof (P1)

- [x] T012 [P] [US2] Capture real studio outputs on development songs (snapshot, `lab control` for each kind, `analyze --all --input`, `analyze --all --composite --input`, `metrics card --all`) into tests/evidence/entries/e59/real/ with a sha256 manifest; key-presence test over the contracts/entry-e59.md key list (condition 9)
- [x] T013 [US2] Point tests/r6/e59/test_e59.py `ANALYSIS` at the oracle export (load path only, no assertion edit); its 35 assertions pass
- [x] T014 [US2] Equivalence step in tests/evidence/entries/equiv_entry.cmake: `mg_evidence equiv run --entry E59 --old-rev <oracle> --inputs synthetic --dev-bin` (at most 3 development songs of non-R6-004 lengths, the overrides of H7 on both sides) and `equiv compare --class I` of the R6-004 realised references and their controls (no statistic); require 0 different fields besides the listed `overrides` block; the declared `lab control` calls are the only call-plan additions
- [x] T015 [US2] Failure paths in tests/evidence/entries/test_entries.cpp and equiv_entry.cmake (planted cases only here): a crash or timeout of a call (technical failure), an unobserved item and a missing composite (not_estimable), the runner not_run record; the five MG-909 refusals and the planted extra and reordered calls give their record
- [x] T016 [US2] Register CTest `research.r7_equiv_e59` (label research, timeout 900) in tests/evidence/entries/CMakeLists.txt
- [x] T017 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e59.md: inputs and classes, per-field verdicts (from `mg_evidence equiv report`), failure records, constants census, the `overrides` note, code-identity fields, proposed path-map rows, and the H1 proposal to research (`--composite` in the registered run)

## Phase 5: User Story 3 - pinned behaviours and constants (P1)

- [x] T018 [US3] Three pinned tests in tests/evidence/entries/test_entries.cpp: `lab control` SMF byte-identical to the oracle's write_smf(make_control(...)) for 3 kinds x the registered SEEDS on every S and class I shape; a result without a composite gives not_estimable with the D2 reason even when metrics would allow one (D7); the composite read from the captured `--composite` envelope equals its `composite.score`
- [x] T019 [US3] Tests: describe equals the old Python constants; overrides appear in result.json and manifest.json; planted registered-mode override refused (`entry.refused.overrides_registered`); planted result with `overrides` rejected by the result check

## Phase 6: Polish

- [ ] T020 `freeze --check` OK with entry text, claim-table rules, multiplicity registry, decision-rules.md and pre-run rows byte-unchanged; final `git merge main`, one full Release ctest through the token (`-j 8 --timeout 900`), `ctest -R "^(governance|docs)\."`, checklists 0 unchecked; evidence notes in quickstart.md

## Phase 7: Lead and research rulings of 2026-12-07 (new tasks; relayed by the lead)

- [x] T021 Research ruling (E59 --composite, a runner fix): the step list calls `studio analyze --all --composite --input`; deviation D9 in `entry describe`; (a) cite MG-895 `cli.r6_studio_analyze_composite` and add the SMF check (studio composite = legacy `midigenesis analyze` composite on the S references) to research.r7_equiv_e59; (b) a missing composite key fails the analysis (exit 5, runner not_run with a technical-failure record), planted case; an emitted null stays not_estimable (D2); (c) the composite is read only from `result.composite.score` of the real-shaped capture, no fallback
- [x] T022 Condition 9/10 (lead rule, research condition 10 at 19c917bfd): every studio key E59 reads is classified from its emitter (src file:line) as required or optional; required keys missing fail with exit 5 (`entry.validation.missing_key` / `key_type`) and the runner's technical-failure record; optional keys keep the old default exactly; planted missing-key cases; the old silent defaults listed in docs/lab/engineering/rounds/round7/equivalence/e59.md and contracts/entry-e59.md
- [x] T023 Condition 5: one planted case per class showing the oracle and the new analysis give the same unit class where the old script raised (not_run) and where it excluded a unit (crash), in research.r7_equiv_e59 and e59.md
- [x] T024 S equivalence against the oracle copy with the same `--composite` argv (declared difference against the pristine oracle) and real-shaped captures in tests/evidence/entries/e59/real/ (sha256 manifest)

## Dependencies

Setup -> T003/T004 -> T005 -> T006/T007/T008/T009 -> T010 -> US2; US3 after T005-T009. T012 runs beside T005-T009.

## Parallel examples

- T012 (captures) beside T005-T008. T018/T019 independent of T014.

## Implementation strategy

MVP: T005-T010 with the S equivalence of T014; then failure paths, pins, constants, report.
