# Quickstart: MG-1123 validation (own build tree)

1. Before any fold: `ctest -R "^governance\.r8_locator_rows$"` -> self-test catches 2 planted rows; pass on an empty or base table.
2. Legal moves: `ctest -R "^governance\.r8_licence_texts$|^packaging\.licence_files$|^governance\.sbom|^governance\.distribution|musicxml_xsd_skip_reason"` -> pass.
3. Per wave: `ctest -R "^governance\.r8_(locator_rows|fold_readers)$"`, the pins-manifest and holdout-seal tests, `mg_ledger registration-unchanged` -> pass; a new count record on the wave commit.
