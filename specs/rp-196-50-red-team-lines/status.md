# Status: RP-196 50 red-team lines

Date: 2026-12-10 (EST). Worktree research/paper at 2a602920b. Deliverable
`docs/lab/research-review-audit/rp196-redteam-50-lines.md` (new, uncommitted; the research lead commits).
Outcome-blind; no holdout path opened.

## Mapping (T002)
Scratchpad helper (not committed) scanned `[v6: id]` tags in v6.6 (0f22c0c34) for the 50 ids: 48 found under at least
one heading; n1, n2 have no design tag (their fixes are in b98). Unioned with v6 §24 (2cdff825d) sections.

## Recounts (quickstart)
1. Rows 1-50 = 50, ids unique; annex A1-A13 = 13.
2. Dispositions: ACCEPT 43, ACCEPT WITH AMENDMENT 3, COUNTER 2, unscored 2 (= b103 §3.1).
3. Sample section check: B1 tag under 1, 12, 14.1, 16, 21, 22 in v6.6; C-11 under 9, 23a (equal to v6 §24 for C-11).
4. PASS cells: 0 filled (author fills none).
5. Counts section: groups 13/12/10/6/6/2/1 = 50; severity 3/17/22/6/2 = 50; open blocker/major 3 + 17 + 13 = 33.

## Blocked
- T009 (fill PASS 50/50 and 13/13): needs named §25 reviewers (ST per owner L2, CU per L3, RT, EL, PM, Q9R, oracle
  reviewer), RP-190's final text, and the receipts of b105 part-1-v6-changes A, C, D. Not this agent's to do.
