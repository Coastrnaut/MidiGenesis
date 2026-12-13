# Rules: tool grounding and tools-on versus tools-off work (RP-242; RP-340, RP-341, RP-342)

Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Applies to any study, report, feature claim or agent brief where a model is offered musical tools, injected facts or a
tool loop.

1. Report, beside every tools-arm result, the share of cells that called at least one tool and the calls per cell.
   Why: tools offered is not tools used; Claude made 0 calls at low effort and called in every medium-effort cell.
   From: RP-242 rows 1, 4, 38
2. Analyse by the arm a cell was offered, never only the cells that called a tool.
   Why: selecting on tool use mixes the arm with the model's choice to use it.
   From: RP-242 row 12; RP-340
3. Change only tool access between arms: same briefs, model, effort, repair budget and request budget.
   Why: in the recorded bench the arms also differed in iteration and repair budget, so contrasts stay descriptive.
   From: RP-242 rows 12, 21, 30
4. State the tool-loop limit in every run record and report how many cells stopped at it.
   Why: at a limit of 2, 1 of 227 Claude tools cells finished; the limit, not tool use, set the result.
   From: RP-242 rows 2, 34; RP-340
5. Change a tool-loop default only through a frozen paired rule (stops, acceptance lower bound, cost per accepted).
   Why: limits 6 and 12 gave different stop counts, and a default chosen after seeing results is not outcome-blind.
   From: RP-242 row 2
6. Report effort level and model with every tool-use figure, and compare identical briefs across effort first.
   Why: tool calls ranged from 0 to 520 with effort and settings alone.
   From: RP-242 rows 21, 30
7. Keep evaluators and judges out of the tools a model is offered in the arm they score.
   Why: a tools arm that holds the judge measures the judge, not tool grounding.
   From: RP-242 row 3
8. Prefer a song-level or share primary over an all-windows conjunction.
   Why: a conjunction sits at its floor or ceiling and hides differences (merged windows hit 140/140).
   From: RP-242 rows 3, 6, 9
9. Include wrong-fact cells and vary how much the answer must be derived from tool output.
   Why: models follow a music-analysis tool's stated conclusion even when it is wrong.
   From: RP-242 row 14; RP-341
10. Score diagnosis studies against a planted-fault answer key, counting unsupported diagnoses.
    Why: without a key, "the tool helped" cannot be told apart from a confident wrong answer.
    From: RP-242 rows 7, 10, 11
11. Before citing a full-song gain, compare real-run tool choice, validated operations and changed output with mock
    coverage.
    Why: mock exchanges test the protocol, not tool-selection quality.
    From: RP-242 rows 20, 29
12. When two studies are compared, align role, offered tool set, realised windows, accepted edit and outcome.
    Why: studies that differ in these fields cannot be read as one contrast.
    From: RP-242 row 31
13. Call plan acceptance a process outcome, never music quality.
    Why: "ok" means the plan compiled; no recorded tools line measured quality or listening.
    From: RP-242 rows 6, 19
14. Say why a cheaper tools arm is cheaper before calling tools cheap.
    Why: a loop-limit failure ends the cell early, so its cost is the cost of failing.
    From: RP-242 row 34
15. Keep a role's tool set fixed for the whole loop and refuse tools that were not offered.
    Why: a tool result must not widen what the model may call; the loop already enforces this.
    From: RP-242 rows 24, 35, 37
16. Code failures from tool traces by stage, role and cause with two labellers, report agreement, and name the replay
    step.
    Why: automated step attribution is weak, and no published study of musical tool traces was found.
    Our own record: 334 failed tool-loop cells are coded in `../findings/RP-242-trace-labels.tsv`. The codes agree with the
    recorded error in all 303 cells where that could be checked; 30 cells are uncodable. A second, independent coder
    labelled a sample of 24 cells: the cause agreed in 22 of 22 codable cells and the causing step in 16 of 22. All 6
    differences are one case that the code book leaves open: the only check was made on the last allowed request. No
    failed task was replayed from its causing step.
    From: RP-242 rows 8, 15, 16; RP-342
17. Do not state a tool benefit in code comments, guides or reports beyond what the record says.
    Why: a code comment and a guide overstate or omit MG-375's "measured only" result.
    From: RP-242 rows 6, 9; MG-2220
18. Make no claim about a client (for example Claude Desktop) until a session with it is observed and recorded.
    Why: a documented recipe is not evidence.
    From: RP-242 row 23

## Checklist items

- Does the spec require the share of cells calling at least one tool beside every tools-arm result?
- Is the analysis defined by offered arm (intent to treat)?
- Does the spec state that tool access is the only change between arms, with budgets matched?
- Are the tool-loop limit, effort and model stated, with a count of cells stopped at the limit?
- Is any default change tied to a frozen paired rule?
- Are judges and evaluators kept out of the scored arm's tools?
- Is the primary a share or song-level outcome rather than an all-windows conjunction?
- Are wrong-fact cells and derivation depth part of the design?
- Is a planted-fault answer key named for diagnosis outcomes?
- Is real tool choice compared with mock coverage before any full-song claim?
- Is plan acceptance labelled a process outcome, not quality?
- Are failure codes, two labellers, agreement and a replay step defined for trace studies?

## Prompt guidance

- In an agent brief for a tools study, name the arms, the loop limit, the effort and the budget, and ask the agent to
  report tool-call share per arm.
- Ask agents writing results to use "offered tools", never "used tools", unless the call counts are given.
