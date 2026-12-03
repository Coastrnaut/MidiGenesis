# Tasks: Argument node C04 (RP-121)

**Input**: specs/rp-121-c04-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/node-c04.md, quickstart.md)
**Prerequisites**: RP-050..RP-053 implemented (Phase B order); lead's "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/node/

## Phase 1: Setup
- [ ] T001 Create the directory argument-nodes/ (new) and the scratch subdir sk-c04/node/

## Phase 2: Foundational
- [ ] T002 Read the final lit/C04.json (revised_claim, R1-R4 revised_text and argument_note, counterargument, gaps) and list the C04 rows with counted=True in claim-evidence-matrix.csv into sk-c04/node/sources.txt
- [ ] T003 [P] Read counterarguments.md § C04 and experiments.md (§1 blocked arms, X1-X7 results, X4 scope) and note what bears on C04 in sk-c04/node/sources.txt
- [ ] T004 [P] Read the C05, C07, C12 and C13 claim texts (argument-map.md table, lit/C05.json, lit/C07.json, lit/C12.json, lit/C13.json revised_claim) to confirm or drop each proposed edge

## Phase 3: User Story 1 - Complete node for C04 (P1)
Goal: six-field block per contracts/node-c04.md, about 250 words or fewer, every statement traced.
Independent test: quickstart.md steps 1-3.
- [ ] T005 [US1] Write "Claim (final)" in argument-nodes/C04.md: 1-2 sentences distilled from revised_claim, a hypothesis requiring budget-matched single-agent baselines (research.md D1)
- [ ] T006 [US1] Write "Warrant" in "C04, because R1 ...; R2 ...; R3 ...; R4 ... Together ..." form from the final reason texts
- [ ] T007 [US1] Write "Qualifiers": text/code/robotics analogues, no budget-matched music test, R4 concurrent work and declared conflicts only, evidence counted only after re-review
- [ ] T008 [US1] Write "Strongest counterargument" = budget-matched single-agent parity (Tran and Kiela; CoComposer Table 2 in music) with a concession and the narrowing (research.md D2)
- [ ] T009 [US1] Write "Experiments": no X1-X7 run includes a language model; RQ04 (roles vs generalist) blocked; X4 single-process sequential scope as a limit on R4 (research.md D3); no provider observations
- [ ] T010 [US1] Write the "Check: pending (lead), see adversarial-review.md round 2" line

## Phase 4: User Story 2 - Edges fit the combined thesis (P1)
Independent test: quickstart.md step 4.
- [ ] T011 [US2] Write "Edges" in argument-nodes/C04.md from T004: depends on C05, depends on C07, qualified by C12, qualified by C13, each with a one-clause justification; drop any edge that does not hold and note why in sk-c04/node/trace.md

## Phase 5: Polish
- [ ] T012 Build the trace table (sentence → matrix row | counterarguments.md entry | X result) in sk-c04/node/trace.md for the lead's audit; remove or reword any untraced sentence in argument-nodes/C04.md
- [ ] T013 Run quickstart.md steps 1-6 (six fields, <= ~250 words, traces, no quality claim, edges, write scope) and fix failures in argument-nodes/C04.md only
- [ ] T014 Report to the lead: node path, word count, edges kept or dropped, and that argument-map.md, adversarial-review.md and the manuscript were not edited

## Dependencies
T001 → T002, T003, T004 (parallel) → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014.

## Implementation strategy
MVP = the six-field node (US1 + US2 together, as the node is one block); then trace audit.
