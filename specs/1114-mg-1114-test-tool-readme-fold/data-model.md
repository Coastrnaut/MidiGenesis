# Data model: MG-1114

- **Fold table** `fold-table.tsv` (tab-separated, LF). Header lines: `# base <sha>`, `# volume <manual path>`,
  `# removed no|yes`, `# approval <owner words, session, EST time>` (required when `removed yes`).
  Columns: `source_path`, `commit` (40 hex), `anchor` (section anchor in the volume), `rewrites` (`;`-separated
  `old->new` link or heading rewrites, may be empty), `kind` (`prose` | `test-input` | `notice-kept`).
  Rules: every prose source has exactly one row; `test-input` and `notice-kept` rows are not folded and not removed.
