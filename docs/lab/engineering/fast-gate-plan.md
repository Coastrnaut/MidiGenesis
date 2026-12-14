# Fast gate plan (phase 1 of the slim-down)

Owner decision 96, 2026-12-14: "do the slim down now and get me a gate that passes in 30 minutes, im not waiting hours
for the next gate". This page is the plan and the record of phase 1. Branch `feat/fast-gate`.

## What the gate runs after this change

Default steps: `configure`, `build-release`, `test-product`.

- `test-product` runs `ctest --preset <family>-product --repeat until-pass:2 -j 24`. The `<family>-product` test
  presets are the Release suite without the labels `history` and `full` (and without `tier_extended`, as before).
- The earlier six steps still exist and can be named:
  `-DGATE_STEPS=configure,build-release,test-release,core-configure,core-build-release,core-test-release`.
- Recommended for the 30-minute target: `-DGATE_PRESET_FAMILY=windows-msvc-ninja`. The Ninja family builds through
  sccache. The Visual Studio family does not, so a large change rebuilds from scratch: tonight's VS `build-release`
  took 948 s.

## How tests are sorted

`tests/gate_scope.cmake` (function `mg_gate_scope`) gives every test one scope, and `tests/tiers.cmake` adds the label
in its existing deferred pass. Plain names and plain prefixes, no patterns. A test that is not named in that file stays
in the gate, so a new test is treated as a product guard until someone names it.

Counts are from the last complete gate inventory (MG-1000 run 20261212T172615Z, 2341 tests). sec*proc is measured
under -j 24 load.

| Scope | Tests | sec*proc | What |
|---|---|---|---|
| gate (no label) | 1695 | 3288 | product guards |
| `full` | 350 | 8438 | useful, slow, or tests of research and process tools |
| `history` | 296 | 6296 | history and process governance |

### Keep (gate): 1695 tests

- core 635, cli 331, studio and Qt offscreen `test_*` about 480, perf 32, mcp 25, ux 17, build 14, catalog 14, listen 10,
  fullsong 9, gui 9, usability 9, workspace 6, export 5, and smaller groups (unit, regression, policy, midi, mgl, daw,
  evolution, release, visualhost and more).
- 30 governance tests that guard the product:
  - Qt-free and architecture: qt_free_core(_selftest), architecture(_negative), qt_forward_decl(_negative),
    qt_tests_headless, msvc_flags_guard.
  - Security, offline and provider rules: cli_auth(_selftest), provider_privacy(_negative),
    offline_probe_negative, offline_probe_selftest, threat_model(_negative), r6_multikey_redaction,
    r6_mgl_mine_diagnostics_redaction.
  - Workspace: workspace_access, workspace_access_negative, workspace_access_negative_sql, and the workspace
    envelope, fault, schema and sqlite oracles (7 tests).
  - Interop and install: r6_mcp_interop_structural, r6_install_without_python.
- The MIDI/MGL goldens stay because they live in core., regression., mgl., export. and test_*, none of which is labelled.

### Move to `full` (CI and on demand): 350 tests

- evidence.* 144 and research.* 14: the experiment pipeline (mg_evidence). oracle.* 28: the independent Python
  oracles; oracle.theory_parity alone takes 560 s.
- cli.* 21: the operator and replay families (cli.operator_*, cli.r6_operator_*), the studio client parity and
  client families (cli.studio_client_cli_parity*, cli.r6_studio_client_*), cli.r6_studio_script_kill_census*, plus the
  single slow tests cli.r8_explicit_inputs, cli.r6_studio_catalog_sufficiency, cli.r6_compose_rounds_run,
  cli.r7_plan_set, cli.r6_studio_analyze_seams_block and cli.r7_theory_fixtures_generate. Also ne6.reserve_last_2u.
- governance.* 142 that test live tools rather than records: gate tooling (gate_*, r6_gate_*), job_run, build_token,
  temp_*, script policy and portability, repo_check, ledger tool parity (r6_ledger_cpp_*, r6_mg_ledger_*,
  ledger_validator), stats, journal, runner, operator, oracle, reproduce, pipeline, release, bundle, lineage,
  selfcheck, tables, MGL generated grammar, theory reference, drift, multiverse and multiplicity, r8 test-select and
  candidate checks. Also sbom, distribution and qt_attribution.
- Run them with `ctest --preset windows-msvc-release` (the whole suite), `ctest --preset windows-msvc-release -L ^full$`,
  or the old six gate steps.

### Out of the gate (`history`): 296 tests

- docs.* 54.
- governance.* 242: freeze and frozen seams (r6_seam_contract_frozen, r6_*_frozen, r8_freeze_pass*,
  r7_freeze_parity), registrations, pins and evidence build records (r6_pin_manifest, r6_evidence_build_*,
  including governance.r6_evidence_build_record), wording and history words (no_round_wording*,
  round_wording_inventory, r6_null_wording, ledger_wording), docs count and moved or retired paths (r8_docs_*,
  r8_retirement*, r8_source_paths*, r8_test_paths*, r8_reader_docs_reads*), gated-spec immutability
  (r6_spec_frozen_at_gate, r8_spec_*), ledger state and report freshness (r8_ledger_*, r8_status_accounting,
  r8_later_id_ordering, owner_review, r6_premerge_freshness, r6_readme_status, r6_generated_files_regenerated),
  round bootstrap and migration (round*), census checks (r8_*_census*), citations, claim tables, the research
  register, release docs and readiness, and review-record checks (accessibility_*, keyboard_journey, handoff,
  ia_catalogue, owner_walkthrough, protocol, evaluation_protocol, quality_gate and similar).
- **The CI stopgap holds for phase 1 only.** In phase 1, CI (`windows-ci`, `linux-ci`, `macos-ci`) still runs the
  history checks, because CI runs the whole Release suite. That is not permanent. Next step, phase 2, with the owner's
  approval: remove the history checks outright, not just keep them in CI. The owner's goal is that any file can be
  edited, moved or deleted without those checks blocking it, while CI stays green. Phase 1 deletes no test and no test
  source.

## Why dropping the core steps keeps the Qt-free proof

The separate core configure, build and test cost about 3.5 min (12-12: 15 s + 49 s + about 2 min). They are covered
by the following:

1. **Configure-time link guard.** `cmake/MidiGenesisQtFreeGuard.cmake` runs `mg_assert_qt_free(mg_core)` on every
   configure of the full tree (src/CMakeLists.txt). It walks mg_core's whole link closure: direct, transitive,
   interface, imported targets and targets named in generator expressions. The configure fails if any Qt target or
   network library is reachable. The gate's `configure` step therefore fails before anything builds. The same file
   pins the exact link lists of mg_mcp, midigenesis, midigenesis_mcp, mg_studio_cli and midigenesis_studio_core.
2. **Source guard.** `governance.qt_free_core` scans every mg_core source and header and fails on a Qt or network
   include. `governance.qt_free_core_selftest` proves it refuses each include class. Both stay in test-product.
3. **Guard self-test.** `build.qt_free_core_guard` plants Qt and network links (direct, transitive, imported,
   generator expression, library file) and expects the configure guard to fire. It stays in test-product.
4. **Configure without Qt.** `build.core_only` configures the tree with Qt off, in two binary folders, and checks that
   mg_core and the Qt-free tools exist (51 s). It stays in test-product. It configures only; it does not compile.
5. **Layering.** `governance.architecture(_negative)` keeps core from depending on Qt-side modules. It stays in
   test-product.
6. **CI keeps the real Qt-free builds.** windows-ci compiles the Qt-free core (Debug, the windows-msvc-ninja-core
   preset), and macos-ci builds and tests the core preset. A core source that compiles only because Qt include paths
   are around would pass 1-5 in the gate but fail there.

What the gate no longer checks locally: compiling and running the core tests on a binary built with no Qt anywhere,
including cli.version and cli.reproduce reporting `qt=false`. CI still checks both (see 6 above). Run them by hand
with the old six steps before a release candidate.

## Exact changes on the branch

- `tests/gate_scope.cmake` (new): the scope rules above, plus a script mode
  (`cmake -DNAMES=<file> -P tests/gate_scope.cmake`) that prints the scope of each listed name. The counts on this
  page come from it.
- `tests/tiers.cmake`: includes gate_scope.cmake and adds the `history` or `full` label in `_mg_tiers_apply`. Tier
  labels are unchanged.
- `CMakePresets.json`: new test presets `windows-msvc-product`, `windows-msvc-ninja-product`, `agent-ninja-product`,
  `linux-gcc-product`, `linux-clang-product` and `macos-appleclang-product`, each inheriting its `-release` preset with
  the exclude label `^(tier_extended|history|full)$`. The descriptions of the `gate` configure and workflow presets
  name the new default steps.
- `cmake/gate.cmake`:
  - `_GATE_DEFAULT_STEPS` is now `configure build-release test-product`; with GATE_EXTENDED it is
    `... test-product test-extended`.
  - The new step test-product is added to `_GATE_KNOWN_STEPS`, `_GATE_TEST_STEPS_RX`, the -j 24 rule, the Ninja
    msvc_env wrap and the waiver inventory.
  - The waiver manifest's inventory hash falls back to test-product-inventory.txt.
- `tools/repo_check/checks/gate_evidence.cpp`: a manifest that has a test-product step needs configure,
  build-release and test-product (`ctest --preset windows-msvc-product`) instead of the six steps. Older manifests are
  checked as before.
- `tests/r6/gate_workflow`: default-step-commands.txt now holds the three new commands. resume_test.cmake expects
  `gate.prepare,gate.configure,gate.build-release,gate.test-product`. The fixture README says why.

## Timing

See the "Measured" section below (filled in from tonight's gate).

## Risks

- A history or full test can break in CI and the gate will not notice. CI keeps running them until phase 2, so watch
  `gh run list` after each merge.
- Waivers: `mg_ledger record` still reads `test-release-inventory.txt` for a waiver. A waiver on a fast gate would
  be refused, so use none. The ebr-007 waiver's test, governance.r6_evidence_build_record, is now labelled history
  and is out of the gate anyway.
- Agents and the lead must not record features from a fast gate on checks that left it (governance or evidence
  results). The gate now speaks only for product guards.
