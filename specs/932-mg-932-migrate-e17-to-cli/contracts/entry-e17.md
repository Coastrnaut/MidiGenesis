# Contract: `mg_evidence entry` for E17 (MG-932)

Shared shape: MG-930 contracts/entry-e02.md; step mode: MG-931 contracts/entry-e06.md.

| command | arguments | output |
|---|---|---|
| `entry describe` | `--entry E17` | constants: SEEDS, MODES, HITS, PAIRS, VARIANT_DIR, VARIANT_SET_SHA256, MDE 0.55, ALPHA 0.05, MARGIN 0.05, DEFINABILITY_SHIFT 0.10, GLOBAL_OPTIONS, SNAPSHOT_PARAMS, ANALYZE_PARAMS, SECONDARIES, CATALOG, BY_CONSTRUCTION, NO_MG766_CHECK; methods wilcoxon_signed_rank_exact, sign_test, hodges_lehmann, percentile_bootstrap, tost_paired, holm (input) |
| `entry step` | `--entry E17 --step record --run DIR --unit UNIT` | realisation record |
| `entry analyze` | `--entry E17 --run DIR [--test-overrides FILE]` | result |

Refusal and exit codes as MG-930. Result refusal reasons (not_estimable): no_binaries, seeds_differ,
studio_route_missing, m4a_assertion_missing, notes_sha256_mismatch, sep1_missing.

## Keys read (condition 9)
`--help`: `result.commands[].id`, `params_schema.properties` (snapshot engine_mode enum); snapshot: `realisation.seed|
humanize|groove|notes_sha256|source`, `output.overlap_rewrites`; analyze: `seams.boundaries[].index|section_after|
cadence_subtype|tick|values`, `seams.scored_notes.notes_sha256|tracks[].identity_sha256|name|notes_sha256`,
`seams.cadence_scope`, `seams.cadence_voice_separation`, `seams.voice_separation`, `seams.cadence_scope_flags`,
`metrics.*.normalised`, `transition_counts`, `warnings`, `realisation.*`.
