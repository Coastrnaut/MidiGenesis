# Quickstart: validate Evidence C05-R3

Prerequisites: the lead's "proceed".

1. `lit/C05.json` parses.
2. C05-R3 links: 4 entries (3 counted + Ferdowsi) or 3 with the drop logged; merged entry hash equals
   `sha256sum docs/pdf/arxiv-2306.09541.pdf`.
3. C05-R3 contrary includes EvalGen (`arxiv-2404.12272.pdf`) and tau-bench (`arxiv-2406.12045.pdf`), hashes matching.
4. Screening: 4 rows with claim_reason C05-R3; Cococo excluded with reason.
5. `no_direct_search` >= 6 queries, >= 2 sources.
6. Note: at most 4 sentences; names EvalGen; concedes tau-bench.
7. All items of [contracts/c05-r3-merge.md](contracts/c05-r3-merge.md) hold.
