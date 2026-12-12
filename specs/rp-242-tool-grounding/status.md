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
- RP-342 (study): **pending**. Labelling done (research.md §D6); an independent second labeller and a replay remain.

## Each child against its acceptance line

- **RP-340**: the share of calling cells is given per folder (research.md §D1; rule 1). Analysis by offered arm (rule 2).
  Tool access is the only change (rule 3). Wrong-fact cells included (rule 9; study-design.md Part A). The loop-limit
  default is decided by a frozen paired rule (rule 5); the decision itself waits on owner question 2. **Met as rules.**
- **RP-341**: the seeded-fault harness with no-tools, supplied-facts and tool-call arms, scored against an answer key, is
  designed (study-design.md Part A) but not run (needs a cap, owner question 1). The comparison of real tool choice with
  mock coverage before a full-song claim is required (rule 11). **Not met; blocked on the owner.**
- **RP-342**: labelling done at 0 USD on recorded runs (research.md §D6; 334 cells in
  docs/lab/paper/findings/RP-242-trace-labels.tsv). Codes agree with the recorded causes in 303 of 303 checkable cells.
  Two label sets agree 24/24, but both are by one agent, so the independent two-labeller acceptance is **not met**.
  Replay from the causing step is not run (needs a binary). **Proposed status: pending.** Remaining: one independent
  labeller (another agent or a person) relabels the 24-cell sample from trace-codebook.md, plus a lead replay of 2-3
  causing steps.

## Last commit

RP-342 labelling added after the merge into research/paper; see the newest commit on research/rp-242 (local only,
not pushed).

## Independent second labeller (research lead, 2026-12-12 afternoon)

A separate agent got only trace-codebook.md and the 24 sample cells (folder, cell), with no labels, and read the raw
records in MidiGenesis-out. Its labels are in trace-labels-c-independent.tsv.
- Cause: 22 of 22 codable cells agree with the first labels, and both labellers marked the same 2 rc1-supp/RRX/P3-33-e2
  cells uncodable (the checkpoint has no answers; the records look like copies of P3-33).
- Causing step: 16 of 22 agree. All 6 differences are the C4 cells, where the only mgl_check came on the last allowed
  request at limit 2, so the causing request was never sent (first labeller: step 2; second: step 3, low confidence).
  This is a code-book gap: C4 needs a rule for the causing step when it lies past the limit.
- Two-labeller acceptance: met for categories (24 cells, 2 labellers, agreement reported). Replay from the causing step
  is still not done, because it needs a binary run, so RP-342 stays pending on the replay part.
