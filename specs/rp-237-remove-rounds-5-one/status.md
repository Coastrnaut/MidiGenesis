# Status: RP-237 history area

2026-12-10 (EST), research agent. Records from RP-189 (walk `23c675bff`) still tracked at `aae322e60`. Nothing moved;
not committed.

Outputs in `docs/lab/research-review-audit/rp-237/`: `move-table.tsv` (539 rows), `history-readme-draft.md`,
`README.md` (counts, method in words, 9-step move procedure, blockers).

Quickstart: (1) 539 rows = 539 records: pass; (2) 0 "stays" rows with a proposed path: pass; (3) 0 registration,
hash-pinned or manifest rows not "stays": pass; (4) README draft group counts (424 = 361+56+5+2; 3+51+5+49+1 = 109)
equal the table: pass; (5) only new folders in `git status`: pass.

Result: 424 can move, 6 blocked on engineering doc readers, 109 stay.
Blocked: T006 (no-move rule; RP-234; B26/B27), T007 (B26/B27).
