# Data model: Preregistered experiment runner

## Entry
id (`E\d+`), text, sha256, index_sha256, frozen_sha256, title, weight (contrast|census|check|by_construction|
reanalysis), family (claim reason or null), moves (list), methods (list of R6-127 ids), fallback (id or descriptive),
support_rule (text), configurations (subset of release, core-release, fp-fast-probe), paper ({supported, null,
contrary} text), confirmatory (= weight contrast).

## Run manifest (manifest.json, schema midigenesis.r6.run_manifest.v1)
entry, entry_sha256, mode (registered|dry), mock, runner_version, scripts_r6_sha256, driving_commit, driving_clean,
evidence_source_commit, configurations {name: {preset, build_type, fp_mode, qt, compiler, engine_version, clis:
{name: {version_json, binary_sha256_informational}}}}, compiler, compiler_flags, engine_version, seeds,
fixture_set_sha256, fixture_manifest_sha256, weight, family, moves, methods, fallback, support_rule, method_gate
(checked|skipped), methods_refused, fallback_used, rules_sha256, rules_frozen, checks [{step, status, detail}],
started_utc, ended_utc, outcome, exit_code.
Reuse key: entry_sha256, evidence_source_commit, preset, compiler, seeds, fixture_set_sha256, driving_commit,
scripts_r6_sha256, runner_version.

## Attempt (attempts.jsonl)
`{"kind": "call", seq, program, config, args, exit, ok, error_code, envelope_sha256}` or
`{"kind": "exclusion", seq, unit, reason}` or `{"kind": "check", seq, step, status, detail}`.

## Result (result.json, schema midigenesis.r6.result.v1)
entry, entry_sha256, mode, outcome, reason, coverage, weight, family, moves, support_rule, primary {metric, estimate,
interval, interval_method, p_raw, test, sided, mde, mde_unit, n, support_predicate_raw}, secondaries, exclusions,
paper_consequence.
State: outcome is final once written in registered mode; a recorded result is never overwritten.

## Frozen file, validated methods, evidence build
See contracts/frozen-file.md, contracts/validated-methods.md, contracts/evidence-build.md.
