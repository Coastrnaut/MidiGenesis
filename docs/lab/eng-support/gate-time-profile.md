# Gate-time and CI profile (RP-166)

> Note 2026-12-05: the Python scripts named here were current when this was written. The Round 6 tooling work (MG-836..869) has since replaced most of them with `mg_repo_check`, `mg_ledger` or `cmake -P` under the same CTest names; `docs/lab/process/cpp-tooling-renames.md` maps the old names to the current tools.

Research study for engineering, 2026-12-03. This is read-only measurement. No product file, build or gate was touched.
Proposals are backlog until engineering or the owner adopts them.

## 1. Scope and sources

- **Local gates**: the run-gates.ps1 manifests `.autonomy/evidence/<MG>/<run>/manifest.json` in the shared checkout
  C:\GIT\MidiGenesis. They hold `duration_s`, `exit_code` and `source_revision` per step. The ctest step logs sit
  beside them. All paths below are relative to C:\GIT\MidiGenesis.
- **Test properties**: RUN_SERIAL markers in `tests/**/CMakeLists.txt` and `tests/*.cmake`, and the test presets in
  `CMakePresets.json` (`jobs` 16, `timeout` 600 for windows-msvc-release). Both were read from the research worktree.
- **CI**: read-only `gh run list --workflow windows-ci --limit 1000` returned 396 runs, from 46347464602 (2026-11-30)
  to 47243380729 (2026-12-04T01:25Z). The study also read `gh run view <id> --json jobs` for 55 completed runs since
  2026-12-01 and `gh run view <id> --log-failed` for 23 failed runs. The workflow file is `.github/workflows/windows-ci.yml`.
- **Regenerate**: `python -I docs/lab/eng-support/tools/rp166_gate_profile.py` (see
  specs/rp-166-gate-time-profile/quickstart.md). A second run on the same inputs gave identical tables.
- **Input cut-off (FR-013)**: 62 manifests, the newest being `MG-638/20261204T002805Z`, and CI run 47243380729.
  Appendix A is the full script output and carries a source on every row.

## 2. Gate step wall time

Gate total, Round 4/5 (13 gates with test-release): median **17.2 min**, latest 25.2 min (MG-638/20261204T002805Z),
maximum 37.3 min (MG-595/20261202T152539Z).

| step | R1-2 median s | R3 median s | R4/5 median s | latest s (MG-638 unless noted) | max s (source) |
|---|---|---|---|---|---|
| configure | 2.8 | 21.9 | 63.1 | 96.7 | 194.2 (MG-461/20261201T165902Z) |
| build-debug | 3.8 | 65.0 | 99.9 | 513.7 | 2019.6 (MG-551/20261201T205204Z) |
| build-release | 7.2 | 9.2 | 22.2 | 20.3 | 312.9 (MG-595/20261202T152539Z) |
| test-release | 19.8 | 203.9 | 497.1 | 883.7 | 883.7 (MG-638) |
| core-configure | 0.7 | 2.8 | 9.7 | 10.7 (MG-642) | 23.2 (MG-551) |
| core-build-release | - | - | 23.5 (n=2) | 44.2 (MG-642/20261203T181655Z) | 44.2 |
| core-test-release | - | - | 83.2 (n=2) | 104.9 (MG-642) | 104.9 |

Rounds are bucketed by run id: R1-2 is before 20261130T12Z, R3 is before 20261202Z, R4/5 is after that.

Findings:

- **test-release is the largest step.** It takes 48% of the median R4/5 gate and 58% of the latest one. Its wall time
  grew from 183 s (MG-436, 524 tests) to 884 s (MG-638, 1167 tests).
- **Parallelism fell** from 7-8x (MG-361/MG-541) to 4.2x (MG-638). Parallelism here is the per-test serial sum
  divided by the real time. Appendix A, "Full-suite size and time".
- **configure is now mostly generation.** `MG-638/.../configure.log` shows "Configuring done (7.9s)" and
  "Generating done (88.4s)".
- **build-debug is incremental and bimodal.** It takes about 20 s when no shared header changed, and 514-884 s
  otherwise (MG-638, MG-595).
- **Gate counts**: gates with a test-release step per UTC day were 13 on 12-01, 7 on 12-02 and 5 on 12-03. The
  proposals below assume **7 gates per day**.

## 3. Test time

Latest full Release suite (`MG-638/20261204T002805Z/test-release.log`): 1167 tests. The serial sum is 3682.9 s
(61.4 min), the real time is 883.6 s (14.7 min) and the parallelism is 4.17. Tests by duration: 891 run under 1 s,
226 run 1-10 s, 35 run 10-60 s and 15 run 60 s or longer.

- **Python governance checks dominate.** Summed by name prefix, `governance` takes 1624.7 s, `docs` 651.5 s and
  `policy` 182.2 s. Together that is **2458 s, 67% of the serial sum**. The Qt `test_*` tests take only 735 s.
  **All 15 tests of 60 s or longer are Python governance/docs/policy checks.** Top three: governance.threat_model
  204.1 s, policy.repo_hygiene 181.8 s, governance.architecture 165.0 s. The four `docs.guide_*` checks each take
  about 150 s.
- **These checks got 6-7x slower in under a day.** governance.threat_model took 26.99 s in
  MG-610/20261203T033829Z, 194.82 s in MG-641/20261203T162753Z, 128.49 s in MG-642 and 204.14 s in MG-638.
  docs.guide_ai_composer went 12.75 s, then 133.85, 70.48 and 149.89 s. The swing between MG-641 and MG-642 points
  to machine contention, but even the best case is 3-5x the MG-610 times. The cause has not been measured.
  Candidates from `git log 10d1e791..9aa1ebdb`: the plans move into docs/lab, larger trees to scan, and checkers
  that resolve git revisions.
- **Top 30 tests**: they are 66.8% of the serial sum in Release and 76.3% in core. In core, policy.repo_hygiene
  alone takes 83.5 s, 19.3% of `MG-642/.../core-test-release.log`, which has 536 tests, 433.9 s serial and
  104.8 s real.
- **Negative checker self-tests**: 12 tests cost 964 s serial, 26% of the suite. The list is docs.guide_facts_negative,
  governance.baseline_negative, governance.ledger_extend*_negative, governance.quality_gate_negative,
  governance.final_reconcile*_negative, governance.round4/5_migration_negative and ux.capability_map_negative
  (MG-638 log). They only exercise checker scripts.
- **No library_v3 or golden test appears** among the slow tests in the MG-638 log.

## 4. RUN_SERIAL tests and cost

The test CMake files declare 129 RUN_SERIAL tests, and 127 of them are in the MG-638 log. Together they take
**540.0 s (9.0 min)**. Each one runs alone, so the best possible wall time is 540 + (3683 - 540)/16 = **736 s**.
The measured wall time was 884 s. **RUN_SERIAL sets 61% of the test-release wall time.** The costliest are
test_fault_corruption (52.7 s), test_crash_during_approval (41.2 s), usability.task_success_smoke (32.0 s),
ux.usability_baseline (26.9 s) and test_professional_mode (18.1 s). The full list is in Appendix A.

Most RUN_SERIAL comments name one shared resource: the studio window or transport (`tests/shell.cmake:125`,
`tests/CMakeLists.txt:1002`), process-wide transport counters (`tests/composer.cmake:45`), or workspace disk faults.
None of these needs exclusive use of the whole machine.

## 5. Flaky candidates

None of these is confirmed as flaky (definitions in spec FR-006). Appendix A has 14 rows covering 8 tests.

| test | evidence | note |
|---|---|---|
| test_keyboard_action_map | Tier A in `MG-336/ctest-release-full.log`, then `MG-336/post-merge-ctest-targeted.log`. Failed in CI 47209348567 and 47223470819. Passed locally in MG-610, MG-642 and MG-638. | RUN_SERIAL, focus-dependent |
| ux.inventory_drift | Tier A twice: `MG-353/ctest-release.log` then `ctest-ux-inventory-rerun.log`, and `MG-511/merge-ctest-release.log` then `merge-ux-drift.log` | RUN_SERIAL |
| test_studio | Tier A: `MG-379/ctest-release-full.log`, then `ctest-test_studio-rerun.log` | RUN_SERIAL |
| governance.ledger_extend_negative | Tier B: `MG-286/20261202T183520Z` failed, `MG-286/20261202T184915Z` passed | revisions fe57f77c, then c3ea1539 |
| test_fault_corruption | Failed in the latest gate MG-638 (52.7 s) after passing in MG-610 (32.1 s) and MG-642 (60.2 s) | no later gate yet: watch |
| policy.repo_hygiene | Tier A in MG-126/20261130T044808Z: failed in core-test, passed in test-release on the same revision | probably depends on the build tree, not timing |

## 6. CI (windows-ci)

- **Cancelled runs**: 92 of the last 100 runs were cancelled (247 of 396 overall). In 246 of the 247 cancels, a
  newer run on the same branch had already been created. The workflow uses `concurrency` with
  `cancel-in-progress: false`, so only queued runs are replaced. A sample of 8 cancelled runs had **0 jobs**, so
  the cancels cost no runner minutes. The cost is coverage instead: on 2026-12-03, only 13 of 192 pushes got a
  CI verdict.
- **Run durations** (job JSON from 55 runs): build-test median 66.8 min, max 117.2 min (47035359344). build-debug
  median 47.6 min. build-core-debug median 21.6 min. Within build-test, "Build Release" takes a median 54.4 min at
  `-j 4`. "Test Release" grew from 4.7-6.8 min (runs 46565390048..46603748937, 2026-12-01) to 31-33 min (47150344265,
  47177477232, 47181494395). Run 47181494395 took 191.7 min from creation to finish, including queue time.
- **Red streak**: CI was red for 43 consecutive completed runs, from 46663583110 (2026-12-01T14:06Z) to
  47141587990. The next success was 47150344265, **50.3 h later**.
- **Failure causes** (23 failed runs from 2026-12-01 on; table in Appendix A):
  - Test failures: 14 runs. The repeat offenders were governance.owner_scripts in 11 runs (Windows PowerShell
    environment on the runner; fix commit 483cd629 targets it), test_accessibility_review, test_accessible_alerts and
    test_layered_roll_accessibility (SEGFAULT, headless), and test_local_detect, test_real_validation_connect and
    test_ai_connection_e2e.
  - Compile error compare_dock.cpp C2027: 4 runs.
  - Runner disk or PDB limits in the Debug build: 4 runs (46750715865, 46762988103, 46988230450, 47003566453). The
    errors were LNK1116 "cannot grow ilk file", LNK1201, LNK1140 and C2471.
  - Qt 6.11 install action failure: 1 sampled run. 13 runs of about 1 min each (46713417639..46741972350) share
    that cause.
  - Most of these failures passed in the local gate. CI catches a different class of problems: the headless or
    hosted environment, disk limits and Windows PowerShell 5.1.

## 7. Ranked proposals

Ranking is by expected saving divided by risk. Savings are per lead gate, with per day computed at 7 gates/day
(section 2). Each proposal is backlog for engineering.

### P1. Make the Python governance/docs/policy checks fast again (saves 2-3 min/gate, 15-20 min/day; 15-25 min/CI run)

- **Evidence**: 2458 s, 67% of the serial sum. All 15 tests of 60 s or longer are in this group. They became 3-7x
  slower between MG-610 and MG-641 (section 3). In CI, Test Release grew from about 6 to about 31 min at -j 4.
- **Change**: profile the four slowest checks (`python -X importtime` and cProfile on threat_check.py,
  repo_hygiene_test.cmake, arch_check.py and guide_facts_check.py). Cache the shared work, such as a repo file
  index or a parsed ledger, in the build tree keyed by HEAD. Exclude docs/lab and out/ from scans that do not
  need them.
- **Risk**: low. The checks keep their verdicts, and a stale cache is guarded by the HEAD key.
- **Acceptance**:
  1. Each of governance.threat_model, governance.architecture, policy.repo_hygiene and docs.guide_* takes 40 s
     or less in a lead gate.
  2. The governance+docs+policy serial sum is 900 s or less on a test-release log.
  3. The negative tests still fail on their seeded defects.

### P2. Replace blanket RUN_SERIAL with RESOURCE_LOCK groups (saves 4-6 min/gate, 30-40 min/day)

- **Evidence**: 129 serial tests, 540 s. The lower bound of 736 s against the 884 s measured comes from RUN_SERIAL
  (section 4).
- **Change**: give the tests named resource locks, such as `studio_transport`, `workspace_disk`, `fault_injection`
  and `perf_timing`. Keep RUN_SERIAL only for focus- or timing-sensitive tests (keyboard, accessibility, perf, DPI).
  Locked tests then overlap with the other ~1040 tests.
- **Risk**: medium. Shared state the comments do not mention could surface as new flakes.
- **Acceptance**:
  1. No more than 30 RUN_SERIAL tests remain.
  2. test-release real time is 600 s or less on 3 consecutive lead gates.
  3. `ctest -L <lock groups> --repeat until-fail:5` passes before the merge.
  4. No new tier A flaky candidate appears in the next 10 gates.

### P3. Run the negative checker self-tests only when checker files change (saves 1-2 min/gate, about 10 min/day; about 4 min/CI run)

- **Evidence**: 12 `*_negative` self-tests cost 964 s serial, 26% of the suite (section 3).
- **Change**: give them a `checker-selftest` label. The gate runs that label when `scripts/` or `tests/scripts/`
  changed since the last passed gate, and CI or a nightly run always runs it.
- **Risk**: low-medium. A checker regression would surface one CI run later.
- **Acceptance**:
  1. The gate manifest records whether the label ran and why.
  2. CI runs the label on every main push.
  3. A deliberately broken checker is caught by CI.

### P4. Make the CI Debug job disk-safe and cache the Release compile (saves 20-40 min/CI run; removes 4 of 23 failure causes)

- **Evidence**: 4 runs failed on LNK1116, LNK1201, LNK1140 and C2471 (section 6). "Build Release" takes a median
  54.4 min at -j 4.
- **Change**: build CI Debug with `/Z7` and `/INCREMENTAL:NO` and clean the obj directories after each target, or
  use one runner disk with more space. Cache the Release object files or a compiler cache keyed by the toolchain
  and the CMake hash, together with the MG-639 /MP work.
- **Risk**: low for the Debug flags (compile check only). Medium for the cache (the 10 GB cache limit, and stale
  objects if the key is wrong).
- **Acceptance**:
  1. 0 LNK11xx or C2471 failures in 20 consecutive CI runs.
  2. The median build-test job is 45 min or less over 10 runs.
  3. A cache-key change forces a clean build.

### P5. Skip configure when no CMake input changed (saves 1-1.5 min/gate, 7-10 min/day)

- **Evidence**: configure takes a median 63.1 s in R4/5 and 96.7 s latest, of which 88.4 s is generation
  (MG-638 configure.log).
- **Change**: run-gates.ps1 hashes `CMakeLists.txt`, `*.cmake` and `CMakePresets.json` and skips `cmake --preset`
  when the hash equals the one from the last successful configure. CI always configures.
- **Risk**: low, because a stale build tree shows up as a build failure.
- **Acceptance**:
  1. The manifest step records "skipped: cmake inputs unchanged <hash>".
  2. A one-line CMake edit forces a configure.
  3. The gate's outcome is unchanged on 3 gates.

### P6. Record rerun-once results and quarantine known candidates (saves about 17 min, one re-gate, per flaky event)

- **Evidence**: section 5. test_fault_corruption failed the latest gate. test_keyboard_action_map failed 2 CI runs
  while passing locally.
- **Change**: after a failing test-release, rerun only the failed tests once (`ctest --rerun-failed`). Record each
  test as `flaky-pass` or `fail` in the manifest, never silently. Keep a quarantine list with an owner and an
  expiry date.
- **Risk**: medium, because it could mask real failures.
- **Acceptance**:
  1. A flaky-pass is counted in the manifest and in feature-evidence.
  2. A test with 2 flaky-passes in 7 days opens a fix task.
  3. A test that fails twice still fails the gate.

### P7. Add a CI-parity smoke to the lead gate for CI-only failure classes (saves red time: 50.3 h streak)

- **Evidence**: most CI failures passed locally: headless accessibility SEGFAULTs, Windows PowerShell 5.1 owner
  scripts, test_keyboard_action_map (section 6).
- **Change**: a gate step reruns the about 10 tests that failed only in CI with `QT_QPA_PLATFORM=offscreen`, under
  Windows PowerShell 5.1, with a clean environment.
- **Risk**: low, about 1 min per gate.
- **Acceptance**:
  1. No CI failure class seen in the last 50 runs passes the parity step and then fails CI on the same revision.
  2. The longest red streak is under 6 h over the next 3 days.

**Combined estimate**: P1+P2+P3+P5 would take a median R4/5 gate from about 17 to about 9-10 min, saving about 1 h
per day at 7 gates.

## 8. Limits

- The gate machine is shared with up to 8 agent builds, which run at BelowNormal priority with -j 8. Wall times
  include that contention, which explains the ±50% swing between MG-641 and MG-642. Build steps are incremental, so
  their times reflect what changed, not a clean build.
- Manifests exist only for lead gates. The 1150 ad-hoc ctest logs were used for flaky pairs only. Ad-hoc logs are
  ordered by file time, and some evidence folders were copied in bulk, so their order is approximate.
- RUN_SERIAL names were resolved from `foreach(... IN ITEMS ...)` loops and `${}` patterns. perf.budget_tight and
  real_projectm.render are declared but were not in the log (they are conditional or labelled).
- The CI failure cause is the first matching error pattern in `--log-failed`. 23 of the 103 failed runs were read.
- All savings are estimates from these tables. None has been measured after a change.

## Appendix A: regenerated tables

Generated by `docs/lab/eng-support/tools/rp166_gate_profile.py`. Paths are relative to C:\GIT\MidiGenesis.

Input cut-off: 62 manifests, newest run id 20261204T002805Z (MG-638).

#### Gate step wall time (all manifests)

| step | runs | median s | median min | latest s | max s | latest source | max source |
|---|---|---|---|---|---|---|---|
| configure | 61 | 20.1 | 0.3 | 96.7 | 194.2 | .autonomy/evidence/MG-638/20261204T002805Z/manifest.json | .autonomy/evidence/MG-461/20261201T165902Z/manifest.json |
| build-debug | 61 | 28.6 | 0.5 | 513.7 | 2019.6 | .autonomy/evidence/MG-638/20261204T002805Z/manifest.json | .autonomy/evidence/MG-551/20261201T205204Z/manifest.json |
| build-release | 61 | 14.6 | 0.2 | 20.3 | 312.9 | .autonomy/evidence/MG-638/20261204T002805Z/manifest.json | .autonomy/evidence/MG-595/20261202T152539Z/manifest.json |
| test-release | 61 | 182.5 | 3.0 | 883.7 | 883.7 | .autonomy/evidence/MG-638/20261204T002805Z/manifest.json | .autonomy/evidence/MG-638/20261204T002805Z/manifest.json |
| core-configure | 52 | 2.8 | 0.0 | 10.7 | 23.2 | .autonomy/evidence/MG-642/20261203T181655Z/manifest.json | .autonomy/evidence/MG-551/20261201T205204Z/manifest.json |
| core-build-release | 2 | 23.5 | 0.4 | 44.2 | 44.2 | .autonomy/evidence/MG-642/20261203T181655Z/manifest.json | .autonomy/evidence/MG-642/20261203T181655Z/manifest.json |
| core-test-release | 2 | 83.2 | 1.4 | 104.9 | 104.9 | .autonomy/evidence/MG-642/20261203T181655Z/manifest.json | .autonomy/evidence/MG-642/20261203T181655Z/manifest.json |
| core-build | 55 | 23.2 | 0.4 | 33.8 | 661.2 | .autonomy/evidence/MG-610/20261203T033829Z/manifest.json | .autonomy/evidence/MG-551/20261201T205204Z/manifest.json |
| core-test | 55 | 200.3 | 3.3 | 217.9 | 432.2 | .autonomy/evidence/MG-610/20261203T033829Z/manifest.json | .autonomy/evidence/MG-546/20261201T130438Z/manifest.json |
| cpack | 2 | 3.6 | 0.1 | 3.1 | 4.1 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-123/20261130T043122Z/manifest.json |
| evidence-map | 1 | 0.2 | 0.0 | 0.2 | 0.2 | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json |
| fail-probe | 1 | 0.0 | 0.0 | 0.0 | 0.0 | .autonomy/evidence/MG-007/20261130T022742Z/manifest.json | .autonomy/evidence/MG-007/20261130T022742Z/manifest.json |
| install | 2 | 2.5 | 0.0 | 2.5 | 2.5 | .autonomy/evidence/MG-002/20261130T022535Z/manifest.json | .autonomy/evidence/MG-002/20261130T022535Z/manifest.json |
| ledger | 3 | 0.1 | 0.0 | 3.7 | 3.7 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json |
| offline-smoke | 1 | 3.6 | 0.1 | 3.6 | 3.6 | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json |
| package | 1 | 3.7 | 0.1 | 3.7 | 3.7 | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json |
| package-check | 6 | 0.9 | 0.0 | 1.5 | 1.5 | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json | .autonomy/evidence/MG-297/20261130T204444Z/manifest.json |
| preflight | 4 | 0.9 | 0.0 | 0.5 | 2.5 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-134/20261130T050236Z/manifest.json |
| repro | 2 | 104.3 | 1.7 | 171.6 | 171.6 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json |
| stage | 5 | 1.0 | 0.0 | 1.0 | 1.1 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-126/20261130T045032Z/manifest.json |
| test-debug | 18 | 36.8 | 0.6 | 73.9 | 73.9 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json |
| zip-check | 2 | 1.4 | 0.0 | 1.3 | 1.4 | .autonomy/evidence/MG-134/20261130T050905Z/manifest.json | .autonomy/evidence/MG-123/20261130T043122Z/manifest.json |

#### Trend: median seconds per round (n in brackets)

| step | R1-2 | R3 | R4/5 |
|---|---|---|---|
| configure | 2.8 [18] | 21.9 [30] | 63.1 [13] |
| build-debug | 3.8 [18] | 65.0 [30] | 99.9 [13] |
| build-release | 7.2 [18] | 9.2 [30] | 22.2 [13] |
| test-release | 19.8 [18] | 203.9 [30] | 497.1 [13] |
| core-configure | 0.7 [11] | 2.8 [30] | 9.7 [11] |
| core-build-release | - | - | 23.5 [2] |
| core-test-release | - | - | 83.2 [2] |

#### Gate runs with the current seven-step gate or a test-release step, R4/5 (time order)

| manifest | rev | configure | build-debug | build-release | test-release | core-configure | core-build-release | core-test-release | total min | failed steps |
|---|---|---|---|---|---|---|---|---|---|---|
| .autonomy/evidence/MG-581/20261202T003016Z/manifest.json | b699fa7e | 120.0 | 227.2 | 32.0 | 571.2 | 9.7 | - | - | 20.4 | - |
| .autonomy/evidence/MG-595/20261202T152539Z/manifest.json | 48a5ccd8 | 102.3 | 883.8 | 312.9 | 455.9 | 6.3 | - | - | 37.3 | - |
| .autonomy/evidence/MG-596/20261202T181037Z/manifest.json | 0b7081f3 | 39.5 | 314.8 | 16.4 | 442.2 | 5.8 | - | - | 17.4 | - |
| .autonomy/evidence/MG-286/20261202T183520Z/manifest.json | fe57f77c | 50.5 | 52.1 | 89.9 | 443.9 | - | - | - | 10.6 | test-release |
| .autonomy/evidence/MG-286/20261202T184915Z/manifest.json | c3ea1539 | 75.6 | 19.4 | 43.7 | 497.8 | 13.2 | - | - | 15.0 | - |
| .autonomy/evidence/MG-611/20261202T200348Z/manifest.json | 53931ba9 | 54.7 | 16.7 | 16.1 | 454.2 | 10.7 | - | - | 15.1 | - |
| .autonomy/evidence/MG-606/20261202T205948Z/manifest.json | b804a949 | 63.1 | 22.3 | 14.6 | 426.2 | 10.3 | - | - | 12.8 | - |
| .autonomy/evidence/MG-609/20261203T012401Z/manifest.json | 1da9e80b | 60.4 | 22.7 | 16.0 | 542.9 | 10.1 | - | - | 14.9 | - |
| .autonomy/evidence/MG-607/20261203T014611Z/manifest.json | 5aa2eb46 | 55.9 | 110.8 | 31.2 | 497.1 | 6.5 | - | - | 15.5 | - |
| .autonomy/evidence/MG-610/20261203T033829Z/manifest.json | 10d1e791 | 61.2 | 268.0 | 15.6 | 481.1 | 5.6 | - | - | 18.1 | - |
| .autonomy/evidence/MG-641/20261203T162753Z/manifest.json | 9aa1ebdb | 83.8 | 99.9 | 22.4 | 762.1 | 8.2 | 2.9 | 61.5 | 17.3 | - |
| .autonomy/evidence/MG-642/20261203T181655Z/manifest.json | ce8d55a2 | 69.6 | 24.2 | 22.2 | 756.5 | 10.7 | 44.2 | 104.9 | 17.2 | - |
| .autonomy/evidence/MG-638/20261204T002805Z/manifest.json | d6ed945d | 96.7 | 513.7 | 20.3 | 883.7 | - | - | - | 25.2 | test-release |

Gate manifests with a test-release step per UTC day: 20261201: 13, 20261202: 7, 20261203: 5, 20261204: 1

Ctest logs parsed: 1286 (136 gate, 1150 ad-hoc).

#### Full-suite size and time over gates (test-release, >= 500 tests)

| log | tests | failed | serial sum s | real s | parallelism |
|---|---|---|---|---|---|
| .autonomy/evidence/MG-436/20261201T012226Z/test-release.log | 524 | 0 | 1354.9 | 183.3 | 7.39 |
| .autonomy/evidence/MG-441/20261201T034416Z/test-release.log | 575 | 0 | 1213.6 | 226.3 | 5.36 |
| .autonomy/evidence/MG-361/20261201T045439Z/test-release.log | 602 | 0 | 1961.3 | 241.3 | 8.13 |
| .autonomy/evidence/MG-525/20261201T060732Z/test-release.log | 644 | 0 | 2075.1 | 272.8 | 7.61 |
| .autonomy/evidence/MG-396/20261201T073709Z/test-release.log | 684 | 0 | 2313.6 | 383.5 | 6.03 |
| .autonomy/evidence/MG-534/20261201T081727Z/test-release.log | 711 | 0 | 1667.9 | 245.0 | 6.81 |
| .autonomy/evidence/MG-386/20261201T094218Z/test-release.log | 754 | 0 | 3049.7 | 478.3 | 6.38 |
| .autonomy/evidence/MG-546/20261201T130438Z/test-release.log | 769 | 0 | 2371.9 | 329.5 | 7.20 |
| .autonomy/evidence/MG-541/20261201T150724Z/test-release.log | 789 | 0 | 2149.8 | 264.4 | 8.13 |
| .autonomy/evidence/MG-461/20261201T165902Z/test-release.log | 837 | 0 | 2273.3 | 357.5 | 6.36 |
| .autonomy/evidence/MG-551/20261201T205204Z/test-release.log | 923 | 0 | 4319.6 | 759.3 | 5.69 |
| .autonomy/evidence/MG-577/20261201T235620Z/test-release.log | 970 | 0 | 1827.9 | 368.5 | 4.96 |
| .autonomy/evidence/MG-581/20261202T003016Z/test-release.log | 986 | 0 | 3312.8 | 571.0 | 5.80 |
| .autonomy/evidence/MG-595/20261202T152539Z/test-release.log | 1024 | 0 | 2483.2 | 455.8 | 5.45 |
| .autonomy/evidence/MG-596/20261202T181037Z/test-release.log | 1041 | 0 | 2320.5 | 442.1 | 5.25 |
| .autonomy/evidence/MG-286/20261202T183520Z/test-release.log | 1040 | 1 | 2289.7 | 443.7 | 5.16 |
| .autonomy/evidence/MG-286/20261202T184915Z/test-release.log | 1042 | 0 | 2201.3 | 497.7 | 4.42 |
| .autonomy/evidence/MG-611/20261202T200348Z/test-release.log | 1045 | 0 | 2086.0 | 454.2 | 4.59 |
| .autonomy/evidence/MG-606/20261202T205948Z/test-release.log | 1051 | 0 | 1923.1 | 426.2 | 4.51 |
| .autonomy/evidence/MG-609/20261203T012401Z/test-release.log | 1059 | 0 | 3054.0 | 542.9 | 5.63 |
| .autonomy/evidence/MG-607/20261203T014611Z/test-release.log | 1059 | 0 | 1770.6 | 497.1 | 3.56 |
| .autonomy/evidence/MG-610/20261203T033829Z/test-release.log | 1059 | 0 | 1594.1 | 481.1 | 3.31 |
| .autonomy/evidence/MG-641/20261203T162753Z/test-release.log | 1148 | 0 | 3512.7 | 762.1 | 4.61 |
| .autonomy/evidence/MG-642/20261203T181655Z/test-release.log | 1152 | 0 | 3193.1 | 756.4 | 4.22 |
| .autonomy/evidence/MG-638/20261204T002805Z/test-release.log | 1167 | 1 | 3682.9 | 883.6 | 4.17 |

#### Top 30 slowest tests, Release (test-release): .autonomy/evidence/MG-638/20261204T002805Z/test-release.log

Tests 1167; serial sum 3682.9 s (61.4 min); real 883.6 s (14.7 min); parallelism 4.17.

| rank | test | status | s | share of serial sum |
|---|---|---|---|---|
| 1 | governance.threat_model | Passed | 204.1 | 5.5% |
| 2 | policy.repo_hygiene | Passed | 181.8 | 4.9% |
| 3 | governance.architecture | Passed | 165.0 | 4.5% |
| 4 | docs.guide_facts_negative | Passed | 150.9 | 4.1% |
| 5 | docs.guide_developer_architecture | Passed | 150.2 | 4.1% |
| 6 | docs.guide_privacy_security | Passed | 149.9 | 4.1% |
| 7 | docs.guide_ai_composer | Passed | 149.9 | 4.1% |
| 8 | governance.baseline_negative | Passed | 139.9 | 3.8% |
| 9 | governance.quality_gate | Passed | 119.8 | 3.3% |
| 10 | governance.ledger_extend_round5_negative | Passed | 110.8 | 3.0% |
| 11 | governance.ledger_extend_negative | Passed | 104.1 | 2.8% |
| 12 | governance.quality_gate_negative | Passed | 88.5 | 2.4% |
| 13 | governance.final_reconcile_round3_negative | Passed | 76.3 | 2.1% |
| 14 | governance.round4_migration_negative | Passed | 69.4 | 1.9% |
| 15 | governance.round2_audit | Passed | 69.2 | 1.9% |
| 16 | test_fault_corruption | Failed | 52.7 | 1.4% |
| 17 | governance.final_reconcile_round5_negative | Passed | 52.7 | 1.4% |
| 18 | governance.final_reconcile_round4_negative | Passed | 46.2 | 1.3% |
| 19 | governance.final_reconcile_negative | Passed | 45.1 | 1.2% |
| 20 | governance.round5_migration_negative | Passed | 41.9 | 1.1% |
| 21 | test_crash_during_approval | Passed | 41.2 | 1.1% |
| 22 | ux.capability_map_negative | Passed | 38.4 | 1.0% |
| 23 | usability.task_success_smoke | Passed | 32.0 | 0.9% |
| 24 | oracle.metric_families | Passed | 31.9 | 0.9% |
| 25 | governance.sbom | Passed | 30.4 | 0.8% |
| 26 | governance.round4_migration | Passed | 27.2 | 0.7% |
| 27 | ux.usability_baseline | Passed | 26.9 | 0.7% |
| 28 | governance.distribution | Passed | 22.5 | 0.6% |
| 29 | core.candidate_browser | Passed | 20.8 | 0.6% |
| 30 | test_orch_iteration | Passed | 19.2 | 0.5% |

Top 30 sum 2459.0 s = 66.8% of the serial sum.

Duration buckets: <1 s: 891, 1-10 s: 226, 10-60 s: 35, >=60 s: 15

Serial seconds by name prefix: governance 1624.7, test_* (Qt) 735.0, docs 651.5, policy 182.2, core 152.5, ux 109.9, perf 46.3, oracle 41.5, usability 34.1, cli 23.5


#### Top 30 slowest tests, core (core-test*): .autonomy/evidence/MG-642/20261203T181655Z/core-test-release.log

Tests 536; serial sum 433.9 s (7.2 min); real 104.8 s (1.7 min); parallelism 4.14.

| rank | test | status | s | share of serial sum |
|---|---|---|---|---|
| 1 | policy.repo_hygiene | Passed | 83.5 | 19.3% |
| 2 | ux.capability_map_negative | Passed | 37.7 | 8.7% |
| 3 | oracle.metric_families | Passed | 32.2 | 7.4% |
| 4 | core.candidate_browser | Passed | 21.8 | 5.0% |
| 5 | core.pianoroll_stress | Passed | 13.3 | 3.1% |
| 6 | core.full_song_standalone | Passed | 11.4 | 2.6% |
| 7 | core.arrangement_integration | Passed | 11.1 | 2.5% |
| 8 | core.project_large_import | Passed | 9.9 | 2.3% |
| 9 | research.round3_negative | Passed | 8.9 | 2.1% |
| 10 | core.workspace_history_integration_standalone | Passed | 8.8 | 2.0% |
| 11 | perf.ceiling | Passed | 7.6 | 1.7% |
| 12 | ux.glossary_negative | Passed | 7.3 | 1.7% |
| 13 | catalog.semantic_diversity | Passed | 7.1 | 1.6% |
| 14 | catalog.cli_reachability | Passed | 7.0 | 1.6% |
| 15 | ux.wireframes_negative | Passed | 6.0 | 1.4% |
| 16 | benchmark.comparative_report | Passed | 5.6 | 1.3% |
| 17 | core.specialist_roles | Passed | 5.1 | 1.2% |
| 18 | cli.render | Passed | 4.4 | 1.0% |
| 19 | core.durable_critique_standalone | Passed | 4.4 | 1.0% |
| 20 | core.mcp_usability_standalone | Passed | 4.4 | 1.0% |
| 21 | core.melody_guards | Passed | 4.3 | 1.0% |
| 22 | core.workspace_history_search_standalone | Passed | 3.8 | 0.9% |
| 23 | oracle.study_statistics | Passed | 3.4 | 0.8% |
| 24 | export.musicxml_xsd | Passed | 3.4 | 0.8% |
| 25 | cli.export | Passed | 3.2 | 0.7% |
| 26 | ux.trust_language_negative | Passed | 3.2 | 0.7% |
| 27 | metrics.validity_report | Passed | 3.2 | 0.7% |
| 28 | design.tokens_negative | Passed | 3.1 | 0.7% |
| 29 | oracle.validity_statistics | Passed | 3.1 | 0.7% |
| 30 | core.mcp_standalone | Passed | 3.1 | 0.7% |

Top 30 sum 331.2 s = 76.3% of the serial sum.

#### RUN_SERIAL tests (129 names declared; 127 in the latest full log 20261204T002805Z)

Summed serial time 540.0 s (9.0 min) of real 883.6 s. RUN_SERIAL tests run alone, so this sum is a lower bound on the wall time they add to the parallel suite.

| test | s | declared in |
|---|---|---|
| test_fault_corruption | 52.7 | tests/fault_storage.cmake |
| test_crash_during_approval | 41.2 | tests/fault_injection.cmake |
| usability.task_success_smoke | 32.0 | tests/usability.cmake |
| ux.usability_baseline | 26.9 | tests/CMakeLists.txt |
| test_professional_mode | 18.1 | tests/shell.cmake |
| ux.screenshot_inventory_plan | 17.6 | tests/CMakeLists.txt |
| test_studio_pages | 16.1 | tests/round4_workspace.cmake |
| test_crash_during_manual_edit | 15.8 | tests/fault_injection.cmake |
| test_fault_disk_access | 14.1 | tests/fault_storage.cmake |
| test_studio_disk_fault | 11.6 | tests/workspace_saving.cmake |
| core.project_large_import | 11.2 | tests/performance.cmake |
| perf.ceiling | 11.1 | tests/CMakeLists.txt |
| test_start_screen | 10.2 | tests/round4_online.cmake |
| test_fault_edit_race | 8.7 | tests/fault_storage.cmake |
| test_review_hub | 8.3 | tests/round4_workspace.cmake |
| test_guided_tour | 7.8 | tests/round4_docs.cmake |
| test_responsive_layout_200 | 7.5 | tests/shell.cmake |
| test_workspace_powerloss | 7.4 | tests/workspace_saving.cmake |
| perf.startup_resume_smoke | 7.3 | tests/performance.cmake |
| test_responsive_layout_150 | 7.3 | tests/shell.cmake |
| test_studio | 7.3 | tests/CMakeLists.txt |
| test_responsive_layout | 7.0 | tests/shell.cmake |
| test_session_view_restore | 6.8 | tests/shell.cmake |
| test_keyboard_journey | 6.3 | tests/CMakeLists.txt |
| perf.memory_budget_smoke | 6.0 | tests/performance.cmake |
| test_composer_journey | 5.8 | tests/composer_controls.cmake |
| test_theme_tokens_200 | 5.7 | tests/shell.cmake |
| perf.interaction_latency_smoke | 5.1 | tests/performance.cmake |
| test_theme_tokens | 5.1 | tests/shell.cmake |
| perf.workspace_scale_smoke | 5.0 | tests/performance.cmake |
| ux.inventory_drift | 4.8 | tests/CMakeLists.txt |
| perf.studio_baseline_smoke | 4.7 | tests/performance.cmake |
| test_shell_parity | 4.4 | tests/shell.cmake |
| test_audio_integration | 4.2 | tests/CMakeLists.txt |
| test_ai_connection_e2e | 3.9 | tests/round4_online.cmake |
| test_crash_after_candidate | 3.9 | tests/fault_injection.cmake |
| test_workspace_persistence_e2e | 3.7 | tests/workspace_saving.cmake |
| test_project_header | 3.0 | tests/shell.cmake |
| test_panels_tab | 3.0 | tests/round4_workspace.cmake |
| test_global_transport | 2.8 | tests/shell.cmake |

Declared but not in that log (2): perf.budget_tight, real_projectm.render

#### Flaky candidates

Tier A: failed then passed on the same source revision. Tier B: failed in a gate and passed in the next gate of the same step, revisions differ, and no changed path contains the test's base name. Candidates only, not confirmed flaky.

| tier | test | failing log | passing log | rev fail | rev pass | status when failing |
|---|---|---|---|---|---|---|
| A | policy.repo_hygiene | .autonomy/evidence/MG-126/20261130T044808Z/core-test.log | .autonomy/evidence/MG-126/20261130T044808Z/test-debug.log | d9ce8b0a | d9ce8b0a | Failed |
| A | policy.repo_hygiene | .autonomy/evidence/MG-126/20261130T044808Z/core-test.log | .autonomy/evidence/MG-126/20261130T044808Z/test-release.log | d9ce8b0a | d9ce8b0a | Failed |
| A | test_keyboard_action_map | .autonomy/evidence/MG-336/ctest-keyboard-rerun.log | .autonomy/evidence/MG-336/post-merge-ctest-targeted.log | base | base | Failed |
| A | test_keyboard_action_map | .autonomy/evidence/MG-336/ctest-release-full.log | .autonomy/evidence/MG-336/post-merge-ctest-targeted.log | base | base | Failed |
| A | test_studio | .autonomy/evidence/MG-379/ctest-release-full.log | .autonomy/evidence/MG-379/ctest-test_studio-rerun.log | 3e544010 | 3e544010 | Failed |
| A | test_retry_policy_sqlite | .autonomy/evidence/MG-372/red-phase.log | .autonomy/evidence/MG-372/release-ctest-session.log | b0e6e1a4 | b0e6e1a4 | Failed |
| A | test_retry_policy_sqlite | .autonomy/evidence/MG-372/red-phase.log | .autonomy/evidence/MG-372/release-ctest.log | b0e6e1a4 | b0e6e1a4 | Failed |
| A | test_retry_policy_sqlite | .autonomy/evidence/MG-372/red-phase.log | .autonomy/evidence/MG-372/fix-provider-policy-green.log | b0e6e1a4 | b0e6e1a4 | Failed |
| A | test_session_gate_sqlite | .autonomy/evidence/MG-376/red-phase.log | .autonomy/evidence/MG-376/release-ctest.log | 14a8e035 | 14a8e035 | Failed |
| A | ux.inventory_drift | .autonomy/evidence/MG-353/ctest-release.log | .autonomy/evidence/MG-353/ctest-targeted.log | e9e4e95c | e9e4e95c | Failed |
| A | ux.inventory_drift | .autonomy/evidence/MG-353/ctest-release.log | .autonomy/evidence/MG-353/ctest-ux-inventory-rerun.log | e9e4e95c | e9e4e95c | Failed |
| A | test_comparison_journey_sqlite | .autonomy/evidence/MG-511/ctest-journey.log | .autonomy/evidence/MG-511/ctest-release.log | ec4988b2 | ec4988b2 | Failed |
| A | ux.inventory_drift | .autonomy/evidence/MG-511/merge-ctest-release.log | .autonomy/evidence/MG-511/merge-ux-drift.log | ec4988b2 | ec4988b2 | Failed |
| B | governance.ledger_extend_negative | .autonomy/evidence/MG-286/20261202T183520Z/test-release.log | .autonomy/evidence/MG-286/20261202T184915Z/test-release.log | fe57f77c | c3ea1539 | Failed |

Distinct candidate tests: 8; rows: 14.

Tests failing in the most gate logs: policy.repo_hygiene (1), governance.ledger_extend_negative (1), test_fault_corruption (1)

#### CI windows-ci: 396 runs, 2026-11-30T03:30:11Z .. 2026-12-04T01:25:39Z (ids 46347464602 .. 47243380729)

- Conclusions, last 100: cancelled 92, failure 3, in_progress 1, pending 1, success 3
- Conclusions, all fetched: cancelled 247, failure 103, in_progress 1, pending 1, success 44
- Cancelled 247, of which superseded by a newer run on the same branch created before the cancel: 246. Summed created-to-cancel queue span of cancelled runs: 3257 min. This is queue time, not runner time: with cancel-in-progress false only queued runs are replaced (a sample of 8 cancelled runs had 0 jobs).

| UTC day | runs | success | failure | cancelled |
|---|---|---|---|---|
| 2026-11-30 | 81 | 34 | 47 | 0 |
| 2026-12-01 | 79 | 7 | 30 | 42 |
| 2026-12-02 | 38 | 0 | 16 | 22 |
| 2026-12-03 | 192 | 3 | 10 | 179 |
| 2026-12-04 | 6 | 0 | 0 | 4 |

Longest red streak: 43 consecutive completed failures, run 46663583110 (2026-12-01T14:06:18Z) to 47141587990; next success 47150344265 after 50.3 h.

| job (runs > 5 min, fetched job JSON) | n | median min | max min (run) | latest min (run) |
|---|---|---|---|---|
| build-core-debug | 5 | 21.6 | 24.5 (47177477232) | 14.2 (47223470819) |
| build-debug | 35 | 47.6 | 64.1 (47024623669) | 47.6 (47223470819) |
| build-test | 42 | 66.8 | 117.2 (47035359344) | 85.2 (47223470819) |

| job / step (successful step instances) | n | median min | max min (run) |
|---|---|---|---|
| build-test / Build Release | 28 | 54.4 | 84.0 (46988230450) |
| build-debug / Build Debug (compile check; Debug tests are not run) | 17 | 46.7 | 62.3 (47024623669) |
| build-core-debug / Build Debug core (compile check; core tests run on the Release core in local gates) | 5 | 20.6 | 23.9 (47177477232) |
| build-test / Build Debug (compile check; Debug tests are not run) | 7 | 20.3 | 22.2 (46598211107) |
| build-test / Test Release (headless) | 10 | 6.3 | 32.6 (47177477232) |
| build-test / Install Qt 6.8 (MSVC x64, cached) | 42 | 1.0 | 2.0 (47181494395) |
| build-debug / Install Qt 6.8 (MSVC x64, cached) | 35 | 1.0 | 1.8 (46966478526) |
| build-debug / Configure | 35 | 0.6 | 1.2 (47120137735) |
| build-test / Configure | 42 | 0.5 | 1.4 (47181494395) |

| failed run | cause category | evidence (failed tests or first error) |
|---|---|---|
| 46663583110 | test failure | test_accessible_alerts(SEGFAULT), test_layered_roll_accessibility(SEGFAULT) |
| 46668247170 | test failure | test_accessibility_review(Failed), test_accessible_alerts(SEGFAULT), test_layered_roll_accessibility(SEGFAULT) |
| 46688115497 | test failure | test_accessibility_review(Failed), test_accessible_alerts(SEGFAULT), test_layered_roll_accessibility(SEGFAULT) |
| 46697726807 | test failure | test_accessibility_review(Failed), test_accessible_alerts(SEGFAULT), test_layered_roll_accessibility(SEGFAULT) |
| 46713417639 | infra: Qt install action failed | install-qt-action python exit 1 |
| 46750715865 | infra: runner disk/PDB limits in Debug build | LNK1116/LNK1201/C2471 (ilk/pdb cannot grow); tests: governance.owner_scripts(Failed), test_accessibility_review(Failed) |
| 46762988103 | infra: runner disk/PDB limits in Debug build | LNK1116/LNK1201/C2471 (ilk/pdb cannot grow); tests: governance.owner_scripts(Failed), test_accessibility_review(Failed), test_ws_cli(Failed) |
| 46778753124 | test failure | governance.owner_scripts(Failed), test_accessibility_review(Failed) |
| 46788774955 | compile error | compare_dock.cpp C2027 |
| 46805673072 | compile error | compare_dock.cpp C2027 |
| 46914287021 | compile error | compare_dock.cpp C2027 |
| 46971951953 | compile error | compare_dock.cpp C2027 |
| 46988230450 | infra: runner disk/PDB limits in Debug build | LNK1116/LNK1201/C2471 (ilk/pdb cannot grow) |
| 47003566453 | infra: runner disk/PDB limits in Debug build | LNK1116/LNK1201/C2471 (ilk/pdb cannot grow); tests: governance.owner_scripts(Failed), test_accessibility_review(Failed), test_ai_connection_e2e(Failed), test_local_detect(Failed), test_real_validation_connect(Failed) |
| 47014296250 | test failure | governance.owner_scripts(Failed), test_accessibility_review(Failed), test_ai_connection_e2e(Failed), test_budget(Failed), test_local_detect(Failed), test_real_validation_connect(Failed) |
| 47024623669 | test failure | governance.owner_scripts(Failed), test_accessibility_review(Failed), test_ai_connection_e2e(Failed), test_budget(Failed), test_local_detect(Failed), test_real_validation_connect(Failed) |
| 47035359344 | test failure | governance.handoff_negative(Failed), governance.owner_scripts(Failed), test_accessibility_review(Failed), test_ai_connection_e2e(Failed), test_local_detect(Failed), test_real_validation_connect(Failed) |
| 47076415497 | test failure | core.workspace_read_model_standalone(Failed), governance.owner_scripts(Failed), test_budget(Failed), ux.capability_map(Failed), ux.capability_map_negative(Failed) |
| 47098064595 | test failure | core.melody_guards(Failed), core.workspace_read_model_standalone(Failed), governance.owner_scripts(Failed) |
| 47120137735 | test failure | core.songwriter_guide(Failed), core.workspace_read_model_standalone(Failed), governance.owner_scripts(Failed), mcp.stdio_legacy(Failed), mcp.stdio_resources(Failed) |
| 47141587990 | test failure | governance.owner_scripts(Failed) |
| 47209348567 | test failure | test_keyboard_action_map(Failed), test_result_ingestion(Failed) |
| 47223470819 | test failure | test_keyboard_action_map(Failed), test_result_ingestion(Failed) |

Cause counts over the sampled failed runs: test failure 14, infra: runner disk/PDB limits in Debug build 4, compile error 4, infra: Qt install action failed 1

