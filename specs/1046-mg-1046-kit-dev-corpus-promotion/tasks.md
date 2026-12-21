# Tasks: Kit dev corpus, regression check and promotion record (MG-1046)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement only after MG-1045 is implemented on this branch. Tests are requested by
the spec (SC-001..004) and are written before the code.

## Phase 1: Setup

- [X] T001 Add `tools/evidence/kit/promote/{corpus,regress,promote,report}.cpp` to `tools/evidence/CMakeLists.txt`; register `kit corpus check|diff`, `kit regress`, `kit promote`, `kit report`
- [X] T002 [P] Register `evidence.r8_kit_prom_{corpus,determinism,regress,record,drift}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/promote.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600, pass on exit status only

## Phase 2: Foundational

- [X] T003 Write `resources/kit/corpus/kit-dev-v1.json` (`mg.kit.corpus/1`, 12 synthetic briefs per research R1, splits dev 8 / withheld 4, sha256 over canonical JSON without the `sha256` field) and `resources/kit/corpus-exclusions.json`
- [X] T004 Implement corpus load and validation in `tools/evidence/kit/promote/corpus.cpp`: hash, "briefs 1-500, ids unique", splits disjoint and covering, exclusion names as case-insensitive whole words; refusals `corpus_hash`, `corpus_size`, `corpus_dup_id`, `corpus_excluded`
- [X] T005 Wire corpus references into MG-1043 `kit plan`: unknown id/version → `evidence.kit.corpus_unknown`; `purpose: tuning` naming `withheld` → `evidence.kit.withheld_tuning`

## Phase 3: US1 versioned corpus, deterministic (P1)

- [X] T006 [US1] Test mode `corpus`: v1 ok; planted bad hash, 0 briefs, 501 briefs, duplicate id, excluded name each refused with its code
- [X] T007 [US1] Test mode `determinism`: baseline definition on v1 dev split, 3 seeds, two runs; 24 attempts each; equal artifact sha256; spy real sends 0; version 9 refused; record the wall time of each run in the test log (plan goal under 60 s, reported, not asserted)

## Phase 4: US2 planted regression (P1)

- [X] T008 [P] [US2] Add test-only operation `planted_boundary/1` (research R4) to the test operation table only (compile flag set in `tests/evidence/CMakeLists.txt`), never the shipped catalog
- [X] T009 [US2] Implement `kit regress` in `tools/evidence/kit/promote/regress.cpp`: refuse different corpus version or seeds (`not_comparable`); diagnostics `boundary_crossing` (melody-role notes ending after their section end) and `offgrid_at_boundary` (drum-role onsets in a section's first bar not on a PPQ/4 multiple); output `mg.kit.regress/1` with no quality field; exit 5 when the candidate has findings
- [X] T010 [US2] Test mode `regress`: baseline vs planted → both diagnostics, one per section per brief, baseline 0; self-comparison 0; report keys checked against the closed list

## Phase 5: US3 promotion record (P1)

- [X] T011 [P] [US3] Fixtures `tests/evidence/kit/promote/record-*.json` (valid technical, `all` use case, extra `score` field, owner_listening without packet key, stale base, supersedes)
- [X] T012 [US3] Implement `kit promote` in `tools/evidence/kit/promote/promote.cpp`: closed schema (`reviewer` 1-100 chars, `date` ISO date, `limits` non-empty); evidence-level table (technical → comparison roles only; owner_listening → `packet_key_sha256` and `pairs_judged >= 1`; study → `registration_id`); `base` must be the last promoted version in `--records` (`base_stale`); write-once `<sha256>.json` via temp and rename (`record_exists` when bytes differ); refuse a subject version absent from the cited comparisons; `retire_candidate` requires `callers[]` (may be empty only with `callers_checked: true`)
- [X] T013 [US3] Test mode `record`: valid record validates and is named by its sha256; too-broad, score field, uncited listening and stale base refused; identical rewrite is a no-op

## Phase 6: US4 drift and withheld (P2)

- [X] T014 [P] [US4] Fixture `tests/evidence/kit/promote/kit-dev-v2.json` (2 dev briefs added, 1 dev brief edited)
- [X] T015 [US4] Implement `kit corpus diff` (`mg.kit.corpus_change/1`; same version refused) in `tools/evidence/kit/promote/corpus.cpp` and `kit report` grouped by corpus id and version in `tools/evidence/kit/promote/report.cpp`
- [X] T016 [US4] Test mode `drift`: change record 2 added, 1 edited; report groups 24 and 30 planned units, no combined row; edited brief under the old version refused by hash; withheld tuning definition refused

## Phase 7: Polish

- [X] T017 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results here
  Results 2026-12-10 (slot-1, test token, Release Ninja, head after da5adfc94): r8_kit_ plus evolution.scoped_request 39/39 passed; docs 49/49 passed; governance 350 run: the 16 wrong_build stale-binary failures (r6_runner_*, r6_pipeline_reuse, r6_selfcheck_*, r6_reproduce_*, r6_release_*, r6_evidence_build_configurations) pass on a fresh full build (rerun 16/17), r6_model_ref_single_source fixed and passing, quality_gate and quality_gate_negative pass after the T11 fake-key fix (da5adfc94); remaining failures are the known integ ones not to fix: EBR-007 (r6_evidence_build_record), r8_dispositions, r8_spec_readers, r8_loc_census.
- [X] T018 Note the MG-1069 seam in `specs/1046-mg-1046-kit-dev-corpus-promotion/plan.md` (record id = file sha256; no lifecycle writes here)

## Dependencies

Setup, then Foundational (corpus before any story). US1 before US2 (regress uses runs). US3 needs only records
(after MG-1044) and can run beside US2. US4 after US1.

## Parallel examples

T008, T011, T014 (fixtures and the planted operation) together.

## Implementation strategy

MVP: US1 + US2 (AC01, AC02). Then US3 (AC04), US4 (AC05).

## Phase 8: Convergence

- [X] T019 Add the MG-1045 check that applies without a lock set (`import_failed`: an artifact that the product SMF reader refuses, with MG-1045's fault name) to `kit regress` as a third diagnostic with per-run counts and briefs, and check it in the regress mode (baseline and planted 0; a planted unreadable artifact counted) per FR-004 (partial)

## Phase 8: Research rulings 2026-12-10 section 21 (a5 item 6b; branch round8/r8-rulings-a5a7)

- [X] T020 FR-004 counting units: `tools/evidence/kit/promote/regress.cpp` reports per diagnostic its `unit` (`note`, `onset`, `artifact`) and per run an `arms` list (`arm`, `count`, `attempts`, `attempts_affected`, `briefs`), never pooled; the exit-5 detector reads every arm
- [X] T021 Update the regress mode of `tests/evidence/kit/promote.cmake` (per arm 72 over 24 attempts, all affected; units named; planted unreadable artifact is 1 finding in 1 attempt) and run `evidence.r8_kit_prom_*` and `^(governance|docs)\.` through the test token (the test code is on main since 650d32cdc, read against FR-004 2026-12-12; only the run is open: run deferred to the final test run)
- T021 run (2026-12-20, slot-7, through the test token): `evidence.r8_kit_prom_*` 5/5 pass (corpus, determinism, regress, record, drift).
