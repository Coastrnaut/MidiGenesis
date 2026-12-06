# Tasks: E26 end-to-end autonomous rerun reproducibility (MG-825)

**Input**: specs/825-mg-825-e26-end-to-end-autonomous-rerun-reproducibility/ (spec, plan, research, data-model,
contracts/e26-result.md, quickstart)

**Tests**: requested, test-first (research.r6_e26).

**Hold**: Phases 1-5 are pre-built on planted bundles (schedule rule 1); Phase 6 (run of record) waits for MG-769 and
every other registered entry, and T017-T020 stay unticked until then.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Freeze check: confirm E26's entry sha256 `9e9e56eb0d65f73c322eda77ef2df08c8e96ea84e948507c00f06af0b8b68ea3` in docs/lab/round6/experiments-r6.md and scripts/experiments/frozen.json through `python -I scripts/experiments/freeze.py --check`
- [x] T002 Register research.r6_e26 (`python -I tests/r6/e26/test_e26.py`, label research, PASS_REGULAR_EXPRESSION `r6_e26: OK`, TIMEOUT 1800) in tests/r6/experiments.cmake beside research.r6_e39; reconfigure; `ctest -N -R "^(research\.r6_e26)"` gives Total Tests: 1
- [x] T003 Write deviations D1-D4 into the DEVIATIONS list of scripts/experiments/e26/analysis.py (written to deviations.md by the runner before any analysis)

## Phase 2: Foundational

- [x] T004 Implement the planted-bundle helpers in tests/r6/e26/test_e26.py: a small run folder (two entries `E-01/`, `E-02/` with result.json, manifest.json and a .mid file, plus run.log) bundled with evidence.py `bundle`

## Phase 3: User Story 1 - byte-identity verdict (P1)

**Independent test**: identical planted bundles -> support; one changed content file -> contrary naming it.

- [x] T005 [US1] Write the failing cases in tests/r6/e26/test_e26.py: three identical bundles -> support with equal roots and identity rate 1.0 (SC-001); one changed content file in B -> contrary listing exactly that path with entry `E-02`, stage (file name) and offset (US1/AC2); a file only in A' -> contrary (pair A-A_repeat); environment-only differences (run.log, timestamps) -> support with the fields listed (US1/AC3, SC-003)
- [x] T006 [US1] Implement `compare_arms(a, a_repeat, b)` and `census(...)` in scripts/experiments/e26/analysis.py on evidence.compare_bundles: per pair content_files (union of content paths), identical, identity_rate, mismatches with `classify(path)` (entry from `E-NN/`, stage from the file name, lineage when present, else `lineage: absent`) (FR-003, FR-004)
- [x] T007 [US1] Implement `outcome(...)` per FR-007 and the result fields of data-model.md: primary estimate = identity rate A vs B, `mde` "not_applicable (census)", `content_roots`, no p; `family: null`, `moves: []`; secondaries incl. wall time per stage per arm from the raw entry manifests (`stage_times`, descriptive, FR-005); census.json (`mg.r6.e26.census/1`) written to the run folder

## Phase 4: User Story 2 - positive control (P1)

- [x] T008 [US2] Add the failing cases: control detected cleanly -> recorded detected (US2/AC1, SC-002); a control pair with an extra differing file -> not_estimable naming it; a control pair without the token -> not_estimable "positive control not detected" (US2/AC2); an arm bundle holding `content/control/` -> not_estimable (US2/AC3)
- [x] T009 [US2] Implement `plant_control(run, token)` (writes `control/e26-token.txt`), `control_check(run_a, work)` (two copies, two tokens, bundled and compared; exactly the token path must differ) and `release_problems(bundle)` in scripts/experiments/e26/analysis.py (FR-006)

## Phase 5: User Story 3 - incomplete runs visible (P2)

- [x] T010 [US3] Add the failing cases: an arm with a failed step (exit code 1) or no bundle -> not_estimable naming arm, step and exit code, nothing re-run (US3/AC1); `not_run` lists that differ between A and B -> listed and contrary (US3/AC2); an invalid bundle -> not_estimable naming the arm
- [x] T011 [US3] Implement `run_arm(ctx, name, ...)` (A and A_repeat: `evidence.py run-all --rerun-all --bin-root <build> --out <run>` then `bundle`; B: the clean-room steps of evidence.py (worktree add --detach, `cleanroom_build`, `run-all --rerun-all`, bundle, worktree remove and prune, checkout state before and after; deviation D4)), each step's exit code recorded once, a failure listed with `ctx.exclude`; `analyze(ctx)` returns not_estimable "arms not run: dry run without the evidence build" when the runner is not in registered mode
- [x] T012 [US3] Run research.r6_e26 on planted bundles; `r6_e26: OK`

## Phase 6: Run of record (HELD: after MG-769 and every other registered entry)

Held 2026-12-06 (pre-build): T017-T020 stay open until MG-769 passes and every other registered entry has its result.

- [ ] T017 Confirm every other registered entry has a recorded result on the R6-230 evidence build (ledger) and out/r6-evidence/<commit> exists
- [ ] T018 Run `python -I scripts/experiments/run_experiment.py E26 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree (FR-008)
- [ ] T019 Check results/E-26/ (manifest fields of FR-008, census.json, result.md) and extend test_e26.py's result check to the recorded result
- [ ] T020 Commit docs/lab/engineering/rounds/round6/results/E-26/ and regenerate the results registry (`evidence.py results write`); report the outcome with its quoted Back-to-the-paper field

## Phase 7: Polish

- [x] T013 [P] Add the E26 row to scripts/experiments/README.md
- [x] T014 Bounded runner dry run in tests/r6/e26/test_e26.py: the real E26 entry on a planted root (entry_plant.EntryRoot) without binaries ends not_estimable "arms not run" with deviations D1-D4 in deviations.md and no studio call
- [x] T015 AST check in test_e26.py: the analysis imports no network module (FR-009); subprocess only for evidence.py
- [ ] T016 Run `ctest --preset agent-ninja-release -R "^(research\.r6_e26|governance\.|docs\.)"` through the build token

## Dependencies

- Phase 1 -> Phase 2 -> US1 -> US2 -> US3 -> Polish; Phase 6 (held) after everything. T013 can run beside T012.

## Implementation strategy

Pre-build Phases 1-5 and 7 on planted bundles; record nothing. The run of record is one command once every other entry
has its result.

## Phase 8: Convergence

- [ ] T021 Name the writing engine or script of each mismatch from `evidence.lineage_query` when the arm run folder has a lineage/ folder, else keep `lineage: absent`, in scripts/experiments/e26/analysis.py, with a planted case in tests/r6/e26/test_e26.py per FR-004 and plan D2 (partial)
- [ ] T022 Make a clean-room arm that left the main checkout changed give not_estimable naming it in scripts/experiments/e26/analysis.py `judge`, with a planted case per FR-009 (partial)
