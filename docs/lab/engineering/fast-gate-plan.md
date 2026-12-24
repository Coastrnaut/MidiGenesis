# Fast gate plan (phase 1 of the slim-down)

Owner decision 96, 2026-12-14: "do the slim down now and get me a gate that passes in 30 minutes, im not waiting hours
for the next gate". This page is the plan and the record of phase 1. Branch `feat/fast-gate`. Every registered test
and its scope: [fast-gate-scope.md](fast-gate-scope.md).

## What the gate runs

Default steps: `configure`, `build-release`, `test-governance`, `test-product`.

- `test-governance` (fail fast, 2026-12-20) runs only the product suite's `governance.*` tests first
  (`ctest --preset <family>-product --repeat until-pass:2 -j 24 -R ^governance\.`): the generated-staleness checks and
  the governance checks a merge can trip stop the gate in a few minutes instead of after test-product. Skip it by
  naming the steps (`-DGATE_STEPS=configure,build-release,test-product`).
- `test-product` runs `ctest --preset <family>-product --repeat until-pass:2 -j 24`. The `<family>-product` test
  presets are the Release suite without the labels `history` and `full` (and without `tier_extended`, as before).
- The earlier six steps stay available:
  - workflow: `cmake --workflow --preset gate-full`, or `gate-full-extended` (the same six steps with test-extended,
    the MG-1014 extended tier, right after test-release);
  - script: `-DGATE_STEPS=configure,build-release,test-release,core-configure,core-build-release,core-test-release`.
- Run the gate on the Ninja family: `-DGATE_PRESET_FAMILY=windows-msvc-ninja`. Its build goes through sccache. The
  Visual Studio family has no compiler cache: tonight's VS `build-release` took 948 s after a large change.

## How tests are sorted

`tests/gate_scope.cmake` (function `mg_gate_scope`) gives every test one scope. `tests/tiers.cmake` adds the label in
its existing deferred configure pass.

- Every test outside governance.* and docs.* is in the gate. The exceptions are the full prefixes and single names
  listed in the file (evidence., research., the cli operator and studio-client families, six oracles and seven slow
  single tests). A new product test is therefore a gate test by default.
- governance.* and docs.* tests are on exact-name lists only: gate (`MG_GATE_GOVERNANCE`, `MG_GATE_DOCS`), history
  (`MG_GATE_HISTORY_*`) or full (`MG_GATE_FULL_GOVERNANCE`, `MG_GATE_FULL_DOCS`). There are no prefixes for them, so a
  new name such as `governance.r6_bundle_new_check` matches nothing even though listed names start the same way. The
  configure step refuses a governance or docs test on no list (`tiers: <name>: a governance or docs test on no list
  ...`). A new check therefore cannot drop out of the gate silently: its author picks the list. build.tiers_t7_t13 plants
  such names (T12, T13) and expects the refusal.
- Lookup order: the gate lists, then history, then full. Plain names and plain prefixes only, no patterns.

Counts are from `ctest -N` of a configured tree at the branch head: 2801 registered tests, 2659 of them in the Release
suite.

| Scope | Release suite | What |
|---|---|---|
| gate (no label) | 2152 | product guards |
| `full` | 341 (+142 tier_extended) | useful, slow, or tests of the research and process tools |
| `history` | 166 | history and process governance |

### Gate: 2152 tests

- Product groups, whole: core, unit, regression, policy, perf, cli (all but the full families below), mcp, mgl, midi,
  export, backlog, fullsong, catalog, ux, usability, gui, workspace, studio and Qt offscreen `test_*`, build, listen,
  daw, release and the rest. The MIDI/MGL goldens are in these groups.
- The kill census, all four tests: cli.r6_studio_script_kill_census and _2, _3, _4 (MG-697, sharded by MG-1200). It
  is the live-process workspace save and recovery guard: seeded process kills at line boundaries and inside the commit
  transaction, all-or-nothing on main. The shards split the 24 authored scripts by song (1-6, 7-12, 13-18, 19-24), so
  one shard alone misses the other scripts' cases; all four stay.
- The product oracles, which are C++ and CMake oracles of product behaviour: oracle.production_midi(_negative,
  _fixture), smf_contract, smf_reader_selftest, export_bundle, cli_bundle, lock_contract, tempo_map,
  theory_contract, theory_entry_boundary(*), song_fit, metric_calibration, metric_families,
  multiobjective_ranking, q11_planted and visual_*.
- 145 governance tests, among them:
  - Qt-free and layering: qt_free_core(_selftest), architecture(_negative), qt_forward_decl(_negative),
    r6_auto_dependency_direction, r8_module_edges(_selftest), r7_evidence_no_qt, r8_oracle_isolation,
    r8_oracle_contamination.
  - Security, offline and provider: cli_auth(_selftest), provider_privacy(_negative), offline_probe_*,
    threat_model(_negative), r6_multikey_redaction, r6_mgl_mine_diagnostics_redaction.
  - Workspace access and oracles; edit_paths(_negative).
  - MGL product checks: r6_mgl_diag_registry_fresh, r6_mgl_grammar_fresh, r6_mgl_grammar_diff,
    r6_mgl_mine_diagnostics.
  - Product data and fixtures: r6_role_subset_census, r6_injection_corpus_manifest, r6_bench_report_schema,
    r8_baseline_repeatable, r8_musical_baseline, r6_fixture_manifest, r6_fault_set_manifest, r8_resources_*.
  - CLI and the studio: r6_cli_parity(_planted), r6_cli_reference_*, r6_studio_*, r6_oracle_smf_parity.
  - The full list is MG_GATE_GOVERNANCE in tests/gate_scope.cmake.
- 34 docs tests: the user-facing guides and references (MG_GATE_DOCS).

### Full (CI and on demand): 341 tests in the Release suite

- evidence.* and research.*: the experiment pipeline (mg_evidence) and the research checks.
- Six oracles, by name: oracle.theory_parity (263-560 s), plus the stats and research oracles stats_bootstrap_mc,
  stats_methods_contract, study_statistics, validity_statistics and rng_reference.
- cli.*: the operator and replay families, the studio-client parity and client families, and six slow single tests (60 s or more), plus ne6.reserve_last_2u.
- governance.* that test the process and experiment tools: the gate, build-token and job-run tooling, ledger tool
  parity and ledger stress (ledger_batch, ledger_crash_safety), repo_check helpers, the stats, journal, runner,
  operator, reproduce, pipeline, release, bundle, lineage and selfcheck tools, the experiment Python policy
  (r7_thin_wrappers, r7_residual_python), the lab binary drop, sbom, distribution and qt_attribution.
- To run them: `ctest --preset windows-msvc-release` (the whole suite), `ctest --preset windows-msvc-release -L ^full$`,
  or `cmake --workflow --preset gate-full`.

### History, out of the gate: 166 tests

- Freeze, frozen bytes and seams; registrations, recorded runs and deviations; pins and evidence-build records
  (governance.r6_evidence_build_record included); wording and history words; docs count; moved and retired paths and
  their readers; spec immutability and lifecycle; ledger state, plan rounds and report freshness; the study and paper
  records (citations, claim tables, research register, source register); the round 3-5 guide and research docs
  checks. Names: MG_GATE_HISTORY_GOVERNANCE and MG_GATE_HISTORY_DOCS, and the list in fast-gate-scope.md.
- **Keeping these checks in CI is a stopgap for phase 1 only.** In phase 1, CI (`windows-ci`, `linux-ci`,
  `macos-ci`) still runs them, because CI runs the whole Release suite. The next step, phase 2, with the owner's
  approval: remove the history checks outright, not keep them in CI. The owner's goal is that any file can be edited,
  moved or deleted without those checks blocking it, while CI stays green. Phase 1 deletes no test and no test source.

## Why dropping the core steps keeps the Qt-free proof

The separate core configure, build and test cost about 3.5 min (12-12: 15 s + 49 s + about 2 min). These checks cover
what they proved:

1. **Configure-time link guard.** `cmake/MidiGenesisQtFreeGuard.cmake` runs `mg_assert_qt_free(mg_core)` on every
   configure of the full tree (src/CMakeLists.txt). It walks mg_core's whole link closure: direct, transitive,
   interface, imported targets and targets named in generator expressions. The configure fails if any Qt target or
   network library is reachable. The gate's `configure` step therefore fails before anything builds. The same file
   pins the exact link lists of mg_mcp, midigenesis, midigenesis_mcp, mg_studio_cli and midigenesis_studio_core.
2. **Source guard.** `governance.qt_free_core` scans every mg_core source and header and fails on a Qt or network
   include; `governance.qt_free_core_selftest` proves it refuses each include class. Both are in test-product.
3. **Guard self-test.** `build.qt_free_core_guard` plants Qt and network links (direct, transitive, imported,
   generator expression, library file) and expects the configure guard to fire. It is in test-product.
4. **Configure without Qt.** `build.core_only` configures the tree with Qt off, in two binary folders, and checks that
   mg_core and the Qt-free tools exist. It is in test-product. It configures only; it does not compile.
5. **Layering.** governance.architecture, r6_auto_dependency_direction, r8_module_edges and r7_evidence_no_qt keep
   the core and the Qt-free tools from depending on the Qt side. All are in test-product.
6. **CI keeps the real Qt-free builds.** windows-ci compiles the Qt-free core (Debug, windows-msvc-ninja-core), and
   macos-ci builds and tests the core preset. A core source that compiles only because Qt include paths are around
   would pass 1-5 in the gate but fail there.

What the gate no longer checks locally: compiling and running the core tests on a binary built with no Qt anywhere,
including cli.version and cli.reproduce reporting `qt=false`. CI still covers both (point 6). Run `gate-full` before a
release candidate.

## Exact changes on the branch

- `tests/gate_scope.cmake` (new): the scope lists and rules, plus a script mode
  (`cmake -DNAMES=<file> -P tests/gate_scope.cmake`).
- `tests/tiers.cmake`: includes gate_scope.cmake. In `_mg_tiers_apply` it adds the `history` or `full` label and
  refuses an unlisted governance or docs test. Tier labels are unchanged.
- `CMakePresets.json`:
  - New test presets: `windows-msvc-product`, `windows-msvc-ninja-product`, `agent-ninja-product`,
    `linux-gcc-product`, `linux-clang-product` and `macos-appleclang-product`. Each inherits its `-release` preset
    and excludes the label `^(tier_extended|history|full)$`.
  - New presets named `gate-full`: a configure preset that inherits `gate` and fixes MG_GATE_STEPS to the six steps,
    a matching test preset, and a workflow preset. `gate-full-extended` does the same with test-extended after
    test-release.
  - The `gate` descriptions name the new default steps.
- `cmake/gate.cmake`:
  - `_GATE_DEFAULT_STEPS` is `configure build-release test-product`; with GATE_EXTENDED it is
    `... test-product test-extended`.
  - test-product is added to the known steps, the test-step regex, the -j 24 rule, the Ninja msvc_env wrap and the
    waiver inventory. The waiver manifest's inventory hash falls back to test-product-inventory.txt.
- `tools/repo_check/checks/gate_evidence.cpp`: a manifest with a test-product step needs configure, build-release and
  test-product (`ctest --preset windows-msvc-product`). Older manifests are checked as before. A test-product step
  narrowed with `-R` or `-E` (for example through GATE_TEST_REGEX) is refused: a fast-gate record needs the whole
  product suite. The self-test plants that case ("fast gate narrowed").
- `tests/cmake/tiers_test.cmake` (build.tiers_labels, _t1_t6, _t7_t13 and _real, four parts side by side): the planted projects use listed governance and docs names and check
  the history and full labels; T12 and T13 plant unlisted names and expect the configure refusal.
- Tests that pin the default steps: `tests/r6/gate_workflow` (default-step-commands.txt, resume_test.cmake, the
  fixture README) and `tests/governance/portability/cmake_scripts_portable_test.cmake`.

## Measured (MG-1000 gates on this machine)

| Step | 12-12 run 20261212T172615Z | tonight 20261214T192936Z |
|---|---|---|
| configure | 25 s | 22 s |
| build-release (VS, no sccache) | 56 s (small change) | 948 s (large change) |
| test-release | 2016 s, 2341 tests, all passed | 1120 s, 2658 tests, 76 failed |
| core-configure / core-build-release / core-test-release | 15 s / 49 s / about 2 min | not run (stopped at test-release) |

Tonight's 40 slowest tests (seconds under -j 24): governance.r8_ledger_stale 370, r8_ledger_backlog 329,
r8_later_id_ordering 312, oracle.theory_parity 263, governance.r8_status_accounting 251, cli.r8_explicit_inputs 231,
governance.r8_ledger_roundtrip 149, r6_theory_fixtures_manifest 140, r6_spec_frozen_at_gate 133, round6_bootstrap 117,
ledger_crash_safety 117, cli.r6_studio_catalog_sufficiency 114, research.r7_recording_step 107,
governance.r6_journal_atomic 107, r7_runner_parity 103, ledger_batch 102, round6_migration 100,
r6_ledger_cpp_lint_diff 100, cli.r6_compose_rounds_run 97, governance.repo_check_helpers_shard3 94,
evidence.r8_kit_rec_recover 91, cli.r6_studio_script_kill_census_2 90, governance.r6_stats_parity 90,
cli.r6_studio_script_kill_census_3 85, governance.r6_release_reuse 85, r6_ledger_lint 82,
cli.r6_studio_script_kill_census_4 82, evidence.r7_op_replay 75, cli.r6_studio_script_kill_census 74,
evidence.r7_run_all 73, r7_reproduce 72, governance.r8_spec_lifecycle_delete 71, evidence.r7_selfcheck 70,
governance.r6_pin_manifest 70, r6_stats_cluster_bootstrap_sim 69, r6_journal_kill_points_3 69,
r6_ledger_cpp_validate_diff 67, cli.studio_client_cli_parity.shard3 66, governance.r6_premerge_freshness 66,
cli.r6_studio_analyze_seams_block 59. All 40 are out of the gate.

## Estimate for the new gate

- test-product: 3294 sec*proc on tonight's per-test times and 4193 on 12-12's (the four kill-census tests add about
  305-330 of that), with the longest test 54-90 s. Tonight's run reached about 10 sec*proc per wall second and 12-12's
  about 13, so test-product takes about 5.5-7 min. That is a quarter to a third of tonight's 1120 s and 12-12's 2016 s.
- configure: about 25 s on an existing tree. A first Ninja configure of the gate worktree takes longer.
- build-release: depends on the change and the cache. 1-2 min for a small change with a warm sccache. The first Ninja
  gate in the gate worktree fills the cache, so expect up to about 16 min that one time (tonight's VS full build: 948 s).
- Total: about 8-11 min for a normal gate with a warm cache, and up to about 24 min for a cold one. Both are under 30.

## Risks

- A history or full test can break in CI without the gate noticing. CI keeps running them until phase 2, so check
  `gh run list` after each merge.
- Failures make a gate slower: each failing test reruns once (`--repeat until-pass:2`). The 76 failures tonight are
  almost all in gate scope (core, backlog, fullsong, studio tests), so the fast gate would have failed tonight as
  well, only sooner.
- Waivers: `mg_ledger record` still reads `test-release-inventory.txt` for a waiver, so a waiver on a fast gate is
  refused. Use none. The ebr-007 waiver's test is now history and out of the gate anyway.
- A feature is recorded from a fast gate only on product guards. A feature whose own tests are history or full needs
  `gate-full`, or its tests' results from CI.
- Configure now refuses an unlisted governance or docs test. A branch that adds one without listing it fails at
  configure, which is the intended prompt to classify it.
