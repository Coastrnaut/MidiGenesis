# Quickstart: validate Evidence C05-R2

Prerequisites: the lead's "proceed".

1. `lit/C05.json` parses.
2. C05-R2 links: 3 entries (or 2 with the shortfall in `note`); Diff-XYZ, if present, has `merged_from: "scout-llm"`,
   `revision: 3`, and `sha256sum docs/pdf/arxiv-2510.12487.pdf` equals its `cache_sha256`.
3. C05-R2 contrary: exactly one Cheng et al. entry, with `arxiv` 2604.27296.
4. `no_direct_search` length >= 6, sources >= 2; matching lines exist in `search-log-C05.jsonl`.
5. Screening rows for both candidates (claim_reason C05-R2).
6. Note: at most 4 sentences, names Cheng et al.
7. All items of [contracts/c05-r2-merge.md](contracts/c05-r2-merge.md) hold.
