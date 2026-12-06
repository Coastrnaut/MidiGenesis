# Tasks: E17 seam baseline (MG-785, R6-055), pre-built to the pre-MG-769 boundary

**Input**: specs/785-mg-785-e17-seam-baseline/ (spec.md, plan.md, research.md, data-model.md, contracts/e17-analysis.md)

**Tests**: requested (`research.r6_e17`, spec FR-012, SC-001).

## Phase 1: Setup

- [X] T001 Create scripts/experiments/e17/analysis.py with the module docstring (entry, rulings, outcome rules, no-measure rule) and constants SEEDS, PAIRS, HITS, VARIANT_SET_SHA256, MARGIN, MDE
- [X] T002 [P] Register research.r6_e17 in tests/r6/experiments.cmake (`python -I tests/r6/e17/test_e17.py`, LABELS research, PASS_REGULAR_EXPRESSION "r6_e17: OK", TIMEOUT 300)

## Phase 2: Foundational

- [X] T003 Implement `studio_route(catalog)` (the one MG-891 adapter: snapshot with --engine-mode/--out, analyze --all with --engine-mode; optional melody-only mode) and the realise/analyse call pair in scripts/experiments/e17/analysis.py
- [X] T004 Implement the per-realisation record (seam boundaries, scored_notes, realisation assertions, cadence scope, transition counts, engine-fallback warnings, SMF sha256 and signed/absolute density from smf.py) in scripts/experiments/e17/analysis.py

## Phase 3: User Story 1 - Registered E17 analysis is ready to run (P1)

**Independent test**: `research.r6_e17` planted 24 x 5 x 2 envelopes give hand-computed primary numbers.

- [X] T005 [US1] Write the Sim studio CLI and the primary planted case (song rate PAC/IAC/HC over all boundaries, undefined = 0, seed mean over paired seeds, exact one-sided Wilcoxon, HL, bootstrap CI, outcome support/null/contrary) in tests/r6/e17/test_e17.py
- [X] T006 [US1] Implement the primary, outcome rule (one primary p; contrary by CI), sign-test counts and fallback, MDE in scripts/experiments/e17/analysis.py
- [X] T007 [US1] Implement M4a refusal (`m4a_assertion_missing`), B3 subtype-only reading, seeds refusal (`seeds_differ`), failed-seed pairing and technical exclusions, and add their planted cases to tests/r6/e17/test_e17.py

## Phase 4: User Story 2 - Rulings enforced mechanically (P1)

**Independent test**: planted inputs per ruling in `research.r6_e17`.

- [X] T008 [US2] Implement definability (undefined share, HL + CI, 0.10 rule), defined-only secondary (pair by section index), bounds and the `definability_confound` null in scripts/experiments/e17/analysis.py, with planted cases in tests/r6/e17/test_e17.py
- [X] T009 [US2] Implement note identity voids, MG-766-off equality (melody-only mode or transition counts) with density by_construction and the R6-200 attribution, in scripts/experiments/e17/analysis.py, with planted cases in tests/r6/e17/test_e17.py
- [X] T010 [US2] Implement the `sep/1` refusal (`sep1_missing`) with monophonic/polyphonic strata diagnostics and the related-by-construction sensitivity row (main-02/03, main-13/15) in scripts/experiments/e17/analysis.py, with planted cases in tests/r6/e17/test_e17.py

## Phase 5: User Story 3 - Secondaries and exploratory transition secondary (P2)

- [X] T011 [US3] Implement M6 secondaries (`E17.secondary.<name>`, raw two-sided p, Holm family note) and TOST rows (`E17.secondary.noninferiority.<metric>`, margin 0.05, p_raw = TOST p only) in scripts/experiments/e17/analysis.py, with planted cases in tests/r6/e17/test_e17.py
- [X] T012 [US3] Implement the exploratory block (variant folder, set hash aa7fac01...585c plus per-plan hashes, DiD per song, HL + bootstrap, no p, manipulation check, TRANSITION fallback exclusions, statuses run/not_run/refused) in scripts/experiments/e17/analysis.py, with planted cases (match, mismatch, missing) in tests/r6/e17/test_e17.py

## Phase 6: User Story 4 - No measurement of boundary-aware output (P1)

- [X] T013 [US4] Implement the route refusal (`studio_route_missing`) before any realisation and assert in tests/r6/e17/test_e17.py that the Sim saw no call at all in that case and that every seam value came from planted envelopes; assert the result passes run_experiment.validate (one primary p, ids on secondaries, no adjusted key)

## Phase 7: Polish

- [X] T014 [P] Add the E17 row to scripts/experiments/README.md
- [X] T015 Run `research.r6_e17` and `^(governance|docs)\.` on the slot build; record the result in this file (done: research.r6_e17 passed (48 checks, simulated CLI only, no product binary run) and ^(governance|docs). green on the slot build after the governance fixes (347409276, c9f949b1f, 7f0829cee, 579115e11); full Release ctest 1637/1637 at 579115e11, .autonomy/evidence/MG-785/slot8-full-suite.txt)
- [ ] T016 Run of record, only after MG-769, MG-890 and MG-891 pass (OPEN until then; stays unticked so `mg_ledger set pass` refuses MG-785 before that): `run_experiment.py E17` on the frozen build (MG-769 evidence freeze), with MG-890 `sep/1` and the MG-891 studio route; re-check `studio_route` on it; record the result

## Phase 8: Convergence (MG-891 route adaptation, lead decision 2026-12-06; research rulings research/paper 2089d8077)

- [X] T017 Treat `--input` and `--seed` as global studio options in `studio_route()` (GLOBAL_OPTIONS; SNAPSHOT_PARAMS and ANALYZE_PARAMS list only per-command keys) and pass `--seed S` on every call, so `seams` and `realisation` are the seed-S song (scripts/experiments/e17/analysis.py); route adaptation only, no analysis choice changes
- [X] T018 Remove the `--humanize on` path: the scored analyze passes `--humanize off --groove 0`; the step-6 identity call is the default user realisation (no humanize/groove options) and is reported as `identity_check: holds by construction` when its realisation shows humanize off and groove 0 (computed otherwise, never skipped) (scripts/experiments/e17/analysis.py)
- [X] T019 Per-call assertions: `realisation` = seed S, humanize off/false, groove 0 on the snapshot and the scored analyze (seed S on the default call) -> else `m4a_assertion_missing`; analyze `seams.scored_notes.notes_sha256` equals the `realisation.notes_sha256` snapshot reports for the notes it realised (same scored-notes rule; not the SMF read-back, because the SMF writer shortens same-pitch overlaps, e.g. main-13) -> else `notes_sha256_mismatch`; `--seed S` on every call (scripts/experiments/e17/analysis.py)
- [X] T020 Keep the simulated CLI in step with the real options (catalog without input/seed, `--seed` only, realisation on snapshot and analyze, the snapshot realisation notes hash) and add planted cases for a wrong-seed snapshot realisation, a notes mismatch and the `holds by construction` report (tests/r6/e17/test_e17.py; research.r6_e17 stays simulated: 53 checks, no product binary run)
- [X] T021 Read the real studio envelope shapes: registry values from `report.metrics` (a list of {id, value, unknown}) and engine-fallback warnings as envelope text lines; the simulated CLI emits the same shapes. Open adapter note for the lead: no studio output carries `transition_counts`, so the MG-766-off check falls back to it only when no transition-off engine mode is catalogued (scripts/experiments/e17/analysis.py, tests/r6/e17/test_e17.py)
- [X] T022 Divergence (research 603b92af9): seams are scored on the realised in-memory notes, while the kept .mid files can differ at same-pitch overlaps the SMF writer shortened; the result states `smf_overlap_rewrites` (count per song summed over seeds and modes, total, units reporting) from snapshot `output.overlap_rewrites` (MG-891), with a planted case in tests/r6/e17/test_e17.py

## Dependencies

T001 → T003 → T004 → US1 (T005-T007) → US2, US3, US4 (any order) → T014-T015; T016 waits on MG-769, MG-890, MG-891.
Parallel: T002 and T014 with anything.

## Implementation strategy

MVP = US1 plus US4's refusal; then US2, US3. T016 stays open in this feature.
