# Reconciliation: Codex wave 017 lines 46-57 (literature red-team and review dossiers)

Source: `origin/review/discovery:docs/lab/engineering/idea-inventory/reader-receipts/codex-wave-017.tsv`, header and lines 46-57 only. Claude side: `merged/ideas.tsv` (column 3 source, column 7 evidence) and `merged/coverage.tsv`. Rows: `reconcile-wave017.tsv` (67 findings by meaning).

All 12 paths are sealed on our side (coverage read_in_full yes, parts w4-s18 and w4-s19), so no row is `not-sealed-claude`. Codex blob ids equal `git hash-object` of our files. Codex reads the four review files as 1-609 and we record 608 lines: the files have no final newline, same bytes.

| status | count |
|---|---|
| agree | 42 |
| claude-only | 17 |
| codex-only | 8 |
| conflict | 0 |
| not-sealed-claude | 0 |

Per path (agree / claude-only / codex-only): redteam-C13 5/0/0, C14 3/0/0, C15 4/0/1, C16 4/1/0, C17 4/1/0, C18 4/1/0, C19 5/0/0, C20 5/0/0; review-C01-C02-C03-C17 2/5/1; review-C04-C05-C06-C11 2/4/3; review-C07-C08-C09-C20 3/1/1; review-C10-C12-C13-C14 1/4/2.

Notes:
- The eight redteam dossiers agree almost fully: each Codex interpretation maps to our per-reason rows (R-IDEA-21812..21839, 21900..21910). Codex adds challenge cases (duplicate exports, deliberate offbeats, byte vs audible divergence) recorded as notes, not new findings.
- The review files diverge more: our rows draw MidiGenesis design tests from the reviews (grammar-constrained MGL, Qwen greedy repeatability, cost per task, keyed resend, budget reservation), while Codex records evidence-quality points (inpainting retention unmeasured, SWE-agent rates are code benchmarks, collateral edits unmeasured, LMD tempo defaults, stopping vs partial section).
- Codex-only candidates for new Claude rows: planned vs heard harmony (C15 221-228), inpainting retention (C01 review 93-114), edit-alone vs edit-plus-linter citation (C04 review 164-194), collateral-edit measurement (294-314), failure attribution from logs (104-124), score vs performance reading (C07 review 144-164; covered by rereview row R-IDEA-21947), corpus metadata artefacts (C10 review 263-283), stopping vs partial section (223-233).
- No conflicts: where both sides anchor the same passage the readings agree. Closest case: C17 326-333, read by Codex as labels not proving reuse and by us (neighbouring R2 lines) as over-repetition. These are compatible.
- R-IDEA-23705 matches on the evidence column only (cites redteam-C18.json:324) and is counted claude-only. R-IDEA-40303 cites redteam-C15 only as a file that exists, not for its content, and is excluded.
