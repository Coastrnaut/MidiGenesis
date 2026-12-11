# Quickstart: check MG-1195

1. `evidence/move-table.tsv`: one row per file under the old `rounds/`; for each `move` row,
   `git rev-parse HEAD:<new_path>` equals the `blob` column.
2. `mg_ledger registration-unchanged --base <before>` passes; `validate`, `evidence` and `owner-review` captures equal.
3. Through the test token: `ctest -R "^(governance|docs)\.|^ledger_cpp\.|^evidence\.|^repo_check\."`; all pass,
   `governance.history_dangling_reader_planted` included.
4. `docs/lab/engineering/history/README.md` and `docs/lab/engineering/rounds/README.md` exist; the pointer README
   lists every `stay` row.
5. `git diff --stat <before>` shows no change under `specs/` or `.autonomy/`.
6. Every row of `docs/lab/history-words/engineering-history-map.tsv` has equal `sha256_before` and `sha256_after`,
   equal to `sha256sum <new_path>`; `governance.history_path_map` passes and its planted fixture test passes.
7. `git log --oneline <before>..HEAD` shows the map-aware reader commit before the move commit; no move-table `stay`
   row (registration, frozen-json, hash-pinned, run-of-record, paper-pin, pinned-shell) was moved.
