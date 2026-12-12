# Research resume note (2026-12-12 14:08 EST; aiming to use the whole 5-hour window, reset ~16:20 EST)

Resume each agent with SendMessage by id; do not start fresh ones. Each works only in its own worktree under
.claude/worktrees/ and commits locally after every step.

| Agent id | Task | Worktree | Branch |
|---|---|---|---|
| a9e2083b75695d3cd | XC-27: paths and rights, first pass | xc-27 | research/xc-27 |
| a10a62d8e4ac0ee25 | 12 literature-register items | xc-lit | research/xc-lit |

Research lead on each report: verify, merge into research/paper (not clb2/clb3), remove the worktree, queue ledger rows.

Waiting on the lead: closeout/records into main, then XC-12 and the XC-13 offline steps; gate for clean/research-b1 and
clean/research-c1. Then push 19623c931 as clean/research-b2, batch 3 after that (at most 2 open).
Validity review of the other supports: research/xc-valid, worktree xc-valid (id in ROSTER.md).
Ruling §184 withdraws §176 and the E04 part of §178: E04 does carry evidence (count six, no margin). Draft owner packet: xc28-owner-disposition-packet.md.
Added ~14:20 EST (ids in ROSTER.md): research/xc-counts (RP-686, 688, 764), research/xc-wording (patch list only, applied
after xc-ms merges) and research/xc-litlint (register lint). The RP-031 report is rp031-report-v2.md (rulings §180).
Batch 3 is finished on local branch research/clean-b3 (clb3), stacked on b2; push it as clean/research-b3 after b2 merges.
Merged at c1d76e98c: xc-ms, xc-disc, xc-13, xc-ref, xc-15. Running since ~14:25 EST (ids in ROSTER.md): xc-ms2 (apply rulings
§181-§183), xc-trunc (role truncation), xc-review (non-writer review), xc-valid, xc-27, xc-lit, xc-counts, xc-wording, xc-litlint.

**State ~14:55 EST:** XC-12 part a verified (count 6 of 6, rulings §188). Linux reproduction goes first (deviation 70); scope fixed: A-L2 36 entries, A-L3 35. Owner direction ~14:30 EST: engineering builds 1,000 features with no gates or tests; records go to one pushed integration branch, and pins there are valid under §188's conditions. Second referee accepted (§189). Open: XC-13 outputs, command file freeze, then the XC-28 packet (three questions).
