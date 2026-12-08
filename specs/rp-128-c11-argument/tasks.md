# Tasks: Argument node C11 (RP-128)

**Input**: specs/rp-128-c11-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c11-node.md, quickstart.md)
**Prerequisites**: Phase B, after RP-078..RP-081 are implemented and the lead says "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Create directory argument-nodes/ if missing (only C11.md is written there by this feature)

## Phase 2: Foundational
- [X] T002 [P] Collect the counted C11 links (`counted=True`) from claim-evidence-matrix.csv (rows starting `C11,`) into a trace table %USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/trace-C11.md
- [X] T003 [P] Read the final C11 revised_claim, reason texts and argument notes from lit/C11.json (after RP-078..081) and the C11 section of counterarguments.md; add to the trace table; list merged-but-unreviewed items separately as "pending"
- [X] T004 [P] Read experiments.md: Sec 1 (no X experiment includes a language model; RQ11 matched Claude vs Qwen blocked), X1 (72/72 and 60/60; fixed build, input, seed, one machine) and Sec 4 P1a figures; add to the trace table
- [X] T005 [P] Read revised claims of C04, C10, C12, C13, C20 in lit/C##.json and the provisional P5 edges in argument-map.md (read only)

## Phase 3: User Story 1 - Reader sees why C11 holds and how far (P1)
Goal: six-field node in argument-nodes/C11.md. Independent test: quickstart.md steps 1-3.
- [X] T006 [US1] Write the heading `### C11 (RP-128) - Provider-neutral comparison layer` and **Claim (final)** in argument-nodes/C11.md per research.md D1 (design rationale; common task contract, per-provider and pinned-version capability checks, per-call cost records, separated failure categories make local-versus-remote comparisons more interpretable), saying no more than lit/C11.json revised_claim
- [X] T007 [US1] Write **Warrant** in "C11, because R1 ...; R2 ...; R3 ...; R4 ..." form, each reason removing one named confound (research.md D2)
- [X] T008 [US1] Write **Qualifiers**: no study evaluates such a layer; one fixed format is itself a treatment; budget-control differences documented, not measured; token counts not comparable across tokenizers; conclusions scoped to pinned versions; the layer controls only the client side
- [X] T009 [US1] Write **Experiments**: no X experiment includes a provider, so none tests C11; X1 only as a precondition (compile stage adds no run-to-run variance for a fixed plan and seed); RQ11 blocked; P1a at most once, as exploratory and unmatched

## Phase 4: User Story 2 - Counterargument answered or conceded (P1)
Independent test: quickstart.md step 3 (counterargument traced to counterarguments.md C11).
- [X] T010 [US2] Write **Strongest counterargument** = the C11 entry of counterarguments.md (layer prompt/format choices, unequal feature support, provider accounting, nondeterminism, drift) and **Response**: rebut by scoping (several prompt wordings and model-appropriate formats, pinned versions with dates, per-task normalisation, repeated runs, reported failure categories); concede the single-template treatment effect and unverifiable remote serving (Gao et al., counted)

## Phase 5: User Story 3 - Edges explicit and non-circular (P2)
Independent test: quickstart.md step 3 and SC-004.
- [X] T011 [US3] Write **Edges** with relation (supports | depends on | qualifies) and one-line justification each, per research.md D5: C11 depends on C10; C11 supports C04 (matched budgets need cost records); C11 supports C12 and C20 only if their revised claims rely on usage records or pinned versions; C13 qualifies C11; revise the map's group edge "C10-C12 bound the cost of P3" to the specific edge(s); mark each confirmed | revised | dropped | new; no edge used as support in both directions
- [X] T012 [US3] Add `Open items` (outside the six fields): merged links pending re-review (named, not used as support) and the C11-R3 latency gap; and `Check: pending (lead adversarial check)`

## Phase 6: Polish
- [X] T013 Count words of the six field bodies (quickstart step 2): <= 250, hard limit 275; trim if over
- [X] T014 Trace every factual statement to the trace table (matrix row, counterargument entry or experiments.md); remove or fix any untraced statement; grep for "outperform", "better model", "layer was evaluated" (quickstart step 4)
- [X] T015 Confirm `git diff --stat argument-map.md` is empty and only argument-nodes/C11.md was created; report to the lead

## Dependencies
RP-078..RP-081 done → T001 → T002-T005 [P] → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014 → T015.

## Parallel opportunities
T002-T005 read different sources and can run together.

## Implementation strategy
MVP = US1 (claim, warrant, qualifiers, experiments), then US2 counterargument, US3 edges, then the word and trace
checks. One file written; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T016 Replace the Response's Gao attribution with "auditable only statistically and only against open weights (Gao), which a closed model lacks; text checks fail (Cai, preprint)", per lit/review-round3-C11.json node_review issue 1 (contradicts)
- [X] T017 Add HAL to the R1 warrant and name HAL as the closest work in the Claim (a cross-provider harness with cost logging and failure rubrics that does not test interpretability), per node_review issues 3-4 (missing)
- [X] T018 Update the latency qualifier to match RP-080's outcome (option a: latency recorded with cache state and load; option b: recorded, not compared) and refresh Open items (HAL and Verma counted; Zhu partial; ReasonIF dropped; Cai, ToolBeHonest, CoIn as qualifiers), per node_review issues 2 and 5 (partial)
- [X] T019 Replace the C10 depends-on edge with "C10 qualifies C11" (payload parity: consented runs only, same minimised payload to both arms), add "C20 supports C11-R1" (proposed; fixed shared interface isolates the swapped component), and mark C04 and C13 edges proposed, per node_review.edges (contradicts)
- [X] T020 Recount the six field bodies (<= 275 words, target 250) and re-run the trace and wording greps, per spec word limit (partial)

## Phase 8: Convergence
- [X] T021 Narrow revised_claim to comparisons of stated configurations (model version, precision, runtime, hardware, provider), not of locality, and apply the round-4 tail (budget guide attributed to provider docs via Tran and Kiela; CoIn argued; load not client-observable); update the counterargument field and add a claim-level redteam_response, per lit/redteam-C11.json claim_verdict narrow and lit/review-round4-C11.json claim_wording (contradicts)
- [X] T022 Node: claim narrowed to stated configurations; Lumer et al. in the R3 warrant and HAL in the R4 warrant; "Kapoor et al. 2024"; qualifier without "recorded with load"; counterargument field states the red team's strongest counterargument and the honest answer, per review-round4 node_review and reconcile-brief (contradicts)
- [X] T023 Mark the C11->C12 edge proposed with C12's mechanism (shared caps); update Open items (Lumer counted R3, HAL counted R4, Gu partial, red-team merges pending re-review), per review-round4 node_review edges (partial)
- [X] T024 Recount the six field bodies (<= 275 words, target 250) and re-run the wording greps, per spec word limit (partial)

## Phase 9: Convergence
- [X] T025 revised_claim and counterargument field: "mostly in surface form", anchored on Gao et al. and Cai et al. with Reddy third as a preprint; Rajesh "runtimes that also differ in weight format", per review-round5 claim_wording and reddy_overweighting (contradicts)
- [X] T026 Node: counterargument in the reviewer's wording (Gao; Cai; Reddy preprint; Rajesh runtime and weight format); qualifier cites Rajesh and Gu; drop the unreciprocated C04 and C13 edges; Open items updated; six fields <= 275 words, per review-round5 node_review (contradicts)
- [X] T027 Renumber claim-level redteam_response items CL-01.. with answer_type codes, per reconcile-brief answer-code legend (missing)
- [X] T028 Run the counting check (every link has non-empty source_url, access "full_text", cache_sha256) and report any failure, per reconcile-brief "Never break counting" (missing)

## Phase 10: Convergence
- [X] T029 revised_claim, counterargument field and node: "the same weights diverge across serving stacks (Gao et al.; Cai et al., preprint), mostly in surface form where measured (Reddy, preprint)"; revised_claim tail "local runtime and weight format"; node word-neutral, <= 275 words, per review-round6 claim_wording and node_review (contradicts)
- [X] T030 Record the T028 counting-check result (11-12 pre-revision-3 links lack source_url and count under integrate.py's revision < 3 rule; all revision-3 links pass) in the search log, per review-round6 matrix_check (missing)

## Phase 11: Code alignment (paper-code-mismatches item(s) 3, 2026-12-03)

**Goal**: paper text for C11 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T031 Verify the code facts of paper-code-mismatches item(s) 3 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/ai/claude_connect.cpp:229-245 (newest Opus selected), no requested-vs-served model check
- [X] T032 Correct `docs/lab/paper/evidence/literature/C11.json` to match the code, neutrally and without product promises: `revised_claim`, C11-R2 `revised_text` and `argument_note` (pinned -> recorded model version), `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T033 Correct `docs/lab/paper/argument-nodes/C11.md`: Qualifiers: recorded, not pinned, versions (six fields <= 275); shorten fields, never drop them
- [X] T034 Correct the shared paper text that states the same thing: manuscript.md §3.4 model sentence and Table 7 RQ11 row
- [X] T035 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C11.json` parses

## Phase 12: Convergence
- [X] T036 revised_claim: "per-call cost records (latency is not yet recorded per call)"; latency clause "any latency report states the configuration and reported cache counts and stays descriptive"; "served Claude model"; gaps: per-call latency sentence and the loopback-only smoke-evidence comparison (src/ai/smoke_evidence.cpp:232-235), per lit/review-round7-C11.json issues 3 and 6 (contradicts)
- [X] T037 Node Claim (final): "per-call cost records (latency unrecorded)" (word-neutral, six fields <= 275); Open items "counts after round 7 ... (unchanged since round 5)", per review-round7 node_review and issue 9 (contradicts)
- [X] T038 Re-run T031's independent test after T036-T037 and RP-079..RP-081 Phase 11 (no unchanged statement contradicts origin/main ef73eb90); record claim-level redteam_response items for review-round7 issues 1-10 with answer_type; report the latency and probe mismatches and the manuscript §3.4 check to the lead (paper-code-mismatches.md and manuscript.md are lead-owned), per review-round7 issue 10 (partial)

## Phase 13: Joining clause in the Warrant (RP-002 FR-002, 2026-12-03)

**Goal**: the Warrant says how the four reasons together reach the claim (RP-002 FR-002, "Checklist review 2026-12-03" clarification), with no new fact and no claim stronger than Claim (final). **Independent test**: the Warrant ends with one joining clause naming R1-R4; the six fields are <= 275 words by the RP-002 counting rule (whitespace tokens of the six bulleted fields with bold labels; heading, Open items and Check excluded).

- [X] T039 Node Warrant: add "Jointly, R1, R2, R4 separate setup, features and failures from quality; R3 adds cost." from C11-R1..R4 revised_text; trims: "not always the fastest" -> "not always fastest", counterargument list put in parentheses, the counterargument's Rajesh clause dropped (Qualifiers keep it) — done
- [X] T040 Node Qualifiers: add "budget-control differences documented, unmeasured; token counts tokenizer-dependent" required by contracts/c11-node.md item 3 (verified against lit/C11.json C11-R2 revised_text and revised_claim, Petrov et al.); six fields 268 -> 275 words — done
- [X] T041 Run `python -I scripts/quality_gate.py scan` (T10 clean) and the RP-002 word count — done

## Phase 14: Convergence

- [X] T042 Reconcile contracts/c11-node.md item 3 with the node: "conclusions scoped to pinned versions" (node and round-7 revised_claim say recorded, not pinned, versions) and "the layer controls only the client side" (not stated in Qualifiers; implied by the counterargument) — amend the contract with a dated note or add the qualifier word-neutrally (six fields stay <= 275) per contracts/c11-node.md item 3 (partial) — done: contract item 3 amended with a dated note (recorded, not pinned, versions; client-side limit met by the Claim's "not of locality" and the counterargument's "the arms differ below the layer"); node unchanged for this task

## Phase 15: Joining-clause review (independent reviewer, 2026-12-03)

**Goal**: the Warrant's joining clause follows from the four reasons in lit/C11.json (revised_claim, revised_text, argument_note), adds no fact, is no stronger than Claim (final), says how the reasons together reach the claim (RP-002 FR-002) and reads as a plain sentence. **Independent test**: the clause below is in the node; six fields <= 275 by the RP-002 rule.

- [X] T043 Node Warrant joining clause: "...; R3 adds cost." -> "..., and R3 exposes cost." (C11-R3: cost records expose cost-quality trade-offs; 15 words) and Edges "qualifies C11 (proposed; reciprocated)" -> "qualifies C11 (reciprocated)" (C20 Edges list "qualifies C11" and "Reciprocated: ... C11"); node 275 — done
- [X] T044 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done

## Phase 16: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T045 Node Check line (outside the word count): "Check: pending (lead adversarial check)" -> "Check: review-round7-C11 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node checks))", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done

## Phase 17: Convergence

- [X] T046 Set the C11 Edges status of "supports C12 (shared caps; proposed)" to reciprocated (C12 Edges list "depends on ... C11 (caps)"), word-neutral, per contracts/c11-node.md item 6 (partial) — done: C11 Edges now read "supports C12 (shared caps; reciprocated)" (word-neutral, node 275); spec.md line 77 updated to match

## Phase 18: Convergence

- [X] T047 Update the data-model Check row ("pending (lead adversarial check)") to the recorded state the node carries (review-round7-C11, revise, fixes applied; closed), with a dated note, per contracts/c11-node.md (contradicts) — done: data-model Check row now gives the recorded form with a dated note
