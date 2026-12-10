# Quickstart: MG-1112 validation (after implementation, on the change's commit)

Prerequisites: a configured Release build tree of the change (never the frozen bin-root or the freeze worktree).

1. Regenerate: `cmake -DBUILD_DIR=<dir> -P cmake/regen_generated.cmake`; metric cards by `mg_evidence` into the build tree.
2. Byte identity: for each `move-table.tsv` row, `git show <base>:<old_path> | sha256sum` equals the sha256 of the new
   file (expected: all equal except `self-path` rows).
3. Recount: CTest `governance.r8_generated_out_of_docs` -> 0 files, or the 2 ledger views listed as residual while
   amendment (b) is missing.
4. `ctest -R "^governance\.(owner_review|generated_staleness_labels|r8_docs_count_selftest|r8_generated_out_of_docs)$"`
   and `ctest -L generated-staleness` -> all pass.
5. Readers: `git grep -n -e <old_path>` over src, include, tools, tests, cmake, scripts, .github -> no hit per row.
