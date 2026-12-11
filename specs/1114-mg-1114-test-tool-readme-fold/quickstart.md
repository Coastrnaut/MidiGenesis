# Quickstart: MG-1114 validation

Fold stage (after the experiments end):
1. `ctest -R "^governance\.r8_readme_fold$"` -> pass (every prose source has a row; 0 readers).
2. Docs CI job (or the one local docs command): fold-provenance adapter -> every section matches its source after
   the listed rewrites.

Removal stage (after X06, owner wave approval in the table header, `# removed yes`):
3. `ctest -R "^governance\.(r8_readme_fold|r8_docs_count_selftest)$"` -> pass (0 prose sources left).
4. `mg_repo_check docs-count` on the removal commit -> total dropped by the number of prose rows.
