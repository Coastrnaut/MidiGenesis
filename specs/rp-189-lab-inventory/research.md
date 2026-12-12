# Research: dispositions and batch 1

- **Decision**: count readers by scanning every tracked text blob of each tree once for `docs/lab/...` paths plus
  resolved relative Markdown links. **Rationale**: one pass over about 29,000 files instead of one search per path.
  **Alternatives**: `git grep` per path (about 6,000 searches, too slow); counting bare file names (too many false
  hits).
- **Decision**: a file is "read through its folder" only when code names its own folder exactly, excluding the
  generic `docs/lab` and `docs/lab/paper`. **Rationale**: naming `docs/lab/paper` in one script would otherwise keep
  the whole paper archive. **Alternatives**: any ancestor folder (kept 100 archive files with no real reader).
- **Decision**: registration paths are the fixed list in `tools/ledger/repath.cpp`, its name words, and every
  `docs/lab/...` path named in tracked `frozen.json` files outside tests. **Rationale**: this is how the ledger tool
  computes the list. **Alternatives**: the fixed list only (misses paths named per revision).
- **Decision**: ledger `split.src` locators and `research/paper:` pointers do not block a deletion. **Rationale**:
  both name a commit or branch where the bytes remain.
- **Decision**: batch 1 is the top level of `research-review-audit/`. **Rationale**: largest set of unread dated
  notes; the subfolder `agents-1210b` alone exceeds 200 eligible files and is batch 2.
- **Decision**: living documents are a fixed list of 21 plus one new merge target (`design/orchestration.md`).
  **Rationale**: the owner's goal of fewer than 40 documents; engineering keeps its own share.
