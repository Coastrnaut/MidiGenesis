# Quickstart: commonness-weighted overlap

1. `ctest --preset agent-ninja-release -R "^core\.screen_weighted$"` - scale-run quote weighted < unweighted,
   distinctive quote weighted > unweighted, no corpus: field absent with reason.
2. `ctest --preset agent-ninja-release -R "^cli\.screen_weighted$"` - manifest with `background`: identical reruns,
   `weighting.status` weighted, every match has `weighted_overlap`; bad background provenance exits 5.
3. MG-669 tests still pass (golden adds the `weighting` absent block).
