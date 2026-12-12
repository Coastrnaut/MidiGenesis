# Research resume note (2026-12-12 14:08 EST; aiming to use the whole 5-hour window, reset ~16:20 EST)

Resume each agent with SendMessage by id; do not start fresh ones. Each works only in its own worktree under
.claude/worktrees/ and commits locally after every step.

| Agent id | Task | Worktree | Branch |
|---|---|---|---|
| aabc144c13d00c6a7 | XC-20/22: manuscript slots, Table 11 | xc-ms | research/xc-ms |
| ac16c3ee72fbbbcf4 | XC-23/24: disclosure lines, candidate costs | xc-disc | research/xc-disc |
| a38329a2d51c12f3c | XC-15: independent Holm, TR 7.2 | xc-15 | research/xc-15 |
| a5495f7d51ba002cd | XC-13: RP-031 tables that need no offline run | xc-13 | research/xc-13 |
| a9e2083b75695d3cd | XC-27: paths and rights, first pass | xc-27 | research/xc-27 |
| a1b312d57e34ced88 | RP-290 page targets; RP-323 byte recovery | xc-ref | research/xc-ref |
| a10a62d8e4ac0ee25 | 12 literature-register items | xc-lit | research/xc-lit |
| see ROSTER.md | cleanup batch 3, trims | clb3 | research/clean-b3 |

Research lead on each report: verify, merge into research/paper (not clb2/clb3), remove the worktree, queue ledger rows.

Waiting on the lead: closeout/records into main, then XC-12 and the XC-13 offline steps; gate for clean/research-b1 and
clean/research-c1. Then push 19623c931 as clean/research-b2, batch 3 after that (at most 2 open).
Draft owner packet: xc28-owner-disposition-packet.md. Ruling §176's last sentence (other family members do not depend
on E04) is under test in XC-15 and may need a correction.
