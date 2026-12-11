# Status: RP-225 research Python readability

2026-12-10 (EST), research agent. Census at commit `b5f1fae94b6c4283dff5e3dc050940b4e373281a` (research/paper).
New files only; no script or doc edited; not committed.

Outputs in `docs/lab/research-review-audit/rp-225/`: `census.tsv` (110 rows), `checklist.md` (10 checks), `README.md`
(counts, findings and planned edits for the 15 eligible scripts, blockers, method in words).

Quickstart results:
1. Tracked `.py` under docs/lab (holdout excluded): 110 files, 31,345 lines = census rows and line sum. Pass.
2. Every row has eligibility; every not-eligible row has a reason (port-list 57, hash-pinned 22, engineering-owned
   16). Pass.
3. All 15 eligible rows have findings and a planned change in README.md (7 leave as is, 8 planned edits). Pass.
4. `checklist.md` has the FR-004 checks (header, plain names, 50-line functions, under 15 decisions, no clever
   one-liners, explained regex, standard library, `python -I`, same output). Pass.
5. `git status --short`: only new folders (this feature's two, plus other features' new folders). Pass.

Finding for the research lead: RP-189 retires every research script after X06 and Round 8 ports or retires 57 of 110,
so RP-225's edit yield before X06 is 8 scripts (b56, b95, b104), all used by running studies.

Blocked: T008 (edits: this run's no-edit rule, then the T6 hash checks for b56, the O/RR/T1b lanes for b95, the final
coverage index for b104); T009 (engineering's Round 8 census R8F35, no MG id yet).
