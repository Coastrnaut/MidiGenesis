# Status: RP-227 regex audit

2026-12-10 (EST), research agent. Commit `b5f1fae94b6c4283dff5e3dc050940b4e373281a` (research/paper). New files only;
no script or doc edited; not committed. No pattern text written.

Outputs in `docs/lab/research-review-audit/rp-227/`: `python-sites.tsv` (451 rows, 46 files), `doc-patterns.tsv`
(269 rows, 22 files), `README.md` (counts, replacement plan in words for the 16 research sites with planted inputs,
frozen-kept notes, hand-off by route, method in words).

Quickstart results:
1. Recount by the README method: 451 sites in 46 files (0 import-only) = table rows; 269 typed patterns = table rows. Pass.
2. One disposition and route per row. Pass.
3. All 16 "replace" sites have purpose, replacement and planted inputs in words; the 244 research doc lines are blocked
   on MG-1164 (prompts.md also on its code readers). Pass.
4. Hand-off counts: 121 + 109 + 256 engineering-routed rows (plus 169 port-list) match the tables. Pass.
5. No pattern text in the outputs (read by eye). Pass.
6. `git status --short`: only new folders. Pass.

Blocked: T008 (this run's no-edit rule; RP-225 blockers for b56 and b104), T009 (engineering MG-1164 named commands).
