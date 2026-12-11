# Quickstart: validating MG-1170

1. `ctest --preset windows-msvc-release -R "^governance\.script_headers(_negative)?$"` passes.
2. Before/after each WP2-WP4 edit, run the entry's `research.r6_eNN` test on dev inputs; `steps.json` and result files
   are byte-identical.
3. `git grep -F "import smf" -- scripts` and `git grep -F "smf.py" -- scripts docs/cli` find nothing live after WP1.
4. The gate's existing tests pass; a gate dry run on a planted feature gives the same step list and logs.
