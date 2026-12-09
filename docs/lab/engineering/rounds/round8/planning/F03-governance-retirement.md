# R8F03 Governance retirement: planning note (static, no ids yet)

Lead brief 2026-12-09. Plan handle: round8-master-plan.md §R8F03, line 384 (phase 2A; entry 01, 02 reader
precursor, 05, 07; governance engineer and QA). Dependency rule (line 125): classify meaningful checks before
relabel or retirement, and do not hold back a cheap safe selection change for whole-corpus retirement.

## Scope and acceptance references

- Classify every check by the invariant it protects. Keep the meaningful safety, oracle, coverage and test-honesty
  checks. Move doc-dependent critical checks to typed data. Retire pure path/text/hash police only after a recorded
  disposition. Use the existing native checks and CTest, not a new cache system. Keep test selection conservative.
- Exit: a before/after assertion and negative-mutation map; unknown dependencies fall back to the full run; stale or
  unknown changes are not masked; obsolete exemptions are removed only after verification.
- R8F03-AC01 Obsolete path: an old RC1 Markdown fixture is removed after closeout and nothing fails only because of
  that path. Negative: the critical product invariant is still checked separately.
- R8F03-AC02 Critical check migration: a structured-resource mutant formerly caught by a doc hash fails the new check
  with a field-specific reason. Negative: a valid editorial rename does not fail.
- R8F03-AC03 Unknown dependency: an unmapped change gets the full relevant gate or a refusal, never an empty success.
- R8F03-AC04 Changed inputs: rename, delete or config changes are re-evaluated on every run, with full fallback on
  uncertainty and no cached selection. A planted omitted dependency must fall back.
- R8F03-AC05 Oracle isolation: shared with R8F33-AC01; an independent target must not be contaminated by a shared
  critical algorithm or constant.
- R8F03-AC06 Test honesty: a runner that exits 0 before its assertions run, or prints a misleading OK, is detected.
  Retries never count as a pass.
- Shared with R8F24-AC06 and R8F26-AC02/03; C09, C10, R8-43, R8-53 (the no-Python allow-list narrows to Spec Kit and
  Ableton) and DM-014 (protected paths) also point here.

## Current facts

- Inventory source: the CTest files of `build/windows-msvc` (main checkout, configured 2026-12-08 15:45, near main
  07a97733e), read only.
  - 346 tests: 298 `governance.*` and 48 `docs.*`, run by 234 distinct checkers.
  - Runners: 229 `cmake -P`, of which 107 go through `cmake/RepoCheckDriver.cmake` to `mg_repo_check <check>`. Also 79
    `mg_core_tests <subcommand>`, 33 Python, 3 `mg_ledger` and 2 `mg_qt_tests`.
  - Each registration's file:line is in Appendix A. Lines marked "name first seen" were generated in a foreach or a
    helper.
- Main registration files:
  - tests/governance/CMakeLists.txt (839 lines; its header comment at lines 8-47 already maps older names to their
    native checks);
  - tests/repo_check/batches/*.cmake (r6-260 .. r6-293, mg-866-*, c11, c45, lead-2026-12-06);
  - tests/ledger_cpp/CMakeLists.txt, tests/r6/experiments.cmake, tests/r6/operator/**, tests/evidence/CMakeLists.txt
    and tests/oracles/CMakeLists.txt.
- `mg_repo_check` has 100 check sources under tools/repo_check/checks/. About 70 of them name `docs/`, `.md`, README,
  CLAUDE.md or `specs/` paths in string literals (grep count; reads were not traced). Doc reading is mostly in
  mg_repo_check checks, not in the mg_core_tests subcommands.
- Retirement precedent:
  - docs/lab/engineering/rounds/round6/retired-checks.md (MG-867) and retired-checks-mg869.md. Each retired name was
    run once on the base commit. Its output went to `.autonomy/evidence/MG-867/retired/`, with sha256, verdict,
    script blob and commit in a table.
  - `governance.r6_retired_checks_recorded` (`mg_repo_check retired-checks`) keeps that table, the outputs and the
    absence of the names in live files consistent. F03 reuses this pattern; it needs no new mechanism.
- Name coupling (a relabel is not free):
  - CMakePresets.json:437, 455, 535, 553, 621 filter on `^(governance|docs)\.`;
  - the gate and CLAUDE.md commands use the same regex;
  - `governance.r6_test_lists_per_area` (TL-009) treats a removed name as a lost test, so every rename or retirement
    must update the per-area lists in the same change;
  - ledger acceptance strings name tests (for example MG-970's `governance.r6_bundle_*` regex).
- Selection today is the targeted-test rule (CLAUDE.md cycle-time rule 2: feature regexes, gov/docs, touched-area
  tests). Nothing maps paths to labels by machine yet. That is the gap behind AC03 and AC04.

## Classification (346 tests)

| Class | Count | Meaning | Main families |
|---|---|---|---|
| Keep | 94 | Protects a product, safety, legal or test-honesty invariant | layering (qt_free_core, architecture, r7_evidence_no_qt); workspace store safety and oracles; offline/privacy/redaction; holdout seal and no-peek; independent oracles (oracle_*, stats/theory reference, test_oracle_allowlist); test honesty (test_honesty, test_lists_per_area, windows_only_labels, qt_tests_headless); build hygiene and portability; licence and distribution (sbom, distribution, qt_attribution); generated-file freshness; fixture and golden pins; CLI/GUI seam parity |
| Keep, relabel | 89 | Behaviour tests of the evidence tooling (bundle, journal, lineage, runner, release, reproduce, tables, stats, operator transcript and replay) filed under `governance.` | relabel to `evidence.*` in one change with the per-area lists, presets and ledger strings; no behaviour change |
| Owner decision | 37 | Process tooling (mg_ledger cases, owner review, premerge, merge order, spec frozen at gate, repath, gate workflow, build token, agent slots) | keep while the ledger, Spec Kit specs and slot process exist; F43 wants no active specs on the merge candidate, so spec_frozen, repath and the ledger reports need a decision |
| Replace | 62 | Doc-dependent checks. Some guard a real invariant (offline offer policy, privacy guide facts, release readiness, threat model, MGL grammar reference, CLI cookbook commands); most check prose | for each: name the invariant, move it to typed data or a product test (AC02), move command/link checks to the F44 docs check, retire the prose police |
| Retire after X06 | 64 | Round 3-5 guide/research/handoff police, Round 7 migration police (Python-oracle parity, thin wrappers, residual Python, equivalence report) and R6 registered-experiment freezes and the paper pipeline | retire with a recorded last verdict once their subject is gone (X06 closeout, Round 8 removal of the Python) |

By prefix: `governance.*` is 91 keep, 89 keep-relabel, 37 owner, 44 replace and 37 retire. `docs.*` is 3 keep, 18 replace
and 27 retire. No `docs.*` test survives F43 as a docs-tree check unless F44 takes it over.

## Proposed design and seams

1. **Disposition table** (typed data, not prose): `tests/governance/dispositions.json`, one row per test name.
   Columns: invariant, class, replacement test (if any), evidence path, removal commit. A new mg_repo_check subcommand
   `dispositions` checks it against `ctest -N` for no name without a row, and against the per-area lists. It replaces
   the prose table check of retired-checks.md for new retirements; the old table stays readable history.
2. **Retire** reuses the MG-867 recorder pattern in C++/CMake (no Python): run the registered command once on the
   base commit and store the output under `.autonomy/evidence/<id>/retired/`. Record the sha256, verdict, script blob
   and commit, then delete the registration, the checker and the per-area list entry in the same change.
3. **Replace** (AC02): for each doc-dependent critical check, write the invariant as a typed resource field or a
   product test. Examples: the offline offer policy as a consent/offline state test in the CLI and Qt suites instead
   of `docs.online_offer_policy`; the release-readiness rows from typed release data; the MGL grammar reference
   generated from the grammar and checked for freshness, as `r6_mgl_grammar_fresh` already is. Deliver an old/new
   assertion map, a structured-field mutant that must fail with a field reason, and an editorial rename that must
   pass.
4. **Selection** (AC03/AC04, cheap first): a path-to-label map in CMake data. Every unmapped changed path or a changed
   CMake/config file selects the full suite. No cache is kept: each run is evaluated from `git diff --name-only`.
   Plant an omitted dependency and confirm the full fallback.
5. **Honesty** (AC06): extend `governance.r6_test_honesty`. A test whose output lacks its final OK line, or whose
   exit precedes the last assertion marker, fails. A rerun never counts as a pass (known-flaky stays reported).
6. **Relabel**: one mechanical change that renames 89 tests to `evidence.*`, with the per-area lists, the preset
   regexes, the gate, the CLAUDE.md commands (owner edit) and ledger acceptance strings. Gated on its own.

## File ownership (proposed)

tests/governance/**, tests/repo_check/**, tools/repo_check/** (new `dispositions`; removal of retired checks),
tests/ledger_cpp/CMakeLists.txt (labels only), tests/r6/experiments.cmake and tests/r6/operator/** (relabel only),
CMakePresets.json filters (shared with F26; one writer), a new tests/governance/dispositions.json. Not owned:
src/**, product tests, docs (F43/F44).

## Predecessors

F01; F02 (reader/provenance seam before any deletion of a path a reader uses); F05 (census baseline, so the count of
assertions before and after is pinned); F07 (resource seam for typed data); X06 closeout for the "retire after X06"
class; F27/F35 for the Python-oracle parity tests (they retire only when their Python is removed).

## Independent oracle and test plan

- Per retired test: the recorded last run plus a planted fixture showing that its subject is gone (AC01).
- Per replaced test: the assertion map, a structured mutant that fails with a field reason, and an editorial rename
  that passes (AC02).
- Selection: a planted unmapped path and a planted omitted dependency must both select the full suite; compare the
  selected list with the full list (AC03/AC04).
- Honesty: planted runners that exit 0 early, print OK without assertions, or pass only on a retry (AC06).
- Oracle isolation: a negative configure in which an oracle target links the product's critical algorithm (AC05,
  shared with F33).
- The ctest -N name diff, before against after, shows every removed name in the disposition table.

## Risks

- Renames break the gate and preset regexes, the ledger acceptance strings and TL-009 at once. Do them in one change
  and gate it alone.
- Doc checks that hide a real invariant (offline default, consent, licences) could be retired as prose by mistake.
  The disposition row must name the invariant, and QA reviews each "retire" with a protected-invariant column.
- Freeze, holdout and paper checks guard runs of record. Retire them only after the X06 closeout and the owner's go.
- Process tests depend on the round model (ledger, specs). F43 wanting no active specs conflicts with spec_frozen and
  repath until the owner decides the ledger's future.

## Open questions (recommended default)

1. Do the 37 process-tooling tests stay? Default: keep through Round 8 (the ledger and gates still run). Decide at
   X06 together with F43's "no active specs" rule.
2. Relabel 89 evidence-tool tests now or after the Python removal? Default: after F27/F35, in the same window as the
   Python-oracle retirements, so the regexes change once.
3. Where does the disposition table live? Default: tests/governance/dispositions.json (machine data, outside the F43
   doc count).
4. Holdout and no-peek checks: default keep until the owner retires the R6 holdout after the X06 closeout.

## Appendix A: inventory by class (name, registration file:line, runner and checker)

Generated from the build tree's CTest files and `git grep` of the CMake sources, then classified by name and checker
rules. A class is a first assignment for QA review, not a final disposition.

### A.K Keep (94)


*CLI/GUI seam parity* (5)

| Test | Registered at | Runner and checker |
|---|---|---|
| `docs.r6_studio_action_audit` | tests/cli/CMakeLists.txt:851 (name first seen; generated in a loop or helper) | cmake: `tests/cli/studio/audit/studio_action_audit.cmake` |
| `governance.r6_cli_parity` | tests/cli/studio/parity/parity.cmake:10 | mg_core_tests: `r6_cli_parity_check` |
| `governance.r6_cli_parity_planted` | tests/cli/studio/parity/parity.cmake:15 | mg_core_tests: `r6_cli_parity_check` |
| `governance.r6_studio_action_audit` | cmake/regen_generated.cmake:29 (name first seen; generated in a loop or helper) | cmake: `tests/cli/studio/audit/studio_action_audit.cmake` |
| `governance.r6_studio_catalog_covers_entries` | tests/cli/studio/catalog/catalog.cmake:25 | mg_core_tests: `r6_studio_catalog_check` |

*independent oracles and oracle isolation (F03-AC05)* (12)

| Test | Registered at | Runner and checker |
|---|---|---|
| `docs.round5_journey_oracles` | tests/round5_journeys.cmake:16 | mg_core_tests: `round5_journey_oracles` |
| `docs.round5_journey_oracles_negative` | tests/round5_journeys.cmake:27 | mg_core_tests: `round5_journey_oracles` |
| `governance.oracle_independence` | tests/oracles/CMakeLists.txt:37 | cmake: `tests/oracles/OracleIndependenceTest.cmake` |
| `governance.r6_oracle_metric_family_parity` | tests/oracles/CMakeLists.txt:47 | cmake: `tests/oracles/metric_family/MetricFamilyOracle.cmake` |
| `governance.r6_oracle_smf_parity` | tests/oracles/CMakeLists.txt:65 | cmake: `tests/oracles/fileformat/OracleSmfParity.cmake` |
| `governance.r6_oracle_stats_parity` | tests/oracles/stats/Register.cmake:18 | cmake: `tests/oracles/stats/StatsParity.cmake` |
| `governance.r6_stats_parity` | tests/governance/CMakeLists.txt:222 | python: `tests/r6/runner/test_stats_parity.py` |
| `governance.r6_theory_reference` | tests/governance/CMakeLists.txt:95 | python: `scripts/experiments/theory_reference/test_theory_reference.py` |
| `governance.r6_theory_reference_frozen` | tests/governance/CMakeLists.txt:97 | python: `scripts/experiments/theory_reference/test_theory_reference.py` |
| `governance.r6_theory_reference_selftest` | tests/governance/CMakeLists.txt:93 | python: `scripts/experiments/theory_reference/test_theory_reference.py` |
| `governance.r7_generator_independence` | tests/r7/validity_sets/validity_sets.cmake:27 | cmake: `tests/governance/r7_generator_independence.cmake` |
| `governance.r7_test_oracle_allowlist` | tests/harness/harness.cmake:95 | cmake: `tests/governance/r7/test_oracle_allowlist.cmake` |

*layering: Qt-free core, dependency direction, no Qt in mg_evidence* (8)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.architecture` | tests/repo_check/batches/r6-272.cmake:7 | repo_check: `architecture` |
| `governance.architecture_negative` | tests/repo_check/batches/r6-272.cmake:8 | repo_check: `architecture` |
| `governance.qt_forward_decl` | tests/repo_check/batches/r6-272.cmake:16 | repo_check: `qt-forward-decl` |
| `governance.qt_forward_decl_negative` | tests/repo_check/batches/r6-272.cmake:17 | repo_check: `qt-forward-decl` |
| `governance.qt_free_core` | tests/repo_check/batches/r6-272.cmake:11 | repo_check: `qt-free-core` |
| `governance.qt_free_core_selftest` | tests/repo_check/batches/r6-272.cmake:12 | repo_check: `qt-free-core` |
| `governance.r6_auto_dependency_direction` | tests/core/CMakeLists.txt:1087 | mg_core_tests: `r6_auto_dependency_direction_check` |
| `governance.r7_evidence_no_qt` | tests/evidence/CMakeLists.txt:10 | cmake: `tests/evidence/no_qt.cmake` |

*build hygiene and portability* (15)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.cmake_script_policy` | tests/repo_check/batches/lead-2026-12-06.cmake:4 | repo_check: `cmake-script-policy` |
| `governance.cmake_script_policy_selftest` | tests/repo_check/batches/lead-2026-12-06.cmake:6 | repo_check: `cmake-script-policy` |
| `governance.msvc_flags_guard` | tests/governance/CMakeLists.txt:568 | cmake: `tests/governance/msvc_flags_guard_test.cmake` |
| `governance.r6_repo_check_helpers` | tests/repo_check/CMakeLists.txt:7 | repo_check: `self-test` |
| `governance.r6_tooling_portable` | tests/repo_check/batches/r6-292.cmake:6 | repo_check: `tooling-portable` |
| `governance.r6_tooling_portable_selftest` | tests/repo_check/batches/r6-292.cmake:8 | repo_check: `tooling-portable` |
| `governance.r7_cmake_scripts_portable` | cmake/agent_slot.cmake:106 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/cmake_scripts_portable_test.cmake` |
| `governance.r7_fp_flags` | cmake/MidiGenesisCompilerFlags.cmake:57 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/fp_flags_test.cmake` |
| `governance.r7_linux_presets` | tests/governance/r7/linux_presets_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/linux_presets_test.cmake` |
| `governance.r7_repo_check_portable` | tests/governance/r7/repo_check_portable_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/repo_check_portable_test.cmake` |
| `governance.r7_source_bytes` | tests/repo_check/batches/c45.cmake:5 | repo_check: `source-bytes` |
| `governance.r7_source_bytes_selftest` | tests/repo_check/batches/c45.cmake:7 | repo_check: `source-bytes` |
| `governance.temp_cleanup` | tests/repo_check/batches/c11.cmake:5 | repo_check: `temp-cleanup` |
| `governance.temp_cleanup_selftest` | tests/repo_check/batches/c11.cmake:7 | repo_check: `temp-cleanup` |
| `governance.temp_leak` | tests/governance/CMakeLists.txt:733 | cmake: `tests/governance/temp_leak.cmake` |

*licence and distribution obligations (MIT, LGPL offer, Qt attribution)* (4)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.distribution` | tests/repo_check/batches/r6-281.cmake:15 | repo_check: `distribution` |
| `governance.qt_attribution` | tests/repo_check/batches/r6-281.cmake:9 | repo_check: `qt-attribution` |
| `governance.r6_install_without_python` | tests/repo_check/batches/r6-281.cmake:25 | cmake: `tests/repo_check/drivers/r6-281-install-without-python.cmake` |
| `governance.sbom` | tests/repo_check/batches/r6-281.cmake:13 | repo_check: `sbom` |

*generated-file freshness (typed sources)* (8)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.generated_staleness_labels` | tests/governance/CMakeLists.txt:584 | cmake: `cmake/regen_generated.cmake` |
| `governance.r6_cli_reference_complete` | cmake/regen_generated.cmake:32 (name first seen; generated in a loop or helper) | cmake: `tests/r6/cli_reference/cli_reference_check.cmake` |
| `governance.r6_cli_reference_deterministic` | generated (loop/helper); see the checker | cmake: `tests/r6/cli_reference/cli_reference_check.cmake` |
| `governance.r6_generated_files_regenerated` | tests/governance/CMakeLists.txt:482 | cmake: `tests/r6/process/generated_files.cmake [MG_LEDGER]` |
| `governance.r6_mgl_diag_registry_fresh` | tests/core/CMakeLists.txt:580 | mg_core_tests: `r6_mgl_diag_registry_fresh` |
| `governance.r6_mgl_grammar_fresh` | tests/mgl/CMakeLists.txt:170 | mg_core_tests: `r6_mgl_grammar_fresh` |
| `governance.r6_studio_client_catalog` | cmake/regen_generated.cmake:30 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/client/../client/client_catalog.cmake` |
| `governance.r6_studio_client_schema` | tests/r6/operator/client/client.cmake:13 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/client/../client/client_schema.cmake` |

*offline default, privacy/redaction, tool-safety corpora* (10)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.offline_probe_negative` | tests/repo_check/batches/r6-282.cmake:16 | cmake: `tests/repo_check/r6-282/offline_probe_driver.cmake` |
| `governance.offline_probe_selftest` | tests/repo_check/batches/r6-282.cmake:11 | repo_check: `offline-probe` |
| `governance.provider_privacy` | tests/repo_check/batches/r6-272.cmake:35 | repo_check: `provider-privacy` |
| `governance.provider_privacy_negative` | tests/repo_check/batches/r6-272.cmake:36 | repo_check: `provider-privacy` |
| `governance.r6_fuzz_oracle_selftest` | tests/r6/toolsafety/fuzz/fuzz.cmake:11 | mg_core_tests: `r6_schema_fuzz_check` |
| `governance.r6_injection_corpus_manifest` | tests/cli/studio/toolsafety/toolsafety.cmake:49 | mg_core_tests: `r6_toolsafety_inject_check` |
| `governance.r6_mgl_mine_diagnostics` | tests/governance/CMakeLists.txt:139 | mg_core_tests: `mine_diagnostics_check` |
| `governance.r6_mgl_mine_diagnostics_redaction` | tests/governance/CMakeLists.txt:149 | mg_core_tests: `mine_diagnostics_redaction_check` |
| `governance.r6_multikey_redaction` | tests/r6/multikey/multikey.cmake:20 | mg_qt_tests: `r6_multikey_redaction_check <B>/tests/r6_multikey/redaction` |
| `governance.r6_role_subset_census` | tests/cli/studio/toolsafety/toolsafety.cmake:14 | mg_core_tests: `r6_toolsafety_audit_check` |

*fixture/golden pins and tool contracts* (13)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.owner_scripts` | tests/repo_check/batches/r6-289.cmake:21 | repo_check: `owner-scripts` |
| `governance.owner_scripts_selftest` | tests/repo_check/batches/r6-289.cmake:22 | repo_check: `owner-scripts` |
| `governance.quality_gate` | tests/regression/CMakeLists.txt:78 (name first seen; generated in a loop or helper) | cmake: `cmake/QualityGate.cmake` |
| `governance.quality_gate_negative` | tests/CMakeLists.txt:202 (name first seen; generated in a loop or helper) | cmake: `cmake/QualityGate.cmake` |
| `governance.r6_bench_report_schema` | tests/core/CMakeLists.txt:421 | mg_core_tests: `r6_bench_report_schema_check` |
| `governance.r6_fault_set_manifest` | tests/core/CMakeLists.txt:443 | mg_core_tests: `r6_fault_set_check` |
| `governance.r6_fixture_manifest` | tests/repo_check/batches/mg-866-seal.cmake:44 | repo_check: `fixture-manifest` |
| `governance.r6_mcp_interop_structural` | tests/repo_check/r6-284/mcp_structural_driver.cmake:13 | cmake: `tests/repo_check/r6-284/mcp_structural_driver.cmake` |
| `governance.r6_owner_tools_cmake` | tests/repo_check/batches/r6-289.cmake:11 | cmake: `tests/repo_check/drivers/r6-289-owner-tools.cmake` |
| `governance.r6_perf_runner_cmake` | tests/repo_check/batches/r6-288.cmake:12 | cmake: `tests/repo_check/drivers/r6-288-perf-runners.cmake` |
| `governance.r6_pin_manifest` | tests/repo_check/r6-284/pin_manifest_driver.cmake:14 | cmake: `tests/repo_check/r6-284/pin_manifest_driver.cmake` |
| `governance.r6_repin_cause` | tests/repo_check/r6-284/repin_cause_driver.cmake:14 | cmake: `tests/repo_check/r6-284/repin_cause_driver.cmake` |
| `governance.r6_update_goldens_report` | tests/repo_check/r6-284/update_goldens_driver.cmake:13 | cmake: `tests/repo_check/r6-284/update_goldens_driver.cmake` |

*test honesty: no silent skip, no lost names (F03-AC06)* (6)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.qt_tests_headless` | tests/qt_headless.cmake:20 | mg_core_tests: `qt_headless_check` |
| `governance.r6_gate_known_flaky` | tests/governance/CMakeLists.txt:549 | cmake: `tests/r6/gate_workflow/known_flaky_test.cmake` |
| `governance.r6_musicxml_xsd_skip_reason` | tests/cli/CMakeLists.txt:38 | cmake: `tests/cmake/musicxml_xsd_skip_reason_check.cmake` |
| `governance.r6_test_honesty` | tests/r6/end_user_paths/end_user_paths.cmake:30 | cmake: `tests/r6/end_user_paths/test_honesty.cmake` |
| `governance.r6_test_lists_per_area` | tests/governance/CMakeLists.txt:506 | cmake: `tests/r6/process/test_lists_per_area.cmake` |
| `governance.r7_windows_only_labels` | tests/governance/CMakeLists.txt:635 | cmake: `tests/governance/r7/windows_only_labels_test.cmake` |

*holdout seal and no-peek (keep until the holdout is retired by the owner)* (5)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.r6_holdout_after_freeze` | generated (loop/helper); see the checker | mg_core_tests: `holdout_after_freeze_check` |
| `governance.r6_holdout_sealed` | tests/repo_check/batches/mg-866-seal.cmake:37 | repo_check: `holdout-sealed` |
| `governance.r6_holdout_unsealed` | generated (loop/helper); see the checker | mg_core_tests: `holdout_unsealed_check` |
| `governance.r7_recorded_inputs_no_peek` | tests/r6/runner/r7_runner_checks.cmake:16 | mg_core_tests: `r7_recorded_inputs_no_peek` |
| `governance.r7_tests_no_holdout_names` | tests/harness/harness.cmake:102 | cmake: `tests/governance/r7/tests_no_holdout_names.cmake` |

*workspace store safety and independent oracles* (8)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.reconcile_no_side_effects` | tests/governance/CMakeLists.txt:368 | mg_core_tests: `reconcile_no_side_effects` |
| `governance.workspace_access` | tests/repo_check/batches/r6-272.cmake:21 | repo_check: `workspace-access` |
| `governance.workspace_access_negative` | tests/repo_check/batches/r6-272.cmake:22 | repo_check: `workspace-access` |
| `governance.workspace_access_negative_sql` | tests/repo_check/batches/r6-272.cmake:25 | repo_check: `workspace-access` |
| `governance.workspace_envelope_oracle` | tests/governance/CMakeLists.txt:340 | mg_core_tests: `workspace_envelope_oracle` |
| `governance.workspace_fault_oracle` | tests/qt/CMakeLists.txt:76 | python: `tests/scripts/test_workspace_fault_oracle.py` |
| `governance.workspace_schema_oracle` | tests/qt/CMakeLists.txt:451 | mg_qt_tests: `workspace_schema_oracle` |
| `governance.workspace_sqlite_oracle` | tests/qt/CMakeLists.txt:135 | python: `tests/scripts/test_workspace_sqlite_oracle.py` |

### A.KR Keep, relabel to evidence.* (evidence-tool behaviour) (89)


*evidence-tool behaviour (keep; relabel evidence.*)* (89)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.r6_brief_robustness_selftest` | tests/governance/CMakeLists.txt:88 | python: `scripts/experiments/validity.py` |
| `governance.r6_bundle_canonical` | tests/r6/experiments.cmake:203 | mg_core_tests: `r6_bundle_canonical` |
| `governance.r6_bundle_verify` | tests/r6/experiments.cmake:215 | mg_core_tests: `r6_bundle_verify` |
| `governance.r6_bundle_volatile_split` | tests/r6/experiments.cmake:227 | mg_core_tests: `r6_bundle_volatile_split` |
| `governance.r6_claim_table_no_instrument_backing` | tests/r6/experiments.cmake:477 | mg_core_tests: `r6_claim_table_no_instrument_backing` |
| `governance.r6_claim_table_rules` | tests/r6/experiments.cmake:437 | mg_core_tests: `r6_claim_table_rules` |
| `governance.r6_claim_table_rules_frozen` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_claim_table_weights` | tests/r6/experiments.cmake:464 | mg_core_tests: `r6_claim_table_weights` |
| `governance.r6_cleanroom_compare` | tests/r6/experiments.cmake:354 | mg_core_tests: `r6_cleanroom_compare` |
| `governance.r6_cleanroom_planted_diff` | tests/r6/experiments.cmake:367 | mg_core_tests: `r6_cleanroom_planted_diff` |
| `governance.r6_construct_stats` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_construct_stats.py` |
| `governance.r6_corpus_census` | tests/governance/CMakeLists.txt:122 | mg_core_tests: `corpus_census_check` |
| `governance.r6_corpus_loader` | tests/governance/CMakeLists.txt:106 | mg_core_tests: `corpus_loader_check` |
| `governance.r6_critique_stored_corpus` | tests/governance/CMakeLists.txt:168 | mg_core_tests: `critique_stored_check` |
| `governance.r6_critique_validation_set` | tests/governance/CMakeLists.txt:74 | python: `scripts/experiments/validity.py` |
| `governance.r6_deviation_planted` | tests/governance/CMakeLists.txt:747 (name first seen; generated in a loop or helper) | python: `tests/r6/runner/test_deviation.py` |
| `governance.r6_deviation_report` | tests/governance/CMakeLists.txt:748 (name first seen; generated in a loop or helper) | python: `tests/r6/runner/test_deviation.py` |
| `governance.r6_drift_clean` | tests/r6/experiments.cmake:545 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_drift` |
| `governance.r6_drift_planted` | tests/r6/experiments.cmake:545 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_drift` |
| `governance.r6_drift_unmarked` | tests/r6/experiments.cmake:545 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_drift` |
| `governance.r6_evidence_build_after_products` | generated (loop/helper); see the checker | mg_core_tests: `r6_evidence_build` |
| `governance.r6_evidence_build_configurations` | generated (loop/helper); see the checker | mg_core_tests: `r6_evidence_build` |
| `governance.r6_evidence_build_record` | generated (loop/helper); see the checker | mg_core_tests: `r6_evidence_build` |
| `governance.r6_experiment_freeze` | tests/r6/operator/client/client.cmake:17 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/client/../scaffold/experiment_freeze.cmake` |
| `governance.r6_experiment_scaffold` | tests/r6/operator/client/client.cmake:16 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/client/../scaffold/experiment_scaffold.cmake` |
| `governance.r6_experiment_script_lint` | tests/r6/operator/client/client.cmake:18 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/client/../scaffold/experiment_lint.cmake` |
| `governance.r6_family_holm_once` | tests/r6/experiments.cmake:450 | mg_core_tests: `r6_family_holm_once` |
| `governance.r6_journal_atomic` | tests/r6/experiments.cmake:285 | mg_core_tests: `r6_journal_atomic` |
| `governance.r6_journal_kill_points` | tests/r6/experiments.cmake:315 | mg_core_tests: `r6_journal_kill_points` |
| `governance.r6_journal_kill_points_2` | generated (loop/helper); see the checker | mg_core_tests: `r6_journal_kill_points` |
| `governance.r6_journal_kill_points_3` | tests/r6/experiments.cmake:342 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_journal_kill_points` |
| `governance.r6_journal_kill_points_4` | generated (loop/helper); see the checker | mg_core_tests: `r6_journal_kill_points` |
| `governance.r6_journal_resume` | tests/r6/experiments.cmake:295 | mg_core_tests: `r6_journal_resume` |
| `governance.r6_journal_torn_record` | tests/r6/experiments.cmake:305 | mg_core_tests: `r6_journal_torn_record` |
| `governance.r6_lineage_chain` | tests/r6/experiments.cmake:388 | mg_core_tests: `r6_lineage_chain` |
| `governance.r6_lineage_check` | tests/r6/experiments.cmake:401 | mg_core_tests: `r6_lineage_check` |
| `governance.r6_lineage_prov_schema` | tests/r6/experiments.cmake:414 | mg_core_tests: `r6_lineage_prov_schema` |
| `governance.r6_mtmm_stats` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_construct_stats.py` |
| `governance.r6_multiplicity_claim_families` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_multiplicity.py` |
| `governance.r6_multiplicity_registry` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_multiplicity.py` |
| `governance.r6_multiplicity_unregistered_refused` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_multiplicity.py` |
| `governance.r6_multiverse` | tests/governance/CMakeLists.txt:284 | python: `tests/r6/stats/test_multiverse.py` |
| `governance.r6_null_wording` | tests/governance/CMakeLists.txt:279 | python: `tests/r6/stats/test_null_wording.py` |
| `governance.r6_operator_clock` | tests/governance/CMakeLists.txt:447 | cmake: `tests/r6/operator/wrapper/wrapper_clock.cmake` |
| `governance.r6_operator_exit_codes` | tests/governance/CMakeLists.txt:435 | cmake: `tests/r6/operator/wrapper/exit_codes.cmake` |
| `governance.r6_operator_replay_detects` | tests/r6/operator/replay/replay.cmake:8 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/replay/replay_detects.cmake` |
| `governance.r6_operator_replay_identity` | tests/r6/operator/replay/replay.cmake:7 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/replay/replay_identity.cmake` |
| `governance.r6_operator_transcript_chain` | tests/r6/operator/transcript/transcript_chain.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/transcript/transcript_chain.cmake` |
| `governance.r6_operator_transcript_dirty` | tests/r6/operator/transcript/transcript_dirty.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/transcript/transcript_dirty.cmake` |
| `governance.r6_operator_transcript_redaction` | tests/r6/operator/transcript/transcript_redaction.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/transcript/transcript_redaction.cmake` |
| `governance.r6_operator_transcript_schema` | tests/r6/operator/transcript/transcript_schema.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/transcript/transcript_schema.cmake` |
| `governance.r6_operator_wrapper_schema` | tests/governance/CMakeLists.txt:438 | cmake: `tests/r6/operator/wrapper/wrapper_schema.cmake` |
| `governance.r6_operator_wrapper_table` | tests/governance/CMakeLists.txt:430 | cmake: `tests/r6/operator/wrapper/wrapper_table.cmake` |
| `governance.r6_paraphrase_set` | tests/governance/CMakeLists.txt:79 | python: `scripts/experiments/validity.py` |
| `governance.r6_paraphrase_targets` | tests/governance/CMakeLists.txt:81 | python: `scripts/experiments/validity.py` |
| `governance.r6_paraphrase_typology` | tests/governance/CMakeLists.txt:83 | python: `scripts/experiments/validity.py` |
| `governance.r6_pipeline_not_run` | generated (loop/helper); see the checker | mg_core_tests: `r6_pipeline` |
| `governance.r6_pipeline_order` | generated (loop/helper); see the checker | mg_core_tests: `r6_pipeline` |
| `governance.r6_pipeline_plan` | generated (loop/helper); see the checker | mg_core_tests: `r6_pipeline` |
| `governance.r6_pipeline_reuse` | generated (loop/helper); see the checker | mg_core_tests: `r6_pipeline` |
| `governance.r6_release_complete` | tests/r6/release/release.cmake:4 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_release` |
| `governance.r6_release_reuse` | tests/r6/release/release.cmake:4 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_release` |
| `governance.r6_release_verify` | tests/r6/release/release.cmake:4 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_release` |
| `governance.r6_reproduce_planted_difference` | tests/r6/experiments.cmake:518 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_reproduce` |
| `governance.r6_reproduce_rebuilds` | tests/r6/experiments.cmake:518 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_reproduce` |
| `governance.r6_reproduce_timing_tolerated` | tests/r6/experiments.cmake:519 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_reproduce` |
| `governance.r6_reproduce_wrong_build` | tests/r6/experiments.cmake:519 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_reproduce` |
| `governance.r6_runner` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_runner_bin_root` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_runner_method_gate` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_runner_null_report` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_runner_raw_p_only` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_runner_refuses_changed_hash` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_runner_refuses_unvalidated_method` | tests/governance/CMakeLists.txt:325 | python: `tests/r6/runner/test_unvalidated_method.py` |
| `governance.r6_runner_wrong_build` | generated (loop/helper); see the checker | mg_core_tests: `r6_runner_harness` |
| `governance.r6_selfcheck_planted` | tests/r6/experiments.cmake:263 | mg_core_tests: `r6_selfcheck_planted` |
| `governance.r6_selfcheck_postflight` | tests/r6/experiments.cmake:251 | mg_core_tests: `r6_selfcheck_postflight` |
| `governance.r6_selfcheck_preflight` | tests/r6/experiments.cmake:239 | mg_core_tests: `r6_selfcheck_preflight` |
| `governance.r6_stats_cluster_bootstrap_sim` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_validation.py` |
| `governance.r6_stats_effects` | tests/governance/CMakeLists.txt:271 | python: `tests/r6/stats/test_effects.py` |
| `governance.r6_stats_power` | tests/governance/CMakeLists.txt:264 | python: `tests/r6/stats/test_power.py` |
| `governance.r6_stats_reference_values` | generated (loop/helper); see the checker | python: `tests/r6/stats/test_validation.py` |
| `governance.r6_stats_tost` | tests/governance/CMakeLists.txt:276 | python: `tests/r6/stats/test_tost.py` |
| `governance.r6_tables_all_outcomes` | tests/r6/experiments.cmake:494 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_tables` |
| `governance.r6_tables_deterministic` | tests/r6/experiments.cmake:494 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_tables` |
| `governance.r6_tables_render` | tests/r6/experiments.cmake:494 (name first seen; generated in a loop or helper) | mg_core_tests: `r6_tables` |
| `governance.r7_corpus_single_reader` | tests/governance/CMakeLists.txt:622 | cmake: `tests/governance/r7/corpus_single_reader_test.cmake` |
| `governance.r7_stats_binding` | tests/governance/CMakeLists.txt:423 | cmake: `tests/r6/stats/r7/binding.cmake` |
| `governance.r7_stats_no_std_distributions` | tests/governance/CMakeLists.txt:228 | cmake: `tests/r6/stats/r7/no_std_distributions.cmake` |

### A.O Owner decision: process tooling (ledger, gate, slots) (37)


*process tooling (ledger, gate, slots): keep while the process exists; owner decision* (37)

| Test | Registered at | Runner and checker |
|---|---|---|
| `governance.baseline_integrity` | tests/ledger_cpp/CMakeLists.txt:96 | mg_ledger: `--root` |
| `governance.baseline_negative` | tests/ledger_cpp/CMakeLists.txt:103 | cmake: `tests/ledger_cpp/baseline_negative.cmake [MG_LEDGER]` |
| `governance.baseline_report` | tests/ledger_cpp/CMakeLists.txt:100 | mg_ledger: `--root` |
| `governance.build_token` | tests/governance/CMakeLists.txt:589 | cmake: `tests/governance/build_token_test.cmake` |
| `governance.ci_evidence` | tests/ledger_cpp/CMakeLists.txt:108 | cmake: `tests/ledger_cpp/ci_evidence.cmake [MG_LEDGER]` |
| `governance.gate_evidence` | tests/governance/CMakeLists.txt:26 (name first seen; generated in a loop or helper) | cmake: `cmake/GateEvidence.cmake` |
| `governance.gate_evidence_negative` | tests/repo_check/batches/r6-283.cmake:32 (name first seen; generated in a loop or helper) | cmake: `cmake/GateEvidence.cmake` |
| `governance.job_run` | tests/governance/CMakeLists.txt:664 | cmake: `tests/governance/job_run_test.cmake` |
| `governance.ledger_extend_negative` | tests/ledger_cpp/CMakeLists.txt:62 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.ledger_extend_round5_negative` | tests/ledger_cpp/CMakeLists.txt:65 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.ledger_extend_round6` | tests/ledger_cpp/CMakeLists.txt:68 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.ledger_validator` | tests/ledger_cpp/CMakeLists.txt:51 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.ledger_wording` | tests/ledger_cpp/CMakeLists.txt:55 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.owner_review` | tests/ledger_cpp/CMakeLists.txt:93 | mg_ledger: `--root` |
| `governance.r6_agent_slot_cmake` | tests/r6/agent_slot/slot_cmake_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/agent_slot/slot_cmake_test.cmake` |
| `governance.r6_agent_slot_refusals` | tests/r6/agent_slot/slot_refusals_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/agent_slot/slot_refusals_test.cmake` |
| `governance.r6_gate_redact_home` | tests/governance/CMakeLists.txt:542 | cmake: `tests/governance/r6/gate_workflow/redact_home_test.cmake` |
| `governance.r6_gate_workflow_manifest_equal` | tests/governance/CMakeLists.txt:530 | cmake: `tests/r6/gate_workflow/manifest_equal_test.cmake` |
| `governance.r6_gate_workflow_resume` | tests/governance/CMakeLists.txt:535 | cmake: `tests/r6/gate_workflow/resume_test.cmake` |
| `governance.r6_ledger_cpp_bind_diff` | tests/ledger_cpp/CMakeLists.txt:128 | cmake: `tests/ledger_cpp/bind_diff.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_bind_start_failure` | tests/ledger_cpp/CMakeLists.txt:142 | cmake: `tests/ledger_cpp/bind_start_failure.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_evidence_diff` | tests/ledger_cpp/CMakeLists.txt:116 | cmake: `tests/ledger_cpp/reports_diff.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_lint_diff` | tests/ledger_cpp/CMakeLists.txt:30 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_negative` | tests/ledger_cpp/CMakeLists.txt:14 | cmake: `tests/ledger_cpp/negative.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_record_diff` | tests/ledger_cpp/CMakeLists.txt:28 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_roundtrip` | tests/ledger_cpp/CMakeLists.txt:9 | cmake: `tests/ledger_cpp/roundtrip.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_set_diff` | tests/ledger_cpp/CMakeLists.txt:29 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.r6_ledger_cpp_validate_diff` | tests/ledger_cpp/CMakeLists.txt:27 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.r6_ledger_lint` | tests/governance/CMakeLists.txt:479 | cmake: `tests/r6/process/ledger_lint.cmake [MG_LEDGER]` |
| `governance.r6_ledger_repath` | tests/governance/CMakeLists.txt:493 | cmake: `tests/r6/process/repath.cmake [MG_LEDGER]` |
| `governance.r6_merge_order` | tests/governance/CMakeLists.txt:485 | cmake: `tests/r6/process/merge_order.cmake [MG_LEDGER]` |
| `governance.r6_mg_ledger_commands` | tests/ledger_cpp/CMakeLists.txt:39 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.r6_premerge_freshness` | tests/governance/CMakeLists.txt:474 | cmake: `tests/r6/process/premerge_freshness.cmake [MG_LEDGER]` |
| `governance.r6_spec_frozen_at_gate` | tests/governance/CMakeLists.txt:488 | cmake: `tests/r6/process/spec_frozen.cmake [MG_LEDGER]` |
| `governance.round2_audit` | tests/ledger_cpp/CMakeLists.txt:58 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.round6_amend_sequence` | tests/ledger_cpp/CMakeLists.txt:71 | cmake: `tests/ledger_cpp/ledger_cases.cmake [MG_LEDGER]` |
| `governance.round6_bootstrap` | tests/governance/CMakeLists.txt:50 | cmake: `tests/ledger_cpp/round_diff.cmake [MG_LEDGER]` |

### A.R Replace the critical part with a native/typed check, or move it to the F44 docs check; retire the rest (62)


*doc-dependent: replace the critical part with a typed/native check or move to the F44 docs check; retire the rest* (62)

| Test | Registered at | Runner and checker |
|---|---|---|
| `docs.check` | tests/repo_check/batches/r6-277.cmake:36 | repo_check: `docs-check` |
| `docs.check_negative` | tests/repo_check/batches/r6-277.cmake:42 | repo_check: `docs-check` |
| `docs.guide_ai_composer` | tests/repo_check/batches/r6-273.cmake:7 | repo_check: `guide-facts` |
| `docs.guide_audit_facts` | tests/repo_check/batches/r6-273.cmake:24 | repo_check: `guide-audit-facts` |
| `docs.guide_audit_facts_negative` | tests/repo_check/batches/r6-273.cmake:26 | repo_check: `guide-audit-facts` |
| `docs.guide_developer_architecture` | tests/repo_check/batches/r6-273.cmake:11 | repo_check: `guide-facts` |
| `docs.guide_facts_negative` | tests/repo_check/batches/r6-273.cmake:14 | repo_check: `guide-facts` |
| `docs.guide_privacy_security` | tests/repo_check/batches/r6-273.cmake:9 | repo_check: `guide-facts` |
| `docs.mgl_grammar_complete` | tests/repo_check/batches/r6-277.cmake:48 | repo_check: `mgl-grammar-doc` |
| `docs.mgl_grammar_complete_negative` | tests/repo_check/batches/r6-277.cmake:51 | repo_check: `mgl-grammar-doc` |
| `docs.online_offer_policy` | tests/repo_check/batches/r6-277.cmake:63 | repo_check: `online-offer-docs` |
| `docs.panel_reference` | tests/repo_check/batches/r6-279.cmake:4 | repo_check: `panel-reference` |
| `docs.panel_reference_negative` | tests/repo_check/batches/r6-279.cmake:6 | repo_check: `panel-reference` |
| `docs.r6_cli_cookbook_runs` | tests/cli/studio/docs/docs.cmake:18 | mg_core_tests: `r6_cli_docs_check` |
| `docs.r6_model_reference_pickup` | tests/mgl/CMakeLists.txt:150 | mg_core_tests: `r6_model_reference_pickup` |
| `docs.r6_operator_desktop_walkthrough` | tests/r6/operator/walkthrough/desktop_walkthrough.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/walkthrough/desktop_walkthrough.cmake` |
| `docs.r6_operator_guide_commands` | tests/r6/operator/guide/operator_guide.cmake:4 | cmake: `tests/r6/operator/guide/check_operator_guide.cmake` |
| `docs.r6_operator_walkthrough_no_settings` | tests/r6/operator/walkthrough/no_settings.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/walkthrough/no_settings.cmake` |
| `governance.accessibility_claims` | tests/repo_check/batches/r6-272.cmake:30 | repo_check: `accessibility-claims` |
| `governance.accessibility_claims_negative` | tests/repo_check/batches/r6-272.cmake:31 | repo_check: `accessibility-claims` |
| `governance.accessibility_review` | tests/repo_check/batches/r6-271.cmake:5 | repo_check: `accessibility-review` |
| `governance.accessibility_review_negative` | tests/repo_check/batches/r6-271.cmake:7 | repo_check: `accessibility-review` |
| `governance.active_scope` | tests/repo_check/batches/r6-260.cmake:3 | repo_check: `active-scope` |
| `governance.active_scope_negative` | tests/repo_check/batches/r6-260.cmake:4 | repo_check: `active-scope` |
| `governance.daw_ableton_reports` | tests/repo_check/batches/r6-280.cmake:29 | repo_check: `daw-ableton-reports` |
| `governance.daw_reaper_reports` | tests/repo_check/batches/r6-280.cmake:24 | repo_check: `daw-reaper-reports` |
| `governance.edit_paths` | tests/repo_check/batches/r6-260.cmake:6 | repo_check: `edit-paths` |
| `governance.edit_paths_negative` | tests/repo_check/batches/r6-260.cmake:7 | repo_check: `edit-paths` |
| `governance.evaluation_protocol` | tests/repo_check/batches/r6-275.cmake:20 | repo_check: `evaluation-protocol` |
| `governance.evaluation_protocol_negative` | tests/repo_check/batches/r6-275.cmake:22 | repo_check: `evaluation-protocol` |
| `governance.handoff` | tests/repo_check/batches/r6-275.cmake:4 | repo_check: `handoff` |
| `governance.handoff_negative` | tests/repo_check/batches/r6-275.cmake:5 | repo_check: `handoff` |
| `governance.ia_catalogue` | tests/repo_check/batches/r6-268.cmake:9 | repo_check: `ia-catalogue` |
| `governance.ia_catalogue_negative` | tests/repo_check/batches/r6-268.cmake:11 | repo_check: `ia-catalogue` |
| `governance.keyboard_journey` | tests/repo_check/batches/r6-270.cmake:15 | repo_check: `keyboard-journey` |
| `governance.keyboard_journey_negative` | tests/repo_check/batches/r6-270.cmake:16 | repo_check: `keyboard-journey` |
| `governance.owner_walkthrough` | tests/repo_check/batches/r6-271.cmake:11 | repo_check: `owner-walkthrough` |
| `governance.owner_walkthrough_negative` | tests/repo_check/batches/r6-271.cmake:13 | repo_check: `owner-walkthrough` |
| `governance.protocol` | tests/repo_check/batches/r6-278.cmake:34 | repo_check: `protocol` |
| `governance.protocol_negative` | tests/repo_check/batches/r6-278.cmake:36 | repo_check: `protocol` |
| `governance.r6_cli_docs` | tests/cli/studio/docs/docs.cmake:9 | mg_core_tests: `r6_cli_docs_check` |
| `governance.r6_mgl_grammar_diff` | tests/repo_check/batches/mg-727.cmake:5 | repo_check: `mgl-grammar-diff` |
| `governance.r6_model_ref_single_source` | tests/repo_check/batches/r6-284.cmake:34 | repo_check: `model-ref-single-source` |
| `governance.r6_operator_skills_commands` | tests/r6/operator/skills/skills_commands.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/skills/skills_commands.cmake` |
| `governance.r6_operator_skills_cover` | tests/r6/operator/skills/skills_cover.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/skills/skills_cover.cmake` |
| `governance.r6_operator_skills_lint` | tests/r6/operator/skills/skills_lint.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/r6/operator/skills/skills_lint.cmake` |
| `governance.r6_readme_status` | tests/repo_check/batches/mg-866-claims.cmake:7 | repo_check: `claims-docs` |
| `governance.r6_studio_catalog_docs` | tests/cli/studio/catalog/catalog.cmake:18 | mg_core_tests: `r6_studio_catalog_check` |
| `governance.r6_studio_cli_reference` | tests/cli/studio/catalog/catalog.cmake:21 | mg_core_tests: `r6_studio_catalog_check` |
| `governance.release_docs` | tests/repo_check/batches/r6-277.cmake:57 | repo_check: `release-docs` |
| `governance.release_docs_negative` | tests/repo_check/batches/r6-277.cmake:58 | repo_check: `release-docs` |
| `governance.release_readiness` | tests/repo_check/batches/r6-282.cmake:50 | repo_check: `release-readiness` |
| `governance.release_readiness_negative` | tests/repo_check/batches/r6-282.cmake:47 | repo_check: `release-readiness` |
| `governance.research_register` | tests/repo_check/batches/r6-278.cmake:8 | repo_check: `research-register` |
| `governance.screenshot_inventory` | tests/repo_check/batches/r6-271.cmake:23 | repo_check: `screenshot-inventory` |
| `governance.screenshot_inventory_selftest` | tests/repo_check/batches/r6-271.cmake:26 | repo_check: `screenshot-inventory` |
| `governance.source_register_duplicates` | tests/repo_check/batches/r6-278.cmake:12 | repo_check: `source-register` |
| `governance.source_register_negative` | tests/repo_check/batches/r6-278.cmake:17 | cmake: `tests/repo_check/r6-278/merge_driver.cmake` |
| `governance.threat_model` | tests/repo_check/batches/r6-272.cmake:40 | repo_check: `threat-model` |
| `governance.threat_model_negative` | tests/repo_check/batches/r6-272.cmake:41 | repo_check: `threat-model` |
| `governance.workspace_adr` | tests/repo_check/batches/r6-293.cmake:10 | repo_check: `workspace-adr` |
| `governance.workspace_adr_negative` | tests/repo_check/batches/r6-293.cmake:11 | repo_check: `workspace-adr` |

### A.X Retire after X06, with a recorded last verdict (64)


*old-round doc/text/path police* (32)

| Test | Registered at | Runner and checker |
|---|---|---|
| `docs.artwork` | tests/repo_check/batches/r6-260.cmake:9 | repo_check: `artwork` |
| `docs.audit_fields` | tests/repo_check/batches/r6-273.cmake:18 | repo_check: `audit-fields` |
| `docs.audit_fields_selftest` | tests/repo_check/batches/r6-273.cmake:19 | repo_check: `audit-fields` |
| `docs.prompt_kit_ab_mg625` | tests/repo_check/batches/r6-279.cmake:10 | repo_check: `prompt-kit-ab` |
| `docs.prompt_kit_ab_negative` | tests/repo_check/batches/r6-279.cmake:13 | repo_check: `prompt-kit-ab` |
| `docs.r6_engines_determinism_scope` | tests/repo_check/batches/mg-866-claims.cmake:13 | repo_check: `claims-docs` |
| `docs.r6_readme_loopback_wording` | tests/repo_check/batches/mg-866-claims.cmake:10 | repo_check: `claims-docs` |
| `docs.r6_spec215_soft_tempo` | tests/repo_check/batches/mg-866-claims.cmake:16 | repo_check: `claims-docs` |
| `docs.round3_guide_mg572` | tests/repo_check/r6-274/guides_driver.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/repo_check/r6-274/guides_driver.cmake` |
| `docs.round3_guide_mg573` | generated (loop/helper); see the checker | cmake: `tests/repo_check/r6-274/guides_driver.cmake` |
| `docs.round3_guide_mg574` | generated (loop/helper); see the checker | cmake: `tests/repo_check/r6-274/guides_driver.cmake` |
| `docs.round3_guides_negative` | tests/repo_check/batches/r6-274.cmake:59 | repo_check: `round3-guides` |
| `docs.round4_guide_mg604` | tests/governance/CMakeLists.txt:393 (name first seen; generated in a loop or helper) | cmake: `tests/repo_check/r6-274/guides_driver.cmake` |
| `docs.round4_research_mg583` | tests/repo_check/batches/r6-274.cmake:23 | repo_check: `round4-research` |
| `docs.round4_research_negative` | tests/repo_check/batches/r6-274.cmake:25 | repo_check: `round4-research` |
| `docs.round4_scripted_journeys` | tests/repo_check/batches/r6-279.cmake:26 | repo_check: `round4-journeys` |
| `docs.round4_scripted_journeys_negative` | tests/repo_check/batches/r6-279.cmake:28 | repo_check: `round4-journeys` |
| `docs.round5_handoff` | tests/repo_check/batches/r6-275.cmake:11 | repo_check: `round5-handoff` |
| `docs.round5_handoff_negative` | tests/repo_check/batches/r6-275.cmake:13 | repo_check: `round5-handoff` |
| `docs.round5_research_mg613` | tests/repo_check/batches/r6-274.cmake:30 | repo_check: `round5-research` |
| `docs.round5_research_negative` | tests/repo_check/batches/r6-274.cmake:32 | repo_check: `round5-research` |
| `docs.song_album_guide_mg640` | tests/round5_song_album_guide.cmake:12 | cmake: `tests/repo_check/r6-273/song_album_driver.cmake` |
| `docs.song_album_guide_negative` | tests/round5_song_album_guide.cmake:17 | cmake: `tests/repo_check/r6-273/song_album_driver.cmake` |
| `docs.songwriter_guide_ab_mg628` | tests/repo_check/batches/r6-279.cmake:18 | repo_check: `songwriter-guide-ab` |
| `docs.songwriter_guide_ab_negative` | tests/repo_check/batches/r6-279.cmake:21 | repo_check: `songwriter-guide-ab` |
| `governance.lab_bin_drop` | tests/repo_check/batches/r6-284.cmake:39 | cmake: `tests/repo_check/r6-284/lab_bin_driver.cmake` |
| `governance.r6_repo_check_batch_parity` | tests/repo_check/CMakeLists.txt:12 | repo_check: `batch-parity` |
| `governance.r6_retired_checks_recorded` | tests/repo_check/batches/r6-291.cmake:9 | repo_check: `retired-checks` |
| `governance.round4_accessibility_gate` | tests/repo_check/batches/r6-279.cmake:32 | repo_check: `round4-accessibility-gate` |
| `governance.round4_accessibility_gate_negative` | tests/repo_check/batches/r6-279.cmake:34 | repo_check: `round4-accessibility-gate` |
| `governance.round5_journey_record_hygiene` | tests/repo_check/batches/mg-866-runs.cmake:44 | repo_check: `journey-record-hygiene` |
| `governance.round6_migration` | tests/repo_check/batches/r6-291.cmake:41 | repo_check: `round6-migration` |

*R6 registered-experiment freeze and paper pipeline: retire after X06 closeout* (17)

| Test | Registered at | Runner and checker |
|---|---|---|
| `docs.r6_validity_summary` | tests/governance/CMakeLists.txt:256 | cmake: `tests/r6/paper/verdicts/validity_summary.cmake` |
| `governance.r6_boundary_engine_heldout` | tests/governance/CMakeLists.txt:679 | cmake: `tests/r6/boundary_melody/heldout_check.cmake` |
| `governance.r6_boundary_transition_heldout` | tests/governance/CMakeLists.txt:685 | cmake: `tests/r6/boundary_transitions/heldout_check.cmake` |
| `governance.r6_citations_cache_hashes` | tests/r6/paper/citations/citations.cmake:7 | python: `tests/r6/paper/citations/test_citations.py` |
| `governance.r6_citations_keys` | tests/r6/paper/citations/citations.cmake:8 | python: `tests/r6/paper/citations/test_citations.py` |
| `governance.r6_citations_recount` | tests/r6/paper/citations/citations.cmake:6 | python: `tests/r6/paper/citations/test_citations.py` |
| `governance.r6_citations_source_pins` | tests/r6/paper/citations/citations.cmake:17 | python: `tests/r6/paper/citations/test_citations.py` |
| `governance.r6_construct_levels_frozen` | tests/governance/CMakeLists.txt:691 | cmake: `tests/r6/metamorphic/levels/frozen_check.cmake` |
| `governance.r6_metric_validity_table` | tests/repo_check/batches/r6-280.cmake:6 | repo_check: `metric-validity-table` |
| `governance.r6_order_profiles_frozen` | tests/governance/CMakeLists.txt:697 | cmake: `tests/r6/album_arc/order_profiles_frozen.cmake` |
| `governance.r6_results_registry` | tests/governance/CMakeLists.txt:247 | cmake: `tests/r6/paper/verdicts/results_registry.cmake` |
| `governance.r6_seam_contract_frozen` | tests/governance/CMakeLists.txt:673 | cmake: `tests/r6/seams/seam_contract_frozen.cmake` |
| `governance.r6_style_band_sources` | tests/repo_check/batches/mg-866-claims.cmake:20 | repo_check: `style-band-sources` |
| `governance.r6_theory_definitions_frozen` | tests/governance/CMakeLists.txt:64 | python: `scripts/experiments/validity.py` |
| `governance.r6_theory_definitions_v2` | tests/governance/CMakeLists.txt:69 | python: `scripts/experiments/validity.py` |
| `governance.r6_theory_fixtures_manifest` | tests/governance/CMakeLists.txt:66 | python: `scripts/experiments/validity.py` |
| `governance.r6_validity_cards_cite_results` | tests/governance/CMakeLists.txt:708 | cmake: `tests/r6/paper/verdicts/validity_cards.cmake` |

*Round 7 migration police: retire with the Python it compares (Round 8 all C++), after proof* (15)

| Test | Registered at | Runner and checker |
|---|---|---|
| `docs.r7_track_b_runbook` | tests/governance/r7/track_b_runbook_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/track_b_runbook_test.cmake` |
| `governance.r6_no_python_tooling` | tests/repo_check/batches/r6-293.cmake:5 | repo_check: `no-python-tooling` |
| `governance.r6_no_python_tooling_selftest` | tests/repo_check/batches/r6-293.cmake:7 | repo_check: `no-python-tooling` |
| `governance.r7_build_record_parity` | tests/evidence/CMakeLists.txt:151 | cmake: `tests/evidence/build_record/build_record.cmake` |
| `governance.r7_equivalence_report` | tests/governance/r7/equivalence_report_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/equivalence_report_test.cmake` |
| `governance.r7_experiment_scripts` | tests/governance/r7/experiment_scripts_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/experiment_scripts_test.cmake` |
| `governance.r7_fixture_regeneration` | tests/r6/runner/r7_runner_checks.cmake:30 | cmake: `tests/r6/runner/fixture_regeneration.cmake` |
| `governance.r7_freeze_parity` | tests/evidence/CMakeLists.txt:72 | cmake: `tests/evidence/freeze/freeze.cmake` |
| `governance.r7_harness_mutation_driver` | tests/harness/harness.cmake:109 | cmake: `tests/governance/r7/harness_mutation_driver_test.cmake` |
| `governance.r7_linux_dev_only` | tests/governance/r7/linux_dev_only_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/linux_dev_only_test.cmake` |
| `governance.r7_no_duplicate_checks` | tests/governance/r7/no_duplicate_checks_test.cmake:1 (name first seen; generated in a loop or helper) | cmake: `tests/governance/r7/no_duplicate_checks_test.cmake` |
| `governance.r7_residual_python` | tests/r6/runner/r7_runner_checks.cmake:46 | cmake: `tests/r6/runner/residual_python.cmake` |
| `governance.r7_runner_parity` | tests/evidence/CMakeLists.txt:111 | cmake: `tests/evidence/runner/runner.cmake` |
| `governance.r7_skills_executables` | tests/r6/operator/skills/skills.cmake:23 | cmake: `tests/r6/operator/skills/skills_executables.cmake` |
| `governance.r7_thin_wrappers` | tests/governance/CMakeLists.txt:616 | cmake: `tests/governance/r7/thin_wrappers_test.cmake` |
