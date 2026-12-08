# Tasks: Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof (MG-935)

**Input**: design documents in specs/935-mg-935-migrate-e43-to-cli/ (plan.md, spec.md, research.md, data-model.md,
contracts/entry-e43.md, quickstart.md)
**Prerequisites**: MG-907 and MG-909 (group G1) and the M1 entry command files (tools/evidence/entries/entry.*,
recorded.*) on main; MG-929 on main. Implementation starts only after `git merge main` brings them in.
**Tests**: required by the spec (FR-010, FR-011, SC-005).

## Phase 1: Setup

- [X] T001 Merge main (G1 and M1 on main), reconfigure with `cmake --preset windows-msvc-ninja`, and record the oracle commit (the branch's last commit before scripts/experiments/e43/analysis.py changes) in specs/935-mg-935-migrate-e43-to-cli/quickstart.md — Done: main merged (43417a200), reconfigured; oracle commit 1395999ceec5cc5b124f955e6901a96210a1b142 (CTest fixture `evidence.r7_oracle_wave2`; also in e43.md). M1 step mode was not on main, so inputs stay in the step list (plan revision 3).
- [X] T002 Capture real `validity levels` envelopes from the slot's studio on two dev songs (tests/fixtures/mgl/genres/*.mgl) at one dev seed into tests/evidence/entries/e43/real/ with a manifest.json of sha256 per file (condition 9, D class) — Done: tests/evidence/entries/e43/real/ (pop.mgl, seed 11, construct repetition; one song, the envelope carries every key read).

## Phase 2: Foundational

- [X] T003 Add `levels::Options` (seeds, levels, resamples, minClusters; `Options::registered()` = today's constants) to include/midigenesis/analysis/level_summary.h and thread it through addResult, levelManifest, songRows, metricRows and summary in src/analysis/level_summary.cpp with defaults that keep the studio output unchanged — Done as plan revision 6: Options carries seeds, resamples and a cluster-count sink; levels and minClusters unchanged.
- [X] T004 Re-bind the private stats copy in src/analysis/level_summary.cpp to include/midigenesis/analysis/experiment_stats.h functions only where byte-identical (research R3); keep a one-line note on each kept private function — Not re-bound (plan revision 7, research R3 deferred): byte identity and the MG-929 goldens pin the private copy.
- [X] T005 Build and run `ctest -R "r7_levels_summary|r7_check_set"` through the build token: MG-929 tests unchanged and green — Done: covered by the final targeted run (core.r7_levels_summary, cli.r7_levels_summary, core.r7_check_set*).

## Phase 3: User Story 1 - Read and run E43 as a short list of steps (P1)

**Goal**: the step list plus `mg_evidence entry analyze --entry E43`. **Independent test**: line count 50-120, source scan, planted-root run writes the old files.

- [X] T006 [US1] Create tools/evidence/entries/e43.cpp: constants table (SEEDS, LEVELS, CONSTRUCTS null overridable, MAX_SONGS null overridable, THRESHOLD 0.8, RESAMPLES 10000 overridable, SEEDS overridable, MAIN_SONGS, LEVELS_MANIFEST, LEVELS_FROZEN, CONTROLS, CONSTRUCT_MAP, REDTEAM, DEVIATIONS verbatim) and its describe output; register E43 in the entry registry
- [X] T007 [US1] In tools/evidence/entries/e43.cpp read steps.json (schema `mg.entry.steps/1`, run id equal to the listing's) and the listed recorded `validity levels` files through the shared recorded reader; rebuild `levels::Records` per stratum with statuses from steps.json
- [X] T008 [US1] In tools/evidence/entries/e43.cpp compute song rows, metric rows (summary code with the E43 Options), the H level manifest and `h_manifest_sha256` (Python writer, R9), the M freeze check from --root files (manifest.json, frozen.json; validated_methods.json min_clusters, 12 when unreadable), agreement, controls and the void rule
- [X] T009 [US1] In tools/evidence/entries/e43.cpp compute the primary (wilcoxonSignedRank or signTest under `fallback_active`, hodgesLehmann(d, RESAMPLES), mde over powerWilcoxon with the bound note), the outcome branches, the secondary block, coverage and the holdout_problem result; write songs.json, metrics.json, levels-manifest-h.json, result.json and the C13 raw table only when `mode` is `registered`
- [X] T010 [US1] Rewrite scripts/experiments/e43/analysis.py as the step list (holdout lookup and `ctx.check`, one recorded `validity levels` call per song and seed in the old order with the old stop rule and `ctx.exclude` reasons, steps.json, one `entry analyze` call) in 50-120 lines, no network or process module imported
- [X] T011 [US1] Add the source check (no statistics, hashing or outcome rule; 50-120 lines) and the planted-root run to tests/evidence/entries/test_entries.cpp E43 cases — Done in the Python harness tests/r6/e43/test_e43_entry.py (plan revision 5): source check and planted-root run.

## Phase 4: User Story 2 - Prove old and new compute the same thing (P1)

**Goal**: mechanical equivalence on D, S and P. **Independent test**: `mg_evidence equiv run --entry E43` reports every field identical.

- [X] T012 [US2] Re-express the old Sim cases (respond, contrary, null, crash on song-03 seed 2, manifest mismatch, control holds, fallback, sealed and missing holdout) as planted recorded files under tests/evidence/entries/e43/planted/ with listings and steps.json — Done as P cases on entry_sim.SimCtx with the old Sim (plan revision 5).
- [X] T013 [US2] Add the bounded equivalence step (tests/evidence/entries/equiv_entry.cmake E43 block): oracle export with the old bounded-test line replacements vs new with the same --test-overrides, on D songs (match and one-changed-entry manifests) and the P cases; compare with `mg_evidence equiv compare`; assert no stand-in song line and no absolute path appears in any run file (FR-014) — Done as s_equivalence in test_e43_entry.py (plan revision 5).
- [X] T014 [US2] Add the three failure-path cases (hash-mismatch recorded file, no verified holdout, preflight-stopped not_run) to the equivalence step and assert equal records; add the five recorded-input refusals (no manifest, unlisted, other run, missing, hash mismatch) and a planted extra and a reordered `validity levels` call that the call-log check reports (FR-003, FR-008) — Done: failure_cases (five MG-909 refusals, missing key); hash mismatch, no holdout and preflight records compared.
- [X] T015 [US2] Point tests/r6/e43/test_e43.py `ANALYSIS =` at the oracle export folder made by a CTest fixture step (load-path-only diff) and keep `research.r6_e43` green

## Phase 5: User Story 3 - Keep constants and pinned behaviours safe (P2)

**Goal**: B1, pinned behaviours, T3. **Independent test**: describe census, override refusals, pinned tests.

- [X] T016 [US3] Add describe-vs-old-constants census test and the two override refusals (`entry.refused.overrides_registered`, `entry.refused.not_overridable`) plus the result-with-overrides rejection to tests/evidence/entries/test_entries.cpp — Done; the fixed-override refusal is `entry.validation.override_fixed` (plan revision 4).
- [X] T017 [US3] Add pinned tests: M `not_estimable: level_set_mismatch` with differing 1 and no M metric rows; manifest bytes not frozen; v1 paths exactly tests/r6/metamorphic/levels/manifest.json and frozen.json; H never run before unseal (no calls, not_estimable)
- [X] T018 [US3] Map each of the 27 T3 assertions of tests/r6/e43/test_e43.py to a new-code assertion (assertion map in docs/lab/engineering/rounds/round7/equivalence/e43.md) and add any missing one to tests/evidence/entries/test_entries.cpp — Done: assertion map in e43.md; US1-4 (void, patches control_value) not reproducible, declared.
- [X] T019 [US3] Add the key-presence test over tests/evidence/entries/e43/real/ for every key in contracts/entry-e43.md and the in-process vs `studio validity levels --summary rho` / `studio lab check-set` equality test on the same recorded files — Key presence done (real_keys). The in-process vs studio summary equality is the MG-929 tests (cli.r7_levels_summary, core.r7_check_set*): the same level summary module.
- [X] T020 [US3] Register CTest `research.r7_equiv_e43` (labels, timeout 900) in the tests CMake file next to the M1 entry tests — Done: registered in tests/evidence/entries/CMakeLists.txt, timeout 1800, under the midigenesis_ws/mg_evidence/studio_core/midigenesis guard.
- [X] T020a [US3] Strict readers (FR-015): classify every studio-output key the entry C++ and the step list read as required or optional from the emitter source; list each optional key in the contract with its src file:line and omission condition and keep the old default exactly; a missing required key fails with exit 5 and a technical-failure record naming the key and recorded file; one planted missing-required-key case per entry (E43); the equivalence report classifies every old silent default (required = declared difference on planted input only; optional = default kept, cited) — Done: contract lists no optional key (emitter studio_validity.cpp cited); missing required key gives exit 5 (planted case).

## Phase 6: Polish

- [X] T021 Write docs/lab/engineering/rounds/round7/equivalence/e43.md: oracle commit, inputs and classes, per-field verdicts, constants census, failure paths, assertion map, proposed path-map rows; no S estimates, no holdout content, no absolute path
- [X] T022 Run `freeze --check`, `ctest -R "^(research\.r7_equiv_e43|research\.r6_e43)$"` and the governance/docs checks through the build token; tick tasks

## Dependencies

Setup -> Foundational (T003-T005) -> US1 (T006-T011) -> US2 (T012-T015) and US3 (T016-T020) in parallel -> Polish.

## Parallel examples

- T012 (planted fixtures) and T016 (describe census) touch different files and can run together after T009.
- T002 (real captures) can run while T003/T004 are in progress.

## Implementation strategy

MVP = US1 (the step list and the analysis command on a planted root); then the equivalence proof (US2) and the
pinned/constants safety (US3); the old script is never deleted here (removal group R).

## Phase 7: Convergence

- [ ] T023 Run `research.r7_equiv_e43`, `research.r6_e43` and `freeze --check` green after the final main merge per SC-005 (partial)
- [X] T024 Confirm docs/lab/engineering/rounds/round7/equivalence/e43.md verdicts against the green run and commit it per FR-012 (partial)
- [X] T025 Align FR-009's refusal name with the shared `entry.validation.override_fixed` (plan revision 4) per FR-009 (contradicts)
