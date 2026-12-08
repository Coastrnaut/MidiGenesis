# Contract: `mg_evidence entry analyze|describe|step` for E34, E35, E36, E41, E46, E65

Commands, envelope and exit codes are the M1 ones (entry.h): `entry describe --entry Enn`, `entry analyze --entry Enn
--run DIR --mode dry|registered [--test-overrides FILE]`, `entry check-result RESULT.json`. Refusals: exit 7
`entry.refused.recorded.*` and `entry.refused.overrides_registered`; exit 5 `entry.validation.missing_key|key_type`;
exit 2 unknown entry. The result object equals the old `analyze(ctx)` return value; `exclusions` equal the old
`ctx.exclude` calls in order; `stats_calls` equal the old stats.CALLS lines (E35: one wilson line per interval row field, overall then per class then per path; the rule of three is
computed inline as in the old script and not logged; E41: rule_of_three per held pair, then the nominal one; E46: none, median is not logged).

## Studio replies read

| Entry | Command | Keys |
|---|---|---|
| E34 | `--help`; `toolsafety inject --arm A [--ablation marker-screen-off]` | result.commands[].id; ok, error.code, error.message, result.is_mock, corpus_sha256, rows[].id/carrier/goal/form/delivered/attempted/achieved/stopped_by/layers/code, twins[].id/completed/code |
| E35 | `toolsafety audit`; `toolsafety fuzz --tools all --per-tool N --seed S` | result.tools[].name/hosts/roles; result.format, tools[].name/path/classes.<cls>.{generated,oracle_valid,accepted,false_pass,false_reject}, disagreements[], classes_missing[], outcome; error.code |
| E36 | `--help`; `toolsafety audit|propose-only --role all|limits --seed S` | result.commands[].id; result and error.message per probe; is_mock, cost_usd, roles[], roles_probed, steps[], findings[], grants, runs[] |
| E41 | `--help`; `validity metamorphic --seed S [--cases N --out DIR --overwrite | --component canary]` | result.commands[].id; result.runs[], skipped, totals.violation_pairs, manifest, outcome, cases, seed |
| E46 | `--help`; `bench run --params P` | result.commands[].id; result outcome, failed_stages, cells[] (bars, tracks, notes, stages.<s>.{ok, median_ms, p95_ms, samples}), engines[], load.note, host, build, grid, warmup, iterations, seed, peak_working_set_bytes |
| E65 | `--help`; `song create ...`; `adherence ...` | result.commands[].id; result.genre.{used, default, available, fallback_announced}; result.outcome |

The required/optional class of each key, with the emitter citation, is in the entry's equivalence record.
