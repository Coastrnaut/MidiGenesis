# Status: RP-242 (superseded by RP-340, RP-341, RP-342)

Date: 2026-12-12 (EST). Doc-only. No build, test, product binary, paid call or holdout read.

## Outcome counts (40 rows, docs/lab/paper/findings/RP-242-outcomes.tsv)

| Outcome | Rows |
|---|---|
| closed | 32 |
| reopened | 2 (rows 6, 9: ai-composer.md:254-258 reports only the reduced MG-375 run) |
| owner | 6 (4 distinct questions) |
| proposed | 0 |

By child: RP-340 rows 1-6, 9, 12-14 (closed 7, reopened 2, owner 1); RP-341 rows 7, 10, 11, 17-31 (closed 14, owner 4);
RP-342 rows 8, 15, 16 (closed 3); dropped by the split rows 32-40 (closed 8, owner 1).

## Proposed asks

None new. The overstated comment at src/orchestration/role_tools.cpp:3-4 is already ledgered as MG-2220. The final
tools-withheld turn is MG-1101. The GEN/RDR split is MG-1145..1147.

## Owner questions

1. RQ05 (rows 7, 10, 11): will the owner set a cap for the tool-grounded diagnosis study (no tools / supplied facts /
   tool calls, with wrong-fact cells, on the MG-681 seeded-fault set), and how much?
2. Loop default (row 2): once T1b's registered verdict is published, should the product tool-loop default change from 6,
   and to what value?
3. Claude Desktop (row 23): will the owner run and record one Desktop MCP session by docs/lab/reference/mcp/end-to-end.md:61-67?
4. Tools study (row 39): does the owner adopt design v4 (b87) as the 400 USD tools study protocol?

## Rules file

docs/lab/paper/rules/RP-242-tool-grounding.md: 18 rules, 12 checklist items, prompt guidance; 5.3 KB.

## Proposed child statuses (the coordinator records them)

- RP-340 (rule): **done**. The rules file meets the acceptance as rules (rules 1-5, 9); tool-call shares are in
  research.md §D1. Open item: the default decision (owner question 2).
- RP-341 (study): **pending, blocked on owner**. Design is in study-design.md Part A; the run needs a cap (owner question 1).
- RP-342 (study): **pending**. Design is in study-design.md Part B; the coding study is 0 USD research work not yet done.

## Last commit

See `git log -1 -- specs/rp-242-tool-grounding/status.md` on research/rp-242.
