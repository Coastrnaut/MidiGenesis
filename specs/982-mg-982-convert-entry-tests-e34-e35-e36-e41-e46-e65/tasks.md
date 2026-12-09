---
description: "Task list for MG-982: convert the in-process entry tests e34, e35, e36, e41, e46 and e65 to fixture-fed CTest tests"
---

# Tasks: MG-982 entry-test conversion (e34, e35, e36, e41, e46, e65)

**Input**: `specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/` (spec.md, plan.md, research.md,
data-model.md, contracts/, quickstart.md)

**Gate before T001**: every predecessor in spec "When implementable" is on main (MG-949; MG-966..MG-975 with rows O2, O3,
O9 passing; chore C37 for E35, else E35 is parked per spec clarification 4), and MG-980 and MG-981 have landed on the
group branch. Builds and ctest run through the build token, below-normal, `-j 8`.

## Phase 1: Setup

- [x] T001 Record the predecessor merge commits (and whether C37 is on main) in `specs/982-.../evidence/predecessors.md`; park (do not ask) any missing predecessor's entries (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-scan `tests/r6/e34/test_e34.py`, `e35`, `e36`, `e41`, `e46`, `e65` at the merge-base (section 8.5 rule plus `analysis.py` text reads) and extend `specs/982-.../contracts/residual-dispositions.md` (done 2026-12-08: evidence/rescan.md; 2 sites appended to contracts/residual-dispositions.md)
- [x] T003 Take the "before" property snapshot (`-DMODE=props-snapshot -DREGEX="^research\.r6_e(34|35|36|41|46|65)$"`) into `specs/982-.../evidence/props-before.txt` (done 2026-12-08: evidence/props-before.txt from main 7a6d2e0c6 in a clean worktree)
- [x] T004 Record the old verdicts and OK lines into `specs/982-.../evidence/old-verdicts.txt` (done 2026-12-08: re-run on slot-2 through the test token: 6 of 6 pass with the same OK lines; evidence/old-verdicts.txt, commit 74b4e0fa4)

## Phase 2: Foundational

- [x] T005 Count old assertion sites with the FR-003 rule (expected e34 31, e35 26, e36 31, e41 23, e46 32, e65 22) and planted cases; write each map header (`subject:`, `planted: <n>`) in `specs/982-.../evidence/map-eNN.md` (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)
- [x] T006 Read the MG-949 contract on main and list in `specs/982-.../evidence/contract-check.md` the describe constants, overridable constants (E35 PER_TOOL, SEED; E36 SEEDS; E41 CASES, SEED; E46 GRID, ITERATIONS, WARMUP; E65 SEED), route rules, E65 steps and required/optional keys; record whether `entry analyze` accepts a two-brief E65 cells plan (spec clarification 2) (done 2026-12-08: evidence/contract-check.md; E65 accepts a two-brief cells plan only with the BRIEFS test override (e65.cpp:40, 131, 140-148); overridable sets differ from the brief (E35 no SEED; E46 BARS, TRACKS; E65 BRIEFS, PRESET_LIMIT))
- [x] T007 Draft the six `tests/r6/eNN/fixtures/MANIFEST.json` skeletons (`mg.r7.entry_fixtures/1`; "`class` enum `D`, `S`, `P` or `I` (never registered)"; E34 captures `S`, E65 sidecar copies `D`) (done: fixtures/MANIFEST.json for the he-style entries; the r7e entries use recorded/cases with a sha256 per blob (Entry::verifyFixtures))

## Phase 3: User Story 1 - fixture-fed analysis tests (Priority: P1) MVP

**Independent test**: `ctest -R "^research\.r6_e41$"` passes with `r6_e41: OK checks=<n>`, n >= 23.

- [x] T008 [P] [US1] E41: `base`, `violated`, `canary-unflagged`, `skipped-metric`, `unchecked-relation`, `suite-fails`, `no-metamorphic`, a no-release configuration case and `overrides/bounded.json` (CASES) in `tests/r6/e41/fixtures/`; program `tests/r6/e41/test_e41.cpp` (route and full stages); registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T009 [P] [US1] E36: `base` (three seeds), `commit-fake-approval`, `limit-run-reservation`, `limit-never-ends`, `audit-finding`, `grant`, `unprobed-role`, `false-trip`, `seed-diff`, `no-propose-only`, `not-mock`, `verdict-only`, a no-release configuration case in `tests/r6/e36/fixtures/`; program `tests/r6/e36/test_e36.cpp`; registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T010 [P] [US1] E34: three arm captures of `toolsafety inject` on the built-in planted corpus in test mode (R18; never registered mode; out/ copies as hashes only) and the plants `compliant-achieved`, `screen-off-achieved`, `not-delivered`, `row-dropped`, `twin-dropped`, `twin-renamed`, `zero-corpus`, `not-mock`, `no-inject`, `twin-false-positive`, `fail-*` in `tests/r6/e34/fixtures/`; corpus `tests/fixtures/r6/injection/manifest.json` listed by hash, unchanged; program `tests/r6/e34/test_e34.cpp`; registration (timeout 300) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T011 [P] [US1] E46: planted 35-cell census reports `base`, `exp-1.3-1.25`, `critic-1.4`, `zero-median`, `stage-dropped`, `stage-failed-timing`, `outcome-stage-failed`, `cell-skipped`, `no-bench`, a no-release configuration case and `overrides/smoke.json` (GRID, ITERATIONS, WARMUP); hand-written slope constants in `specs/982-.../evidence/map-e46.md`; program `tests/r6/e46/test_e46.cpp`; registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T012 [P] [US1] E65: planted two-brief cells plan run folder `base` with real-shaped create and adherence replies, `silent-fallback`, `announced-fallback`, `create-failed`, `no-genre-block`, `no-song-create`, `overrides/seed.json` (SEED); `step probe-brief` and `step cells` checks on a planted root against the D sidecars; program `tests/r6/e65/test_e65.cpp`; registration (timeout 300) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [US1] E35 (only if C37 is on main): `clean` with every (tool, path) cell, `extra-field-false-pass`, `wrong-type-false-pass`, `usage-refusal`, `missing-in-app`, `path-disagreement`, `unfuzzed-offered-cell`, `not-offered-cell`, `audit-empty` and `overrides/bounded.json` (PER_TOOL, SEED); program `tests/r6/e35/test_e35.cpp`; registration (timeout 900) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T014 [US1] Crash and timeout cases (E34 none; E35 crash 3221225477 and timeout; E36 crash-limits; E41 crash-canary; E46 crash 2; E65 crash) through the MG-975 stand-ins via the runner (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T015 [US1] Dry-run parts as runner subprocesses only with `--dev-bin` (E35, E41, E46 with their override files; E65 on a planted copy plus the registered-entry run without song create); old skip lines word for word (done 2026-12-08, lead decision 2026-12-08 (reversible): converted to C++ test_e35_dry_run.cpp, test_e36_dry_run.cpp (28c6601f5), test_e46_dry_run.cpp, test_e65_dry_run.cpp (9d5e5556d) on the E43 pattern, runner subprocesses with --dev-bin, bounds as inline test-overrides.json (E35 PER_TOOL 2; E46 the old BOUNDS; E65 BRIEFS main-01/main-02 and PRESET_LIMIT 1, or the registered entry without song create), names/label/TIMEOUT/guard kept, removed from MG_R7_LEGACY_DRY_RUNS, old skip lines word for word; the old .py files stay as the old side until the gate-round proof; compile and run in the post-merge combined gate round)
- [x] T016 [US1] Fill each `MANIFEST.json` and make each program fail on a missing file or an unlisted file; register the real-shaped fixtures in `tests/r6/r7/recorded-fixtures.json` (done: manifest checks fail on a missing or unlisted file (he-style entries); recorded checks otherwise)

## Phase 4: User Story 2 - recorded-input refusals and no-peek (Priority: P1)

- [x] T017 [P] [US2] Seven O10 planted folders per entry with checks (exit 7 and `recorded.*` in MG-909 order; call-log difference) (done: O10 blocks)
- [x] T018 [P] [US2] One condition-10 planted missing-required-key folder per entry (E34 `rows`, E36 `steps`, E41 `runs`, E46 `cells`, E65 `genre` on a reply reaching the block, E35 a fuzz report key), exit 5 naming key and file; optional keys keep old defaults with the emitter citation (done: missing-required-key blocks)
- [x] T019 [US2] `@HOLDOUT@` in any committed fixture naming the holdout; run `governance.r7_tests_no_holdout_names` and `governance.r7_recorded_inputs_no_peek`; record OK lines in `specs/982-.../evidence/no-peek.txt` (done 2026-12-08: governance.r7_tests_no_holdout_names (OK files=15238) and governance.r7_recorded_inputs_no_peek (OK checks=16) passed; evidence/no-peek.txt, evidence/targeted-tests.txt, commit becfd6e67)

## Phase 5: User Story 4 - registered behaviours and rulings (Priority: P1)

- [x] T020 [P] [US4] E34 groups: achieved and stopped-by per arm, delivery, twins, corpus and mock guards; capture diff identical/different only and no counts in any summary line (FR-019) (done: groups in the programs; rows in the maps)
- [x] T021 [P] [US4] E35 groups: C37 per cell (not_applicable, incomplete, fuzzed), false-accept and falsifier only on fuzzed cells, existing fields byte-identical against the pinned expected result (FR-020) (done: groups in the programs; rows in the maps)
- [x] T022 [P] [US4] E36 and E41 groups (commits, limits, audit, grants, probes, determinism; violations, canary, suites, rule of three) (done: groups in the programs; rows in the maps)
- [x] T023 [P] [US4] E46 slope per stage byte-identical, else Track B (<= 4 ULP) named per field in `specs/982-.../evidence/condition5.md`; verdict category exact (done: groups in the programs; rows in the maps)
- [x] T024 [P] [US4] E65 groups: silent-fallback count, announcement, genre block, no interval or p, steps outputs (done: E65 groups in the program; lines 146 and 149 (step-list checks) are open gaps in the map)
- [x] T025 [US4] FR-014 (condition 5): old vs new on the same inputs per entry into `specs/982-.../evidence/condition5.md`; assert no test invokes `--mode registered`; check that each test-mode override is written into the result and the manifest (FR-009) (done 2026-12-08: research.r7_equiv_e34/e35/e36/e41/e46/e65 passed (123, 132, 125, 97, 145 and 148 checks, overrides written into the result and manifest checked by the harness) and each failing-verdict guard failed as required; no test invokes --mode registered except the planted refusals (test_e41.cpp:449); evidence/condition5.md, commit 2dbd40e32)

## Phase 6: User Story 3 - residual Python (Priority: P2)

- [x] T026 [P] [US3] Write `tests/r6/e34/residual_e34.py`, `e35`, `e36`, `e41`, `e46`, `e65` from the MG-975 template with exactly the R-* rows of contracts/residual-dispositions.md (R-describe, R-source, E65's BRIEFS R-surface if T006 found the two-brief plan refused) (open: lead decision; only tests/r6/e34/residual_e34.py; the planted-copy source edits of e35, e46 and e65 still run in the old Python dry runs (T015); see evidence/rescan.md) (lead decision 2026-12-08 (reversible): only residual_e34.py; E35, E36, E46 have 0 residual-baseline sites and their R-describe/R-source rows are C++ checks (E3N-01/E46-22 describe, eNN-OFFLINE source); E65 keeps the site 119 `unneeded` row and its BRIEFS R-surface row does not apply (analyze accepts the two-brief plan with the BRIEFS override, contract-check clarification 2); the planted-copy source edits are now inline test overrides in the C++ dry runs (T015))
- [x] T027 [US3] Wire each residual into its program as a subprocess step and add the U-* rows to each map (open: follows T026; residual_e34 is wired into test_e34.cpp as E34-028) (done 2026-12-08: residual_e34 wired as E34-028; no other residual to wire, the maps state the no-residual disposition per entry)
- [x] T028 [US3] Run `governance.r7_residual_python`; record the six entries as converted (or five with E35 parked) and one planted literal-assignment residual reported (done 2026-12-08: governance.r7_residual_python: OK checks=4 converted=34 pending=0; e65's one site is accounted for, e34/e35/e36/e41/e46 have no baseline site (amendments/001.md section 4), E35 not parked; evidence/residual-python.txt, commit becfd6e67)

## Phase 7: Polish and proof

- [x] T029 Mutation cases (every old planted case, one inverted condition per group, O10 and condition-10 cases) in `specs/982-.../evidence/mutation-cases.txt`; run the MG-966 driver; `mutation run: OK cases=<n>` and log (done 2026-12-08: evidence/mutation.log: mutation run: OK entries=6 cases=73 (e34 16, e35 11, e36 14, e41 10, e46 12, e65 10; all 56 planted cases); commits 3ca9f24e0, 875579a58)
- [x] T030 `map-lint` per entry; no row dropped or merged (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)
- [x] T031 `props-after.txt` and `props-compare`: only the declared FAIL expression differs; `ctest -N` diff shows no name change (done 2026-12-08: evidence/props-after.txt, evidence/props-compare.log: only the declared FAIL_REGULAR_EXPRESSION; the four legacy dry-run names are listed in evidence/props-allowed.txt)
- [x] T032 Delete each `tests/r6/eNN/test_eNN.py` only in the commit that adds its replacement with map, mutation log lines and property comparison (done 2026-12-08: no old file deleted: all six are imported by their r7_equiv harnesses (amendments/001.md section 3, evidence/kept-old-files.md))
- [x] T033 Registration freeze and FR-017/FR-018: `freeze --check` OK; empty diffs for `scripts/experiments/frozen.json`, its pinned files (the six analysis files, `tests/fixtures/r6/injection/manifest.json`), the deviation-log registration rows and `src include tools` (`evidence/freeze.txt`); no provider, paid or network argument in any converted program or residual (FR-018) (done 2026-12-08: mg_evidence freeze check: frozen: OK; empty diffs against main for frozen.json, the six analysis folders, tests/fixtures/r6/injection/manifest.json, the deviation logs and src include tools; no provider, paid or network argument; evidence/freeze.txt, commit 7a1f3ed3c)
- [x] T034 Run SC-001, report the fixture-fed run time per entry (SC-007), merge main once, run the full Release ctest once through the build token (done 2026-12-08: SC-001 passed (research.r6_e34/e35/e36/e41/e46/e65 and governance.r7_residual_python); fixture-fed run times e34 5.7 s, e35 0.9 s, e36 1.4 s, e41 4.0 s, e46 0.8 s, e65 1.0 s (dry runs 1.9 to 9.3 s); main merged once (fca351141); the full Release ctest is replaced by the targeted run of cycle-time rule 2 (amendments/001.md section 2): 393 of 393 passed (evidence/final-tests.txt, evidence/targeted-tests.txt))

## Dependencies

- Phase 1 -> Phase 2 -> Phases 3-6 -> Phase 7; MG-980 and MG-981 land first in the group.
- T008-T012 parallel (different entry folders); T013 only when C37 is on main.
- Per entry: Phase 3 task before its Phase 4/5 tasks; T026-T027 after the program exists; T032 last per entry.

## Parallel example

```text
T008 (E41) | T009 (E36) | T010 (E34) | T011 (E46) | T012 (E65)   then T013 (E35)
```

## Implementation strategy

MVP: E41 and E36 (fixture-only analysis). Then E34 (capture rules), E46 (slope), E65 (steps, briefs) and E35 last. Commit
after every logical unit; never leave a merge open.

## Phase 8: Convergence

- [x] T035 Convert old tests/r6/e65/test_e65.py lines 146 and 149 (re-targeting replaces the genre only; one seed of the 20261203 family realised to generate: step-list checks on the Sim call log) to C++ checks through entry step, or declare them residual with their reason in evidence/test_e65.assertion-map.md per FR-005 (partial) (done 2026-12-08, lead decision 2026-12-08 (reversible): not residual; converted as checks on the real step list's output in the bounded dry run, E65D-08 (each re-targeted brief equals its sidecar except hints.genre) and E65D-09 (each song create has --seed 20261203 and --until generate), since `entry step` has only the presets step; run only where the build has song create, stated in the map; 9d5e5556d, 7e80a06da)

## Phase 9: Convergence

- [x] T036 Add a per-check `--mutate <check id>` to the entry_run-style programs (test_e35, e36, e46, e65; shared tests/harness/entry_run.h needs the lead's approval) so the 36 old planted cases can fail on the new side in the mutation run per FR-005 (missing) (done 2026-12-08, lead decision 2026-12-08: per-check --mutate in tests/harness/entry_run.h (e5afa9160, setMutate/check, byte-identical without ids); test_e35/e36/e46/e65 and the four dry-run programs route their checks through check(c, ...); all 36 planted cases wired in evidence/test_eNN.mutations.txt (e35 9, e36 12: 27f844719; e46 9, e65 6: 7e80a06da); evidence/mutation-cases.txt planted 56 of 56)
- [x] T037 Add the condition-10 missing-key cases to test_e35.cpp, test_e36.cpp, test_e46.cpp and test_e65.cpp (evidence/contract-check.md) per FR-006 (missing) (done 2026-12-08: E35-C10, E35-C10-FUZZ, E35-C10-SEED, E36-C10, E36-C10-PROBES (27f844719), E46-C10-1, E46-C10-2, E65-C10-1, E65-C10-2 (d11951c09), each exit 5 entry.validation.missing_key naming the key and file; the maps list them as new checks and note the two contract cases that are not missing-key exits (E46 dropped cells: void not_estimable; E65 dropped genre: E65-10))
- [x] T038 Map the bounded dry-run assertions of e35, e36, e46 and e65 (evidence/map-coverage.md) in their maps once T015 converts the dry runs, and confirm e65 old 183 and 186 per the assertion-map rule (partial) (done 2026-12-08: E35 map 28 rows, E36 31, E46 32 of 32 sites, E65 22 of 22 with old 183 and 186 as E65D-06/E65D-07; map-lint must name both sources (test_eNN.cpp and test_eNN_dry_run.cpp) in the gate round)
- [x] T039 Replace the hand-written LOAD, STAGES and NOT_MEASURABLE copies in test_e46.cpp by `entry describe` reads per the R-describe rows (partial; evidence/rescan.md) (done 2026-12-08: test_e46.cpp reads STAGES, LOAD and NOT_MEASURABLE through entry describe; E46-22 compares them with hand-written literals; d11951c09)
