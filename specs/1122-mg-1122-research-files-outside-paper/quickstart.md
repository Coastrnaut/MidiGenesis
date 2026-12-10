# Quickstart: MG-1122 validation (own build tree, after the map's wording note)

1. `mg_repo_check research-map-readers --rows specs/1122-mg-1122-research-files-outside-paper/map-rows.tsv --table` -> reader-table.tsv with one or more rows per map row.
2. `ctest -R "^governance\.r8_research_map_readers$"` -> pass; planted reader case fails.
3. Each test named in reader-table.tsv -> pass with `before` equal to `after`.
4. `mg_ledger registration-unchanged` -> pass.
