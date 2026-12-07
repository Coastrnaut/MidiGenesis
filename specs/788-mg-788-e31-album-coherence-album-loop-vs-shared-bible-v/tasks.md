# Tasks: E31 album coherence: album loop vs shared bible vs independent songs (MG-788, pre-build)

**Input**: spec.md, plan.md, contracts/e31-result.md in specs/788-mg-788-e31-album-coherence-album-loop-vs-shared-bible-v/
**Tests**: test-first; named test `research.r6_e31` (simulation plus `--dry` bounded real entry in one test)

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-788`) and create specs/788-mg-788-e31-album-coherence-album-loop-vs-shared-bible-v/
- [x] T002 Freeze check: `python -I scripts/experiments/freeze.py --check` reports E31 with sha256 ceabaae6...2d03 unchanged
- [x] T003 Allow tests/r6/e31/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E31 analysis in scripts/experiments/")

## Phase 2: Foundational

- [x] T004 Register `research.r6_e31` (`test_e31.py` runs the simulation, then the bounded `--dry` run when midigenesis_ws exists) in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION `r6_e31: OK`, TIMEOUT 900); re-run `cmake --preset windows-msvc-ninja` on a committed tree

## Phase 3: User Story 1 - Primary contrast A vs B (P1)

**Goal**: the primary as registered, or `not_estimable` with the blocker reason while the build has no cross-track link command.
**Independent test**: planted albums in `research.r6_e31`.

- [x] T005 [US1] Write tests/r6/e31/test_e31.py: a simulated studio CLI (`auto album`, `album create`, `album add-track`, `album motif-map|relations|duplicates|sequence|arc`, `export`, and an optional `album links` with link rates and chance) and the cases of US1 AS1-AS4 (support, null, contrary, not_estimable without `auto album`) plus the blocker case (no `album links` -> not_estimable "the build has no cross-track link command" with every measurable secondary still reported); the AST check refusing socket, subprocess, urllib, http, requests, asyncio, ssl imports
- [x] T006 [US1] Implement scripts/experiments/e31/analysis.py: 24 album briefs (album i = R6-004 songs i..i+5 mod 24; keys/tempos from KEY/TEMPO lines; related_by_construction flags for main-02+main-03 and main-13+main-15), seeds from the runner (3 used), arm A via `studio auto album`, arms B and C via `album create --file` + `album add-track --mgl` (C with the bible emptied), probe `album links`; primary (seed-mean link rate minus chance, A minus B, related albums out; wilcoxon_signed_rank p_greater or sign_test under fallback, hodges_lehmann, MDE), outcome per spec FR-004, coverage, exclusions via ctx.exclude, DEVIATIONS notes (album briefs derived from R6-004; blocker), limitation note (FR-007); writes albums.json

## Phase 4: User Story 2 - Secondaries (P2)

**Goal**: secondaries on the same albums, each contrast's raw p once under its id.
**Independent test**: planted albums in `research.r6_e31`.

- [x] T007 [US2] Extend test_e31.py: B-C reported once paired by album brief (AS1); a related-by-construction album is out of the primary and in `sensitivity_with_related` (AS2); a planted diversity drop below C - 0.05 fails non-inferiority and the outcome is unchanged (AS3); a crashing call is excluded and listed (AS4)
- [x] T008 [US2] Implement in analysis.py: B-C, A-C and A-B.contour in `secondaries` (raw p, no adjusted value; B-C also with the MG-630 detector reported beside the all-voices one, descriptive), order percentiles (B classic-v1 via `album arc --order-profile classic-v1`, A chosen order via `auto album` sequence percentile), conformance per arm (relations pass share, duplicate flags, motif coverage verdicts), diversity A vs C from exported MIDI per-track pitch-class and onset profiles (mean pairwise distance, one-sided bootstrap lower bound, margin 0.05), near-duplicate pairs per album, evaluations used; keep every exported song via ctx.keep_song; write conformance.json and orders.json

## Phase 5: User Story 3 - Dry run and run of record (P1)

- [x] T009 [US3] Implement `--dry` in test_e31.py: run the real entry through tests/r6/runner/entry_plant.py on a planted root bounded to one album brief and one seed with the slot binaries; check manifest mode dry, the result schema and an outcome word (not_estimable with the blocker reason is accepted while the build lacks `album links`); print `skip: ...` without midigenesis_ws
- [ ] T010 [US3] Registered run of record on the R6-230 evidence build from a clean tree: `python -I scripts/experiments/run_experiment.py E31 --bin-root <main>/out/r6-evidence/<commit>`; commit docs/lab/engineering/rounds/round6/results/E-31/ (OPEN: waits for MG-769 and for the cross-track link product feature)

## Phase 6: Polish

- [x] T011 Add the E31 row to scripts/experiments/README.md
- [x] T012 Test-count check `ctest --test-dir build/windows-msvc-ninja -N -R "^research\.r6_e31$"` = 1; run it and record the log under .autonomy/evidence/MG-788/ (command, exit code, log sha256, revision)
- [x] T013 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`); blocker and divergence notes in plan.md

## Dependencies

T002-T004 before the stories; US1 (T005-T006) before US2 (same files); T009 after T006; T010 after MG-769 and the
link feature. Parallel: T003 and T011 [disjoint files]. MVP: US1 plus T009.

## Phase 7: Convergence

- [ ] T014 Compute within-album diversity A vs C (per-track pitch-class and onset profiles, mean pairwise distance, one-sided bootstrap lower bound, margin 0.05) in scripts/experiments/e31/analysis.py once `studio auto album` writes an album record for its final track branches (BLOCKED on the product feature named in plan Known issues) per FR-005 (partial)
- [ ] T015 Report B-C with the MG-630 detector beside the all-voices one in `secondaries` of scripts/experiments/e31/analysis.py once the cross-track link command exposes it (BLOCKED, same product feature) per FR-005 and Clarifications Q1 (missing)
