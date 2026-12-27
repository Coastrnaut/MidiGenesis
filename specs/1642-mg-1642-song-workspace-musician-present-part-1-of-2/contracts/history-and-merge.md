# Contract: change source, song label, merge bases, compare by id (core, read-only)

| Call | Result | Refusal |
|------|--------|---------|
| history search entry | `branch` + `mergedVia` (merge sequence, target branch) | as MG-387 |
| `songLabel` | "Original" or "Restored copy of backup <id>, made <time>" | store errors |
| `compareHistories(a, b)` | shared / only first / only second, by version id | `ws.compare.unrelated` |
| `mergeBaseReport(cur, inc)` | every candidate base, each with both sides' diffs | `ws.merge.unrelated`, unknown ref |
| `studio branch diff --from A --to B` | `from_hash`/`to_hash` of exactly A and B | unknown ref named; no fallback |

Nothing is written; no paths, prompts or credentials are reported; no network.
