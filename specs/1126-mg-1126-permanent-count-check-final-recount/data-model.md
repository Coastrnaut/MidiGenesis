# Data model: MG-1126

- **Rules file** `tools/repo_check/data/docs-count-rules.tsv`: `<pattern>\t<tool-config|data>\t<reason>`; non-empty reason; no pattern matching a whole top-level folder; prose-like data entries need a reader in reads.tsv.
- **Ratchet** `tools/repo_check/data/docs-count-max.txt`: one positive integer; must not exceed the previous record's total; 39 after the final recount.
- **Count record N**: commit (40 hex), rule version, rows (path, owner, class), total, headroom; record 1 never edited.
- **Record comparison output**: `ONLY-LIVE <path>` / `ONLY-RECORD <path>`; 0 lines means agreement.
