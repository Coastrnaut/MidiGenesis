# Round 7 backlog (engineering, proposals only)

Status 2026-12-07: the owner started the Round 7 engineering items on 2026-12-06 (Linux support and moving experiment
logic into C++; [round7-plan.md](round7-plan.md), MG-898..MG-993, before the MG-769 freeze). The proposals below are
not in that scope and stay backlog until the owner schedules them.

Proposals stay backlog until the owner starts Round 7; none of them is in Round 6 scope. Source of the research
handoff: docs/lab/eng-support/opportunities.md (research/paper, 4dfaf356b; "Engineering handoff" holds the task briefs with finding, evidence,
proposed change, acceptance test and size).

## RP-177 top 8 (research handoff 2026-12-04)

| Rank | Id | Score | Direction | Code gap named by research |
|------|----|-------|-----------|----------------------------|
| 1 | OPP-01 | 3.00 | Minimal conflict sets for infeasible constraint requests (QuickXplain over engine constraints) | src/generators/melody_search.cpp:19, melody_tools.cpp:203 |
| 2 | OPP-02 | 2.85 | Harmony-relative abstract theme melody (DEGREES item realised by the MG-222 solver) | see opportunities.md |
| 3 | OPP-03 | 2.85 | Similarity-banded motif development plans across sections and album tracks | see opportunities.md |
| 4 | OPP-04 | 2.85 | Measure-then-claim contract for role results and critic diffs | result_ingestion.cpp:259 |
| 5 | OPP-05 | 2.85 | Held-out audit metrics withheld from optimising loops, with a gap report | see opportunities.md |
| 6 | OPP-06 | 2.65 | Phrase/section structure by minimum description length, scored against the plan | see opportunities.md |
| 7 | OPP-07 | 2.65 | Set-versus-set comparison that states its n and what it can detect | see opportunities.md |
| 8 | OPP-08 | 2.65 | Note-level authorship ledger, per track and section and in the export | see opportunities.md |

## Owner decisions needed

- OPP-24 verifier-gated local-first Qwen to Claude cascade: changes provider scope (no silent switch between providers
  is a standing rule), so it waits for an owner decision.

## Taken as Round 6 chores instead (not Round 7)

- Wizard Complexity/Creativity sliders have no effect (RP-177 D).
- Synthetic calibration held-out leak, set v2 (RP-177 C-06).
- Prompt-kit "recorded but not generated" keyword list out of date (RP-177 A).
- OPP-14 SMF export invents a key signature and 120 qpm tempo for songs that declare neither.

Broader Round 7 themes from research (docs/lab/eng-support/opportunities.md, research/paper, 4dfaf356b): OPP-15 (D-03) declared and measured
effect for every steering control, OPP-03 (A-06) planned motif development per occurrence.
