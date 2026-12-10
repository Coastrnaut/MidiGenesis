# Data model: MG-1029

## Move map (evidence/move-map.tsv): `old	new	folder	blocker`

| folder | files (from `src/analysis/` or `src/ai/`) |
|---|---|
| analysis/album | album_duplicates.cpp, album_motif_map.cpp, album_relations.cpp, album_sequence.cpp |
| analysis/stats | experiment_stats_adjust.cpp, experiment_stats_association.cpp, experiment_stats_base.cpp, experiment_stats_int.cpp, experiment_stats_multiverse.cpp, experiment_stats_paired.cpp, experiment_stats_power.cpp, experiment_stats_proportion.cpp, experiment_stats_validate.cpp, paired_stats.cpp |
| analysis/listening | blind_listening.cpp, human_study.cpp, listening.cpp, preference.cpp, preference_loop.cpp |
| analysis/adherence | structure_adherence.cpp; brief_adherence.cpp -> brief_parse.cpp, adherence_instrument.cpp, attribute_verdicts.cpp (step 7) |
| ai/provider | claude_connect.cpp, connection_status.cpp, failover_policy.cpp, fault_injection_provider.cpp, local_server_log.cpp, model_parameters.cpp, online_offer.cpp, provider.cpp, provider_profile.cpp, resilience.cpp, response_isolation.cpp, stream.cpp, structured.cpp, toolloop.cpp |
| ai/consent | audit.cpp, consent_policy.cpp, context_scope.cpp, privacy.cpp, privacy_summary.cpp |
| ai/keys | budget.cpp, key_ring.cpp, keyfile.cpp |

A file in this map that the implement-time search (research R4) finds named by a blocker stays in place; its row
gets the blocker and the naming record. Validation: every old path exists at base, every new path at head, no file
moves twice, no public header moves.

## Blocker list (evidence/blockers.tsv): `path	kind	record`

kind: `frozen` (hash, freeze, deviation, pin or seal record), `registration` (ledger registration path),
`product-text` (a product string literal names the path), `checked-doc` (a reference guide under
`docs/lab/reference/guides/` whose paths a guide-facts CTest checks; research-owned, pinned).

## Edge table (tests/governance/r8/module-edges.tsv): `from	to	files	note`

One row per subsystem pair with at least one direct include, measured at base; `files` is the count of including
files; note `cycle` on both rows of a cycle. Header lines start with `#` (MG-1029, base commit).

## Allow list (tests/governance/r8/source-paths-allow.tsv): `file	reference	reason`

Rows only for planted or deliberately missing paths in self-tests; each reason names the test case.

## Path reference (evidence/consumers.tsv): `file	line	reference	kind	action`

kind: consumer, glob, folder-scan, planted, history, product-text; action: updated, allowed, untouched, blocker.
