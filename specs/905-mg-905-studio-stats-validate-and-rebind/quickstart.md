# Quickstart: `studio stats validate` (MG-905)

1. Build through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.r7_stats_validate|governance\.r7_stats_binding|governance\.r6_stats_parity|governance\.r6_runner_refuses_unvalidated_method|governance\.r6_stats_reference_values)$"`
3. Re-bind (one commit): `midigenesis_studio_core studio stats validate --out scripts/experiments/validated_methods.json`
   from the repository root; `git diff` shows `function`/`command`/`oracle` per id and 20 deviation entries; status,
   cases and min_clusters unchanged.
4. Simulation: `midigenesis_studio_core studio stats validate --simulate --record-out <tmp>/coverage.json`; the file
   equals tests/r6/stats/cluster_bootstrap_coverage.json byte for byte.
