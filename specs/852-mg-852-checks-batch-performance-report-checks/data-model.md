# Data model: Checks batch: performance report checks

Inputs are the JSON reports of the Round 3 studio benchmarks; this feature changes none of their schemas.

| Entity | Schema id | Checked by | Key rules (unchanged) |
|---|---|---|---|
| Studio baseline report | `mg.studio.baseline.v1` | `perf-baseline` | metadata strings, load 0..1 and loaded_host at 0.5, six journeys once each, reps >= 10 and Release for a baseline, 0 <= p50 <= p95 <= max, mean in 0..max, positive peak bytes, 64-hex output hash |
| Frame-budget report | `mg.frame.budget.v1` | `frame-budget` | targets [16.7, 33.0]; record: 3 runs, Release, all 3 cases x 3 gestures x 2 paths, >= 120 frames (notes1m >= 24); median and spread of run p95; meets_16_7/meets_33 agree with the median; overlay batches > 0 |
| Interaction-latency report | `mg.interaction.latency.v1`/`v2` | `interaction-latency` | target 100 ms; v2 store_ui_block row, debounce 0..2000, store_off_ui_thread; target_applies only on the four targeted rows; meets_100 agrees; effects_verified = samples x runs |
| Workspace-scale report | `mg.workspace.scale.v1` | `workspace-scale` | count formulas per size, pruning identical, versions verified, empty WAL after the fold, indexed plans without temp B-trees, memory_ratio_ok = ratio <= 1.25 |
| Memory-budget report | `mg.memory.budget.v1` | `memory-budget` | five kinds per case plus song160 render_audio; factor = measured/estimate (0.5..2 recorded, not song160); second-half slope; retained growth < a tenth of a copy per version; history caps; audio cache refusal |
| Startup/resume report | `mg.startup.resume.v1` | `startup-resume` | record: 5 runs, Release, 3 cases x 5 operations; nearest-rank p50/p95, max; no target or pass labels; failed rows name their error; phases for opens only, recovery after an unclean session |
| Gate manifest | (none) | `performance-gate` | reports, metrics (id, report, selector, unit, kind, baseline, target_ms, render_path), baseline host, blockers |
| Gate summary | `mg.performance.gate.v1` | `performance-gate check` | hosts complete, each manifest metric once, not-measured rows with reason only, target results equal the rule, regression flag equals the rule on same-host rows, regressions listed, blockers listed, complete = nothing missing, no personal path |
| Parity record | (repo_check parity) | `batch-parity` | per check: tests, replaced files, cases with old/new exit, defects, digest |

State transitions: `performance-gate run` reads a run folder and writes `gate.json` + `gate.md` (overwrites both, as the
script did); all other subcommands are read-only.
