# Contract: lab-dispositions.tsv

- UTF-8, LF line ends, tab separated, one header line, then one row per research-owned path, sorted by path.
- Header exactly: `path	on_main	size	last_commit	code_readers	doc_readers	readers	disposition	reason	main_action`.
- `disposition` matches `keep-main|keep-research-only|archive-after-X06|ask-owner|merge-into:docs/...`.
- `main_action` matches `delete-from-main|trim|move|keep|none (not on main)`.
- A row with on_main `no` has main_action `none (not on main)`.
- No row's path contains the holdout folder name.
