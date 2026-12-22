# MG-1122 resume note (slot 1, R7-G112)
Done: map-rows.tsv (557 rows from research's map d89c66ed8c), protected.sha256 (T002), check research-map-readers
(tools/repo_check/checks/research_map_readers.cpp) with batch tests/repo_check/batches/mg-1122.cmake.
Done also: reader-table.tsv (26 rows), residual_python.cmake repointed to tests/fixtures/lab/research-map; check prints 0 defects.
the reader to a tests/fixtures/lab/ copy; then ctest -R "^governance\.r8_research_map_readers".
