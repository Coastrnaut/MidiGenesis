# Quickstart: check MG-1189

1. Build Release through the build token (agent-ninja-release preset); the build has no new warnings.
2. Compare `evidence/ctest-before.txt` and `evidence/ctest-after.txt` (test-name lines, sorted): identical.
3. Run the targeted tests: `core.`, `cli.` and `^(governance|docs)\.`, which include the golden, frozen-output,
   old-project load and `governance.qt_free_core` tests; all pass with no expected file changed.
4. `mg_repo_check round-wording --summary`: the `include` and `src` rows equal the counts of
   `evidence/kept-lines.tsv` for the area plus lines outside the area; `governance.no_round_wording` passes.
5. `git diff --stat` of the change lists only comment edits in the area plus the two history-words files.
