# Quickstart: MG-965

Prerequisites: the deletion map's owners, MG-963 and MG-964 merged; MG-962 report complete; a Release build.

1. `ctest --preset agent-ninja-release -R "^(governance\.r7_experiment_scripts|governance\.r6_stats_parity)$"` -> pass.
2. `ctest ... -R "^governance\.r7_thin_wrappers$"` -> pass in enforce mode.
3. `ctest ... -R "^(research\.r7_equiv_|research\.r6_e)" -j 8` -> all pass.
4. `git diff <pre-removal rev> -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json scripts/experiments/evidence_registry.json scripts/experiments/stats.py scripts/experiments/theory_reference scripts/experiments/citations.py` -> empty; E48 `load_stored` corpus.py and stored_subset hashes, the prereg locks and the deviation-log registration rows unchanged (FR-011).

All builds and ctest runs go through cmake/build_token.cmake at below-normal priority.
