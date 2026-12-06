# Quickstart: Statistics library validation (MG-721)

1. `python -I tests/r6/stats/stats_reference.py --write` (regenerates tests/r6/stats/reference/; no diff expected)
2. `python -I scripts/experiments/stats.py validate` (writes validated_methods.json; 20 lines `validated`)
3. Once, to refresh the simulation record: `python -I scripts/experiments/stats.py validate --simulate`
4. `ctest --preset windows-msvc-release -R "^(governance\.r6_stats_reference_values|governance\.r6_stats_cluster_bootstrap_sim|governance\.r6_runner_refuses_unvalidated_method)"`
