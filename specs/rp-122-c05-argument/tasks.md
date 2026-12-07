---

description: "Task list for RP-122 Argument node C05"
---

# Tasks: Argument node C05 (executable musical tools)

**Input**: Design documents from `specs/rp-122-c05-argument/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/c05-node.md, quickstart.md; RP-054..RP-057
implemented

**Tests**: No automated tests requested; validation is the quickstart checks (T011).

**Organization**: by user story. `SCRATCH` =
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c05/`.
The only repository write is `docs/lab/paper/argument-nodes/C05.md`; `argument-map.md` is not edited; no git writes.

## Phase 1: Setup

- [X] T001 Confirm RP-054..RP-057 are implemented (each tasks.md complete, quickstart passed) and record the post-merge state of docs/lab/paper/evidence/literature/C05.json (links per reason, which are revision 3) in SCRATCH/node-inputs.md

## Phase 2: Foundational

- [X] T002 [P] Collect C05 counted links from docs/lab/paper/claim-evidence-matrix.csv (rows 57-67) and the C05 register entries from docs/lab/paper/counterarguments.md into SCRATCH/node-inputs.md
- [X] T003 [P] Collect X4 results and scope, §4 exploratory P1a observations and the blocked RQ05 arm from docs/lab/paper/experiments.md and docs/lab/paper/preregistration.json into SCRATCH/node-inputs.md

## Phase 3: User Story 1 - Complete C05 argument in one block (P1)

**Independent Test**: quickstart steps 1-5.

- [X] T004 [US1] Draft "Claim (final)" (at most 60 words, no stronger than `revised_claim` in docs/lab/paper/evidence/literature/C05.json; keeps "can", text/code-agent scope, untested-for-music clause unless CSyMR is counted) in SCRATCH/C05-node-draft.md
- [X] T005 [US1] Draft "Warrant" in "claim, because R1 ...; R2 ...; R3 ...; R4 ..." form citing only matrix-counted links; mark revision-3 links "(pending re-review)" in SCRATCH/C05-node-draft.md
- [X] T006 [US1] Draft "Qualifiers" (text/code and QA evidence; one-model and preprint limits; non-local edits; step attribution) in SCRATCH/C05-node-draft.md

## Phase 4: User Story 2 - Counterargument answered or conceded (P1)

**Independent Test**: quickstart step 4 and the defeat count recorded.

- [X] T007 [US2] Apply the defeat-count rule (reasons defeated if true; ties: music evidence, then bearing on the claim itself) to the C05 register entries plus Phase B contrary entries; record counts in SCRATCH/node-inputs.md; draft "Strongest counterargument" + "Response" (expected: tool failure modes; partial concession) in SCRATCH/C05-node-draft.md — chosen: tool failure modes (defeats R1, R3; tie with extra-information broken by music evidence, CSyMR category 50.0 vs 73.1)

## Phase 5: User Story 3 - Experiments and edges stated honestly (P1)

**Independent Test**: quickstart steps 6-7.

- [X] T008 [US3] Draft "Experiments": X4 (80/80 refusals per fault class; 24/80 if only semantic codes; no AI actor; single process) as limit/support for R3's system part; RQ05 blocked; P1a exploratory only; X1-X3, X5-X7 do not bear; in SCRATCH/C05-node-draft.md
- [X] T009 [US3] Draft "Edges": depends on C07 (transactional edits make proposals safe to apply); depends on C13 (diagnoses rest on diagnostic metrics, not quality); pillar P3 with C04, C06; plus "Check: pending lead adversarial check", in SCRATCH/C05-node-draft.md

## Phase 6: Polish

- [X] T010 Build the trace table (sentence → matrix row | register entry | X result) in SCRATCH/C05-trace.md, trim the draft to <= 250 words (hard 275), then write docs/lab/paper/argument-nodes/C05.md with heading `### C05 (RP-122) - Executable musical tools` in the block format of specs/rp-002-argument-nodes/contracts/argument-node.md — written; 263 content words (target 250, hard 275); claim 60 words
- [X] T011 Run quickstart.md checks 1-7 against docs/lab/paper/argument-nodes/C05.md; record in SCRATCH/verify-node.md — PASS 7/7 (argument.md 17 open by lead design)
- [X] T012 Report to the lead: node path, word count, chosen counterargument and its defeat count, edges, open items (adversarial check, counterarguments.md regeneration, manuscript alignment)

## Dependencies & Execution Order

- T001 blocks all (needs RP-054..RP-057). T002, T003 [P] after T001.
- US1 T004-T006, US2 T007, US3 T008-T009 can be drafted in any order after Phase 2 (one draft file: sequential edits).
- T010 → T011 → T012.

## Parallel Example

```text
T002 matrix/register collection || T003 experiment collection
```

## Implementation Strategy

MVP = US1 (wording + warrant + qualifiers); then US2 and US3; write the file once at T010.

## Phase 7: Convergence

- [X] T013 Add the system's own failure modes from docs/lab/paper/manuscript.md to the counterargument of docs/lab/paper/argument-nodes/C05.md: MCP diagnosis tool misleading on 2 of 4 songs (exploratory); 0 tool calls for Claude at effort low (MG-375) and for Qwen (P1a, MG-607); tool use cost 2.3 times as much (MG-375); state that "fewer, not zero" is untested for musical tools per FR-004 (partial)
- [X] T014 Reword tau-bench ("actions passing the available checks can still be wrong", gpt-4o 61% retail, 35% airline) and ToolBeHonest (diagnostic score on built-to-fail tasks) in docs/lab/paper/argument-nodes/C05.md per FR-003 (contradicts)
- [X] T015 Reconcile the R2 warrant in docs/lab/paper/argument-nodes/C05.md with X4 deviation 7 (the tested commit path replaces the whole score); add Diff-XYZ (applicability only) and AI Chains (attribution by inspection) to the warrant per FR-003 (contradicts)
- [X] T016 Add the X4 caveats (one command-line principal, no AI actor, false refusals under locks untested, cluster Wilson 0.68-1.00, harness committed after the run) and say "exit codes 5 and 7" in docs/lab/paper/argument-nodes/C05.md per FR-005 (partial)
- [X] T017 Update the final wording with the reviewer's revised-claim tail, remove the stale "(pending re-review)" markers and open items, keep the body <= 275 words in docs/lab/paper/argument-nodes/C05.md per FR-010/FR-011/SC-002 (partial)
- [X] T018 Re-run quickstart checks 1-7 and the trace table; record in SCRATCH/verify-node.md per SC-003 (partial)

## Phase 8: Convergence

- [X] T019 Update the claim level of docs/lab/paper/evidence/literature/C05.json: revised_claim per the red team's proposed_claim_wording (adapted to verified numbers), counterargument with the red team's strongest counterargument and the honest answer, gaps, a claim-level redteam_response for claim_verdict narrow and strongest_counterargument, and a wording_log entry per redteam-C05 claim_verdict (contradicts)
- [X] T020 Rewrite "Claim (final)" in docs/lab/paper/argument-nodes/C05.md (<= 60 words, no stronger than revised_claim) per FR-011 and redteam-C05 proposed_claim_wording (contradicts)
- [X] T021 Rewrite "Warrant" in docs/lab/paper/argument-nodes/C05.md from counted links only (R1 fact grounding; R2 mechanical application; R3 explicit rules, both error directions; R4 coarse classification) per FR-002/FR-003 (contradicts)
- [X] T022 Rewrite "Qualifiers" with counted links per reason and the pending items (Done Is Not Correct, StruSpec, red-team merges) marked "(pending re-review)" per FR-010 (partial)
- [X] T023 Replace "Strongest counterargument" with the red team's strongest counterargument (unmeasured endpoint; ABC-Eval error detection; Olausson; key analyzer error; Barkley for the Qwen arm; own runs) and the honest answer (concession, narrowed claim) per FR-004 and RP-122 acceptance (contradicts)
- [X] T024 Keep Experiments and Edges, set Check to pending lead re-review of the RP-142 reconciliation, trim body to <= 275 words (target 250) and count words per SC-002 (partial) — body 271 words (incl. markup), claim 45 words

## Phase 9: Convergence

- [X] T025 Adopt the reviewer's proposed_revised_claim (traces let people classify failures coarsely in the main clause; Barkley 8B model that called tools itself; CAD and StruSpec figures; no "pending re-review" where reviewed), log in wording_log, and update RTC-01/RTC-03 per review-round4-C05 claim_wording and because_tests claim (contradicts)
- [X] T026 Update the claim-level counterargument and RTC-02 with the partial answer (ABC-Eval errors are rule-checkable; StruSpec verifier caught explicit-rule violations: 81% compiled, 16% satisfied) and the gaps field (StruSpec music programs; Repair or Resample human agreement; Barkley harness-injected search) per review-round4-C05 redteam_response_review RTC-02 (partial)
- [X] T027 Rewrite argument-nodes/C05.md: claim from the revised claim; warrant only from counted links (R1 ReAct, CRITIC, Toolformer; R2 SWE-agent, SWE-bench, Diff-XYZ; R3 SWE-agent linter, Self-Debug, Kamoi, StruSpec; R4 MAST, Who&When, AI Chains, Repair or Resample); qualifiers with counted/direct counts 3/1, 3/2, 4/3, 4/4 and "one music programming language (StruSpec), none on scores or MIDI"; Tao and Done Is Not Correct (pending re-review); Barkley 8B model calling tools itself; counterargument response with the partial answer; <= 275 words per review-round4-C05 node_review and FR-001..FR-012 (contradicts)

## Phase 10: Convergence

- [X] T028 Update argument-nodes/C05.md per review-round5-C05 node_review: counts 3/1, 4/2, 5/4, 4/4; Tao et al. added to the R2 warrant and Done Is Not Correct to the R3 warrant; remove "(pending re-review)"; Check line names review-round5-C05; body <= 275 words per FR-001/FR-006/FR-010 (contradicts) — body 269 words (six field lines incl. markup; heading and Check excluded, as rounds 3-4)
- [X] T029 Update gaps (Tao with unmatched recipes, counted indirect; Done Is Not Correct counted under R3) and optionally the revised_claim bounded-edit clause (SWE-bench plus one diffusion-model comparison with unmatched recipes), each with a wording_log entry, per review-round5-C05 fixes_needed 3 and 8 (partial)
- [X] T030 Add a claim-level review_response answering every review-round5-C05 fixes_needed item, badly_answered and stale red-team response with answer_type a/b/c/d per review-round5-C05 redteam_response_review (missing)

## Phase 11: Convergence

- [X] T031 Add claim-level review_response items RV6-01..RV6-08 in docs/lab/paper/evidence/literature/C05.json answering review-round6-C05 fixes_needed 1-7 and the partial caveat (OpenAlex identity pending, counts not re-simulated) with answer_type a/b/c/d per FR-003 (missing)
- [X] T032 Update the Check line of argument-nodes/C05.md to name review-round6-C05 and confirm the node body quotes none of the corrected figures; recount body words (<= 275, same rule as rounds 3-5) per FR-006/FR-010 (partial) — body 269 words (lines 2-8, heading and Check excluded, as rounds 3-5)

## Phase 12: Warrant joining clause (RP-002 FR-002, checklist review 2026-12-03)

- [X] T033 Add the FR-002 joining clause to the Warrant of docs/lab/paper/argument-nodes/C05.md (RP-002 T046): "Jointly, R1 grounds facts, R2-R3 check edits, R4 classifies failures." (revised_claim sentence 1; C05-R1..R4 revised_text). FR-002 "claim, because ..." form kept. Trims: Counterargument "Llama-3.1-8B calling tools itself: GSM8K 83.47% to 60.23%" (same numbers); Experiments "by exit codes 5, 7" and "Claude 31, 36 tool calls" (same numbers). Six fields 270 -> 275 (RP-002 rule: six field lines, bold labels included; heading, bullet markers, Check excluded); Edges unchanged

## Phase 13: Convergence

- [X] T034 Refresh the stale "(delivered: 274)" length note in spec.md Clarifications (checklist review 2026-12-03) to the RP-002 rule count after T033 (275: six field lines, bold labels included, bullet markers excluded) with a dated note per FR-006 (partial) — done: spec.md Clarifications length note now states the RP-002 rule and "delivered: 275 on 2026-12-03 after the RP-122 T033 warrant clause; was 274 by `wc -w` on the six field bullets, as review rounds 3-5 counted it" (2026-12-03)

## Phase 14: Joining-clause review (independent reviewer, 2026-12-03)

- [X] T035 Review the T033 joining clause and trims against lit/C05.json (read only), FR-002 and review-round3..6-C05 — done: clause was telegraphic; now "Jointly, they ground facts, catch rule-breaking edits and support coarse failure classification." (R1 facts; R2-R3 malformed or rule-breaking edits; R4 coarse classification; no causal or musical claim added); "C05, because" opening kept; restored "Claude 31 and 36 tool calls" (review-round3/4-C05 wording, the comma form read as one count); to stay at 275: Edges merged the two "qualified by" lists (same four edges) and Experiments "X4 (R3 system limit)". Six fields 275 by the RP-002 rule

## Phase 15: Convergence

- [X] T036 State the counting rule in quickstart.md step 3 ("word count of the node body") and contracts/c05-node.md item 2 ("excluding the heading") as the RP-002 rule the spec Clarification now names (six field lines, bold labels included; heading, bullet markers and Check line excluded; 275 on 2026-12-03), with a one-line `python -I` check and a dated note per FR-006/SC-002 (partial) — done: quickstart step 3 runs the RP-002 one-line python -I count (prints '6 275') with a dated note; contracts/c05-node.md item 2 states the RP-002 rule with a dated note
- [X] T037 Align the Check state in contracts/c05-node.md item 1 ("adversarial check is pending") and data-model.md ("pending lead adversarial check") with the recorded state (adversarial-review.md Round 2 (node checks): review-round5-C05, revise, applied; review-round6-C05 partial), and decide with the lead whether the node Check line takes the recorded form used by C01/C04/C09, per FR-001 and the umbrella contract (contradicts) — done: lead decision applied: C05 Check line now '- **Check:** review-round5-C05 — revise, applied (review-round6-C05, partial, checked them; OpenAlex identity of three contrary works pending); closed (adversarial-review.md, Round 2 (node checks))'; contract item 1 and data-model check row give the recorded form with dated notes
