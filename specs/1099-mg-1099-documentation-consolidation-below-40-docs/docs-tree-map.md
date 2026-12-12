# Documentation map: keep, merge or retire

The table is [docs-tree-map.tsv](docs-tree-map.tsv): 280 rows for 2,353 files. It is a proposal. Nothing was moved,
merged or deleted.

- Base: 6486ee3b9 plus the link repair of [amendment 003](amendments/003.md).
- Every file in `docs/` outside `docs/lab` has its own row (77). `docs/lab/engineering` has one row per file, or one
  row per folder where all files share a fate (171 rows, 2,047 files).
- Twelve rows cover other `docs/lab` folders that engineering's tools read or write. Research owns those folders, so
  those rows say "research to confirm". The other 20 rows are research files on the hold list.
- One protected path under the engineering protocol folder is left out on purpose. Its rule is "keep untouched".

## Result

| Area | Keep | Hold | Merge | Retire after X06 |
|---|---:|---:|---:|---:|
| `docs/` outside `docs/lab`, files | 59 | 0 | 18 | 0 |
| `docs/lab/engineering`, files | 1,489 | 173 | 17 | 368 |
| Other `docs/lab` rows, files | 159 | 20 | 38 | 12 |

Merge targets are the volumes MG-1100 names in its FR-003, such as `docs/reference.md`. They do not exist yet.

"Keep" does not always mean "stays in `docs/`". Most keep rows are machine data. The reason column says where such a
file belongs, and MG-1112 or MG-1113 moves it. These rows do not shrink the count of documents by themselves.

## Hold list: for MG-1125 and for every other move

A row with the proposal "keep in place until the Windows, Linux and macOS reproduction runs are reviewed" may not be
deleted, merged or moved. Moving breaks the reproduction commands. X06 sign-off alone does not release it. Source: the
14:20 EST entry of 2026-12-12 in `docs/lab/research-review-audit/x06-research-closeout-checklist.md` on
`research/paper`, and the lead's pattern file made from it. There are 28 rows with 193 files.

Two points need the lead:

1. **The MG-1112 branch touches two held files.** On `feat/mg-1112-1122-docs-moves` (ce35fd37b, commit 2b002834e),
   `evidence-release/cli.md` moves to `tests/resources/generated/` and `evidence-release/citation-integrity.md` is
   deleted. Both must stay where they are, so that branch needs a change before it merges.
2. **The pattern misses one file that the checklist names:** `docs/lab/paper/v2/rp031-report-v2.md`. This map holds it
   anyway.

`rounds/round7/track-b-runbook.md` (the Linux reproduction) is not on the list. It is a keep row for another reason.

## How readers were found

`git grep` listed every `docs/...` path written in a tracked file, without holdout paths and without this feature's
own folder. Columns:

| Column | Meaning |
|---|---|
| `code_readers` | files in `src`, `include`, `tools`, `tests`, `cmake`, `scripts`, `.github` or the root CMake files that write this path (for a folder: the folder or a file in it); the count, then up to three names |
| `folder_readers` | code files that write a parent folder, so they may scan this file |
| `in_ledger`, `in_claude_md` | the path is written in `.autonomy/ledger.json` or in CLAUDE.md |
| `doc_readers`, `spec_readers` | number of other documents and spec files that write the path |
| `record1_rule` | the rule of count record 1, with file counts for a folder; `new` means added after it |
| `pending_move` | where `feat/mg-1112-1122-docs-moves` already moves the file |

Limits: naming a path is not proof of reading it, and some readers are planted test inputs or comments. A path that
code builds from parts is not found by this search. Known cases are `tests/tools/compare_tool.cpp`, `catalog_tool.cpp`
and `lab_tool.cpp` in the same folder, and `tests/r6/e58/test_e58.cpp`. Relative links between documents are not
counted either. So each MG-1125 wave repeats the reader search for its own paths.

## Before a row is applied

1. It is not on the hold list, or the review of the reproduction runs is recorded.
2. X06 is closed, and the owner approved the path.
3. Its code readers are moved, and the check of each reader passes.
4. A file with `in_ledger` "yes" also needs the owner amendment of count record section 11 (a).
5. For a merge, the target volume exists and holds the content.
