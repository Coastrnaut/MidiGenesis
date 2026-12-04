# Quickstart: stored-critique subset (MG-672)

1. Check the committed manifest against a regeneration through the R6-220 loader:
   `python -I tests/r6/critique/stored/stored_subset.py check` → exit 0, `critique stored subset: equal`.
2. Run the named test: `cmake --preset windows-msvc` (configure only), then
   `ctest --preset windows-msvc-release -R "^(governance\.r6_critique_stored_corpus)"` → 1/1 passed.
3. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_critique_stored_corpus)"` →
   `Total Tests: 1`.
4. Read `n_items` in `tests/r6/critique/stored/manifest.json` (6 expected) and the `not_selected` reasons.
