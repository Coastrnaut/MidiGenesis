# Tasks: Argument node C01 (RP-118)

**Input**: specs/rp-118-c01-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c01-node.md, quickstart.md)
**Prerequisites**: Phase B, after RP-038..RP-041 are implemented and the lead says "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [ ] T001 Create directory argument-nodes/ if missing (only C01.md is written there by this feature)

## Phase 2: Foundational
- [ ] T002 [P] Collect the counted C01 links from claim-evidence-matrix.csv (rows starting `C01,`) into a trace table in the scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/trace-C01.md
- [ ] T003 [P] Read the final C01 revised_claim, reason texts and argument notes from lit/C01.json (after RP-038..041) and the C01 section of counterarguments.md; add to the trace table
- [ ] T004 [P] Read X1-X7 results and RQ labels in experiments.md; record X1 (72/72, 60/60; fixed build, input, seed, one machine) and X2 (tempo/key/metre tie, ceiling; genre 24/24 vs 6/24 exploratory, offline parser, no LLM path) in the trace table
- [ ] T005 [P] Read revised claims of C02, C03, C07, C08, C15, C16, C17, C18, C20 in lit/C##.json and the provisional edges in argument-map.md (read only)

## Phase 3: User Story 1 - Reader sees why C01 holds and how far (P1)
Goal: six-field node in argument-nodes/C01.md. Independent test: quickstart.md steps 1-3.
- [ ] T006 [US1] Write the heading `### C01 (RP-118) - Plan, then compile` and **Claim (final)** in argument-nodes/C01.md: two clauses per research.md D1 (primary: checkable targets and attribute adherence for general-purpose LLMs; secondary: repeatable realisation of a fixed plan and local edits), saying no more than lit/C01.json revised_claim
- [ ] T007 [US1] Write **Warrant** in "C01, because R1 ...; R2 ...; R3 ...; R4 ..." form, stating that R1+R2 carry adherence and R3+R4 the secondary clause (research.md D2)
- [ ] T008 [US1] Write **Qualifiers**: general-purpose LLMs; symbolic output; one 21-prompt preprint comparison (MuseCoco); no published compiler test; X1 scope (fixed build, input, seed, one machine)
- [ ] T009 [US1] Write **Experiments**: X1 for (secondary clause) with numbers; X2 as limit (tie at ceiling, exploratory genre result, no LLM path); X3 (C03/C16), X4 (C07), X5 (C08), X6 (C13), X7 (C14) not bearing

## Phase 4: User Story 2 - Counterargument answered or conceded (P1)
Independent test: quickstart.md step 3 (counterargument traced to counterarguments.md C01).
- [ ] T010 [US2] Write **Strongest counterargument** = the C01 entry of counterarguments.md (adherence from domain training: ChatMusician 99.6% parseable; Text2midi beats two-stage MuseCoco) and **Response**: rebut only in scope (general-purpose LLMs without music fine-tuning); concede fine-tuned models, the format cost (Tam et al.) and the missing compiler test

## Phase 5: User Story 3 - Edges explicit and non-circular (P2)
Independent test: quickstart.md step 3 and SC-004.
- [ ] T011 [US3] Write **Edges** with relation (supports | depends on | qualifies) and one-line justification each, per research.md D5: confirm/revise/drop C01→C15, C16, C17, C18 (supports only where the target's revised claim relies on an explicit plan), C01 (secondary)→C20 supports, C03 relation, C07 qualifies, C02 sibling; mark each as confirmed | revised | dropped | new; no edge used as support in both directions
- [ ] T012 [US3] Add `Open items` (outside the six fields): recommended split of C01 into adherence vs reproducibility/edit-locality; merged links pending re-review (named, not used as support); and `Check: pending (lead adversarial check)`

## Phase 6: Polish
- [ ] T013 Count words of the six field bodies (quickstart step 2): <= 250, hard limit 275; trim if over
- [ ] T014 Trace every factual statement to the trace table (matrix row, counterargument entry or X result); remove or fix any untraced statement; grep for music-quality wording (quickstart step 4)
- [ ] T015 Confirm `git diff --stat argument-map.md` is empty and only argument-nodes/C01.md was created; report to the lead

## Dependencies
RP-038..RP-041 done → T001 → T002-T005 [P] → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014 → T015.

## Parallel opportunities
T002-T005 read different sources and can run together.

## Implementation strategy
MVP = US1 (claim, warrant, qualifiers, experiments), then US2 counterargument, US3 edges, then the word and trace
checks. One file written; no git writes.
