# Quickstart: verify MG-3611

From a Release build (agent-ninja presets, through the build token):

1. `ctest --preset agent-ninja-release -R "^catalog\.(f04_census|f10_metadata_negative)$"` passes.
2. From a copy of mg_core_tests.exe outside any slot or gate tree:
   `mg_core_tests catalog_metadata_tool census-check <repo>` prints
   `census: 292 historical, 292 registered, added -, removed -, duplicates -, disabled -`,
   `census classes: profile 175, action 3, selector 11, other 103`,
   `census: 292 ids reconciled one-to-one, 0 duplicates`.
3. `mg_core_tests catalog_metadata_tool census-report <repo> <scratch>/census.tsv` prints `census report: 292 rows`;
   the status column holds only `registered` at the audit revision.
4. `mg_core_tests catalog_metadata_tool metadata-selftest` ends with `metadata selftest: all N checks passed`
   (includes duplicate historical ID, duplicate registration, missing registration, addition and disabled row).
