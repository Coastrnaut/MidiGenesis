# Implementation Plan: evidence.py becomes a thin wrapper over mg_evidence (MG-964)

**Branch**: `feat/mg-960-965-equivalence-removal` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

evidence.py (4,183 lines) keeps argument parsing for every subcommand form except `cli-reference`, a verb table and a
forwarding call; every verb runs the mg_evidence command its porting feature added (MG-908, MG-910..912, MG-915,
MG-916, MG-950, MG-953..955), without `--json`, so stdout is evidence.py's own document bytes. `cli-reference` exits 2
naming the catalog generator target (MG-916). Removal starts only after equivalence-report.md is `complete` with its
path-map commit (MG-962). New test `research.r7_evidence_slim` (cmake -P driver); `governance.r6_journal_resume`,
`governance.r6_bundle_canonical` and the pipeline, paper, release and evidence tests pass unchanged.

## Technical Context

**Language/Version**: Python 3.12 (`python -I`) for the slim file; CMake 3.28 script mode for the driver.
**Primary Dependencies**: mg_evidence `registry`, `selfcheck` (MG-908), `bundle`, `lineage` (MG-910), `claims`, `tables`
(MG-911), `results`, `cards` (MG-912), `result check` wording lint (MG-915), `build` and the catalog page target
(MG-916), `run-all` (MG-950), `cleanroom` (MG-953), `reproduce` (MG-954), `release` (MG-955); `mg_evidence equiv` (MG-907);
MG-961's `governance.r7_thin_wrappers`; MG-962's report.
**Storage**: none new; run folders, journals and bundles keep the MG-950/910 layout.
**Testing**: `research.r7_evidence_slim` (new), `governance.r6_journal_resume`, `governance.r6_bundle_canonical`,
`governance.r6_cli_reference_*` (re-pointed at the generator), tests/r6/pipeline/**, tests/r6/paper/**,
tests/r6/release/**, tests/evidence/**.
**Target Platform**: Windows x64 (record); Linux x64 dev.
**Project Type**: Python wrapper slimming plus a research test.
**Performance Goals**: dev `run-all --dry-run` at most 2x old wall time (SC-006, floor 60 s).
**Constraints**: registration files byte-identical (FR-014); no `--bin-root`, registered inputs, holdout or out/ in tests;
no tag, upload or release; no network.
**Scale/Scope**: about 170 functions leave evidence.py; 11 importer files to dispose of.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: no new build target |
| II Offline, deterministic | pass: no network; dev dry runs and planted inputs |
| III Modular, safe integrations | pass: mg_evidence Qt-free; secret-like refusal stays in mg_evidence (MG-908) |
| IV Verified MIDI correctness | pass: bundles compared byte for byte |
| V Test-first, evidence | pass: planted failing case; OK line only on a full pass |
| VI Honest quality | pass: verbs without a command stay as named exemptions |
| VII Provenance, license | pass: registration and hash-pinned files untouched; release hold respected |

Post-design re-check: pass.

## Verb table (row O9; detail in contracts/evidence-forwarding.md)

| evidence.py form | mg_evidence command | owner |
|---|---|---|
| `check`, `registry --write` | `registry check`, `registry write` | MG-908 |
| `run-all ...`, `run-all --resume RUN` | `run-all ...` | MG-950 |
| `bundle RUN`, `verify BUNDLE` | `bundle write`, `bundle verify` | MG-910 |
| `selfcheck RUN --phase P` | `selfcheck` | MG-908 |
| `wording PATHS` | `result check` wording lint | MG-915 |
| `results write|check|self-test|test` | `results write|check` (self-test forms: exemption if absent) | MG-912 |
| `validity ...` | `cards fold|check` (self-test: exemption if absent) | MG-912 |
| `lineage write|query|check` | `lineage write|query|check` | MG-910 |
| `claims ...` | `claims holm|table` | MG-911 |
| `tables ...`, `drift-check ...` | `tables render`, `tables drift` | MG-911 |
| `cleanroom ...` | `cleanroom` | MG-953 |
| `reproduce ...` | `reproduce` | MG-954 |
| `release assemble|check` | `release assemble|check` | MG-955 |
| `build-freeze`, `build-check` | `build freeze`, `build check` | MG-916 |
| `cli-reference ...` | removed: exit 2 naming the catalog page target | MG-916 |

## Condition 10 and condition 5

evidence.py reads no key (stdout passed through), so its own class table is empty. The equivalence log
docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md lists every old silent default of the removed code
(`.get(..., d)` and `(x or {})` sites, counted from the old revision) with the class and tools/evidence/<file>.cpp:line
of the C++ that now owns it, and the raise map: `Fail(code)` -> the same exit code and error text from mg_evidence;
`ValueError`/`json` decode -> exit 5 validation; `OSError` -> exit 3 io; anything else -> exit 1 (listed, not planted).

## 5.3 code-identity fields

Allowed: manifest `scripts_r6_sha256`, `driving_clean` (MG-907), runner-run.json `command` (MG-952), transcript header
`skills[].sha256` (MG-961). If the journal or bundle environment part records evidence.py's own hash or argv, that
field is declared in the path-map proposal before merge (environment root only; the content root must be identical).

## Importer dispositions (FR-010)

| importer | names | disposition |
|---|---|---|
| tests/evidence/registry/oracle.py | `generate`, `check`, `order`, `current_key`, `reuse_check`, `load_registry`, `dumps`, `Fail`, `REGISTRY`, `EXIT_USAGE` | load path switched to the `equiv export --old-rev` copy of evidence.py (oracle kept) |
| tests/r6/pipeline/orchestrator/test_pipeline_plan.py, test_pipeline_reuse.py | `dumps`, `generate`, `REGISTRY`, `REUSE_KEY` | converted to `mg_evidence registry` / `run-all --dry-run` outputs, or oracle export |
| tests/r6/pipeline/bundle/test_bundle_volatile_split.py | `VOLATILE_KEYS`, `ABS`, `ISO` | oracle export (constants) |
| tests/r6/paper/claims/test_family_holm_once.py | `family_table`, `stats` | converted to `mg_evidence claims` |
| tests/r6/paper/drift/test_drift.py | `drift_check`, `drift_fragments`, drift constants | converted to `mg_evidence tables drift` |
| tests/r6/release/test_release.py | `release_rows` | converted to `mg_evidence release check` |
| tests/r6/evidence_build/test_evidence_build_configurations.py | `config_record`, `absolute_paths`, `CONFIG_FIELDS`, `RECORD_FIELDS` | converted to `mg_evidence build check` |
| tests/r6/e26/test_e26.py | `bundle`, `Fail` | converted to `mg_evidence bundle write` |
| scripts/experiments/e26/analysis.py | `bundle`, `bundle_entries`, `compare_bundles`, `cleanroom_build`, `checkout_state`, `git`, constants | follows MG-948; if not migrated, names kept as exemptions and the file not edited |
| tests/r6/cli_reference/cli_reference.cmake | `evidence.py cli-reference` | re-pointed at the catalog page target; same test names `governance.r6_cli_reference_complete|deterministic` |
| tests/evidence/registry/registry.cmake, selfcheck.cmake, tests/r6/release/release.cmake, tests/r6/experiments.cmake | command lines | unchanged (forms kept) |

## Project Structure

```text
scripts/experiments/evidence.py                       # slimmed
tests/r6/evidence_slim/evidence_slim.cmake            # research.r7_evidence_slim driver
tests/r6/evidence_slim/cases.txt                      # id|argv|exit|error code or -
tests/r6/evidence_slim/old_rev.txt                    # pinned old revision for the export
tests/r6/evidence_slim/planted/                       # bundles, release folder, manuscript fragment, synthetic registry
tests/r6/experiments.cmake                            # registration
tests/r6/cli_reference/cli_reference.cmake            # re-pointed
tests/governance/r7/thin_wrappers_retained.txt        # exemptions
docs/lab/engineering/rounds/round7/equivalence/evidence-slim.md
```

**Structure Decision**: one driver with a case table, as in MG-963.

## Complexity Tracking

None.
