# Quickstart: validate Evidence C05-R1

Prerequisites: the lead's "proceed"; `lit/C05.json` not being edited by another agent.

1. Parse check: `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/C05.json',encoding='utf-8'))"` exits 0.
2. Hash check: for each C05-R1 entry with `revision: 3`, `sha256sum docs/pdf/<cache_file>` equals `cache_sha256`.
3. Merge fields: each such entry has `merged_from` in {`scout-hci`, `scout-contra`}.
4. Screening: `grep C05-R1 docs/lab/paper/evidence/literature/screening-C05.csv` shows one row each for CSyMR, Ferdowsi, ToolBeHonest.
5. Note: the C05-R1 `argument_note` has at most 4 sentences and names ToolBeHonest or a stronger contrary.
6. Directness: a link with `directness: "direct"` that is a music study exists, or `no_direct_search` has at least 6
   queries.
7. Contract: all items of [contracts/c05-r1-merge.md](contracts/c05-r1-merge.md) hold.

Expected outcome: C05-R1 at 4 links (3 counted + CSyMR unreviewed) if CSyMR verifies, otherwise 3 with the drop logged.
