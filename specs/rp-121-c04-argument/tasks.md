# Tasks: Argument node C04 (RP-121)

**Input**: specs/rp-121-c04-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/node-c04.md, quickstart.md)
**Prerequisites**: RP-050..RP-053 implemented (Phase B order); lead's "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/node/

## Phase 1: Setup
- [X] T001 Create the directory argument-nodes/ (new) and the scratch subdir sk-c04/node/

## Phase 2: Foundational
- [X] T002 Read the final lit/C04.json (revised_claim, R1-R4 revised_text and argument_note, counterargument, gaps) and list the C04 rows with counted=True in claim-evidence-matrix.csv into sk-c04/node/sources.txt
- [X] T003 [P] Read counterarguments.md § C04 and experiments.md (§1 blocked arms, X1-X7 results, X4 scope) and note what bears on C04 in sk-c04/node/sources.txt
- [X] T004 [P] Read the C05, C07, C12 and C13 claim texts (argument-map.md table, lit/C05.json, lit/C07.json, lit/C12.json, lit/C13.json revised_claim) to confirm or drop each proposed edge

## Phase 3: User Story 1 - Complete node for C04 (P1)
Goal: six-field block per contracts/node-c04.md, about 250 words or fewer, every statement traced.
Independent test: quickstart.md steps 1-3.
- [X] T005 [US1] Write "Claim (final)" in argument-nodes/C04.md: 1-2 sentences distilled from revised_claim, a hypothesis requiring budget-matched single-agent baselines (research.md D1)
- [X] T006 [US1] Write "Warrant" in "C04, because R1 ...; R2 ...; R3 ...; R4 ... Together ..." form from the final reason texts
- [X] T007 [US1] Write "Qualifiers": text/code/robotics analogues, no budget-matched music test, R4 concurrent work and declared conflicts only, evidence counted only after re-review
- [X] T008 [US1] Write "Strongest counterargument" = budget-matched single-agent parity (Tran and Kiela; CoComposer Table 2 in music) with a concession and the narrowing (research.md D2)
- [X] T009 [US1] Write "Experiments": no X1-X7 run includes a language model; RQ04 (roles vs generalist) blocked; X4 single-process sequential scope as a limit on R4 (research.md D3); no provider observations
- [X] T010 [US1] Write the "Check: pending (lead), see adversarial-review.md round 2" line

## Phase 4: User Story 2 - Edges fit the combined thesis (P1)
Independent test: quickstart.md step 4.
- [X] T011 [US2] Write "Edges" in argument-nodes/C04.md from T004: depends on C05, depends on C07, qualified by C12, qualified by C13, each with a one-clause justification; drop any edge that does not hold and note why in sk-c04/node/trace.md

## Phase 5: Polish
- [X] T012 Build the trace table (sentence → matrix row | counterarguments.md entry | X result) in specs/rp-121-c04-argument/trace.md (lead decision: kept in the feature directory) for the lead's audit; remove or reword any untraced sentence in argument-nodes/C04.md
- [X] T013 Run quickstart.md steps 1-6 (six fields, <= ~250 words, traces, no quality claim, edges, write scope) and fix failures in argument-nodes/C04.md only
- [X] T014 Report to the lead: node path, word count, edges kept or dropped, and that argument-map.md, adversarial-review.md and the manuscript were not edited

## Dependencies
T001 → T002, T003, T004 (parallel) → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014.

## Implementation strategy
MVP = the six-field node (US1 + US2 together, as the node is one block); then trace audit.

## Phase 6: Convergence

- [X] T015 Trim docs/lab/paper/argument-nodes/C04.md to 250 words or fewer (fields only) keeping every traced statement, and update the word count in specs/rp-121-c04-argument/trace.md per SC-003 (partial)

## Phase 7: Convergence

- [X] T016 Replace the claim's "untested at matched budgets" wording in docs/lab/paper/argument-nodes/C04.md with "untested in music; outside music, two budget-matched studies (Tran and Kiela; Kim et al.) found no average benefit", per FR-002 and review-round3 node claim (contradicts)
- [X] T017 Add Kim et al. (arXiv 2512.08296: mean -0.3% across 260 budget-matched configurations, reasoning-token matched, 39-70% loss on sequential planning) to the strongest counterargument, per FR-004 and review-round3 node counterargument (partial)
- [X] T018 Refresh the qualifiers: music studies now ComposerX, Whole-Song, AI Song Contest (human-steered, stitched by hand) and Cococo (human-steered tool bundle); countable R1 7, R2 7, R3 5, R4 2 after round-3 review; drop "merges await re-review", per FR-003 and review-round3 node qualifiers (partial)
- [X] T019 Add the reviewed merges to the warrant (R2 MapCoder at extra inference cost, HMAS where a single central planner did better still; R3 CriticGPT), per FR-002 and review-round3 node warrant (partial)
- [X] T020 Add the X4 caveat: the stale edits were whole older scores, so any revision check refuses them, per FR-005 and review-round3 node X4 (partial)
- [X] T021 Keep the node at 275 words or fewer and update specs/rp-121-c04-argument/trace.md (every new sentence traced, word count recorded), per SC-002 and SC-003 (partial)

## Phase 8: Convergence

- [X] T022 Replace the node claim with the conceded wording adapted from redteam proposed_claim_wording: specialized agents for multitrack coordination are an untested hypothesis with contrary priors (every matched comparison found matched or favoured one agent; CooperBench about 30% lower success at matched workload; single GPT-4o above ComposerX), per redteam claim_verdict CL-01/CL-03 (contradicts)
- [X] T023 Make CooperBench the strongest counterargument (with Tran and Kiela, Kim et al., OneFlow) and state the concession as the response, per redteam strongest_counterargument CL-02 (missing)
- [X] T024 Align the warrant with the reconciled reasons: R1 role prompts as a partition (one agent can follow it; SPP GPT-4 only), R2 plans only when valid and adherence checked, R3 sound external signals (no other-agents arm; CriticGPT trained), R4 declared scopes against spatial conflicts only, not semantic, and avoiding conflicts did not raise success (NP-Bench 9 scripted scenarios, one author), per redteam reasons C04-R1..R4 (partial)
- [X] T025 Record the red-team outcome in the node (verdict concede; per-finding answers in lit/C04.json redteam_response) within the six fields, per lead instruction (missing)
- [X] T026 Keep the node at 275 words or fewer and update specs/rp-121-c04-argument/trace.md for every new sentence and the word count, per SC-002/SC-003 (partial)

## Phase 9: Convergence

- [X] T027 Replace the node claim line per review-round4 proposed_claim_line and lead decision 1: mechanisms as head (role prompts, plans, sound checks, declared scopes structure a composition task within one agent or several), concession as qualifier (most matched comparisons tie or favour one agent; AECP +10.6% at 46% more tokens the exception; music comparisons mixed and unmatched, ComposerX vs CoComposer), per node_review issues 1-2 and because_tests (contradicts)
- [X] T028 Reword the R2 warrant so it does not contradict Self-Planning (plans help, more when correct; shared across agents, only when checked, AECP), and the R3/R4 warrant clauses to the reconciled reasons, per node_review warrant R2 (contradicts)
- [X] T029 Change the C07 edge to say "spatial conflicts only", per node_review edges (partial)
- [X] T030 Trim Qualifiers to stay at or under 275 words and update specs/rp-121-c04-argument/trace.md rows and word count, per SC-002/SC-003 and review-round4 word_budget_note (partial)

## Phase 10: Convergence

- [X] T031 Replace the node Claim and Strongest counterargument lines with review-round5-C04 node_review.proposed_claim_line and proposed_counterargument_line (no 'add nothing demonstrated'; Kim et al. and AECP as conditional exceptions; code review not called matched), per review-round5-C04 issue 4 and FR-003/FR-006 (contradicts)
- [X] T032 Change the R2 warrant 'shared across agents only when checked' to 'best when checked' so it matches the reworded C04-R2 (Team-Integrator about level), per review-round5-C04 issue 8 and FR-002 (partial)
- [X] T033 Check that the node's R2 (AECP) and R4 (CooperBench) warrant citations are counted after the source_url additions, keep the node at 275 words or fewer (whole-file whitespace count), and update trace.md rows and word count, per FR-003, FR-007 and review-round5-C04 node_review (partial)

## Phase 11: Convergence

- [X] T034 Confirm the node needs no change after review-round6-C04 (node_review issues empty; R6-1..R6-4 touch lit/C04.json only), recheck that its R2/R4 citations stay counted with the v2 source_url pins, and record the round-6 word count (whole-file whitespace tokens, limit 275) in trace.md, per review-round6-C04 node_review and FR-003/FR-007 (missing)

## Phase 12: Warrant joining clause (RP-002 FR-002, checklist review 2026-12-03)

- [X] T035 Add the FR-002 joining clause to the Warrant of docs/lab/paper/argument-nodes/C04.md (RP-002 T046): "Jointly: R1 partitions, R2 plans, R3 checks and R4 spatially separates the work, structuring it for one agent or several." (revised_claim sentence 1; C04-R1..R4 revised_text); no trims needed; six fields 252 -> 272 (RP-002 rule: six field lines, bold labels included; heading, bullet markers, Check excluded); Edges unchanged
- [X] T036 Add trace.md rows for the joining clause and for the Edges entry "qualified by C10 (consent)" (commit e78113c6); update Edge decisions (C10 moved from not proposed to kept) and the Word count section

## Phase 13: Joining-clause review (independent reviewer, 2026-12-03)

- [X] T037 Review the T035 joining clause against lit/C04.json and FR-002 — done: content follows from C04-R1..R4 and stays within Claim (final); reworded to a plainer sentence: "Jointly, R1-R4 partition, plan, check and spatially separate the work, which structures it for one agent or several." Six fields 272 -> 270 (RP-002 rule); trace.md Warrant row and Word count updated
- [X] T038 Replace the node Check line "pending (lead), see adversarial-review.md round 2" with the recorded state (RP-002 T057) — done: "review-round6-C04 — pass; closed (adversarial-review.md, Round 2 (node checks))"; Check line is outside the word count

## Phase 14: Convergence

- [X] T039 Update quickstart.md step 1: it counts `\w+` tokens of the whole file (heading and Check included) while the note says they are excluded, and the RP-002 rule (six field lines, bold labels included; heading, bullet markers and Check excluded; node 270 on 2026-12-03) is the one used by the lead and trace.md; replace with the RP-002 six-field count with a dated note per SC-003 (contradicts) — done: quickstart step 1 now runs the RP-002 six-field count (prints '6 270') with a dated note replacing the whole-file \w+ count
- [X] T040 Update the Check row of contracts/node-c04.md and data-model.md ("pending (lead), see adversarial-review.md round 2") to the recorded form the node now carries after T038 ("review-round6-C04 — pass; closed (adversarial-review.md, Round 2 (node checks))"), with a dated note per FR-001 and the umbrella contract (contradicts) — done: contracts/node-c04.md and data-model.md Check rows now give the recorded form (review-round6-C04 — pass; closed (adversarial-review.md, Round 2 (node checks))) with dated notes

## Phase 15: Convergence

- [X] T041 Align spec.md Clarification word rule (`wc -w` on the whole file) and FR-001 ("Check: pending (lead)") with the RP-002 rule and the recorded Check form the node and contract now carry, with dated notes, per FR-001 and SC-003 (contradicts) — done: dated notes added to the Clarification and FR-001
