# Tasks: Argument node C03 (RP-120)

**Input**: Design documents from `specs/rp-120-c03-argument/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/node.md, quickstart.md; RP-046..RP-049 implemented
**Tests**: none requested; validation by quickstart.md.

## Phase 1: Setup

- [X] T001 Confirm RP-046..RP-049 tasks T010/T011/T011/T015 are done and `docs/lab/paper/evidence/literature/C03.json` parses
- [X] T002 Create directory `docs/lab/paper/argument-nodes/` if absent

## Phase 2: Foundational

- [X] T003 Collect inputs into scratchpad notes `sk-c03/node-inputs.md`: final links and argument notes of C03-R1..R4 (marking revision 3 ones unreviewed), the C03 entry of `docs/lab/paper/counterarguments.md`, sections X1 and X3 of `docs/lab/paper/experiments.md`, pillar P1 and dependency bullets of `docs/lab/paper/argument-map.md`

## Phase 3: User Story 1 - Six-field node (P1)

**Goal**: complete node file. **Independent test**: quickstart steps 1-3.

- [X] T004 [US1] Write `docs/lab/paper/argument-nodes/C03.md` heading `## C03` with **Final wording** (narrowed: no better-music or measured-complementarity claim)
- [X] T005 [US1] Add **Warrant** (how R1-R4 jointly entail the claim, citing only C03 links) and **Qualifiers** (affect/tension-only parameter evidence, review-level and small comparisons for R3, non-music seed evidence for R4, quality below professional composers)
- [X] T006 [US1] Add **Counterargument** (counterarguments.md C03 plus Yeh et al. if merged) with **Response** labelled concession (quality) and rebuttal (scope: control and checkability)
- [X] T007 [US1] Add **Experiments**: X1 (72/72 and 60/60 byte-identical; one machine, fixed build) and X3 (density rho 0.88-0.89 in 6 of 6; energy weak and thresholded), each with direction for | against | limit

## Phase 4: User Story 2 - Edges (P2)

- [X] T008 [US2] Add **Edges** in `docs/lab/paper/argument-nodes/C03.md`: C01, C02, C17 (pillar P1), C15/C16/C18 (P1 -> P2), C20 (depends-on for reproducibility), C13 (qualifies); each with relation and a short justification; note any correction to argument-map.md's provisional dependencies

## Phase 5: Polish

- [X] T009 Run quickstart.md steps 1-4 (word count <= 275, six fields, citations traceable, no edits to argument-map.md, counterarguments.md, manuscript.md)
- [X] T010 Record outcome for the Phase B report; node status "drafted", awaiting the lead's adversarial check

## Dependencies

RP-046..RP-049 → T001-T003 → T004-T007 → T008 → T009-T010.

## Implementation strategy

Single pass after the evidence features; MVP = US1 (six fields), US2 adds the edges.

## Phase 6: Convergence

- [X] T011 Lead adversarial check (review-round8-C03.json: node follows from counted links) of `docs/lab/paper/argument-nodes/C03.md`; set node status from "drafted" to checked per FR-001 (partial)
- [X] T012 After lead re-review of the revision 3 links (Yeh 2021, Aspromallis 2016, Braga 2025, Brown 2004, Collins 2015, Hsu-Greer 2023, Gui 2024, Retkowski 2024), drop the "unreviewed" markers or remove dropped citations from the node per FR-003 (partial)
- [X] T013 Align C03 claim-level revised_claim in `docs/lab/paper/evidence/literature/C03.json` with the R2 revised_text ("no graded form or length adherence study") per RP-047 T014 and plan: claim wording (partial)
- [X] T014 Lead merges the node's Edges into `docs/lab/paper/argument-map.md` (no dependency corrections proposed) per plan: merge owned by lead (missing) — done: 02bf2980 (argument-map edges reconciliation, C03 node edges); docs/lab/paper/argument-map.md Edges rows for C03

## Phase 7: Convergence

- [X] T015 Replace the Yeh-based Counterargument in `docs/lab/paper/argument-nodes/C03.md` with Fernandez and Vico 2013, DeepBach on Ebcioglu, and unmeasured complementarity with LLMs per review-round3-C03.json node_review (contradicts)
- [X] T016 Soften the R4 Warrant (recorded seed necessary, not sufficient; repeatability from X1) and add to Experiments: 3 distinct outputs per brief for seeds 1-3, density truncation caveat (integer 1-4, post hoc rho 0.97-0.98), energy does not control velocity per review-round3-C03.json node_review (partial)
- [X] T017 Replace "unreviewed" markers with review outcomes (Collins and Hsu-Greer not cited, Braga as baseline-free closest work with author-chosen pieces) and mark "realises an LLM's plan" as argued, not tested, in Final wording; keep <= 275 words per review-round3-C03.json node_review (partial)

## Phase 8: Convergence

- [X] T018 Answer the claim verdict "narrow": adopt or adapt proposed_claim_wording as revised_claim, log it in wording_log and add a claim-level `redteam_response` per redteam-C03.json (RP-140) claim_verdict (missing)
- [X] T019 Verify and merge ChatMusician (doi:10.18653/v1/2024.findings-acl.373) as a claim-level contrary entry, revision 3, merged_from "redteam-RP-140" per redteam-C03.json (RP-140) claim_level.audit.missed_contrary (missing)
- [X] T020 Verify and merge MIDI-LLM (arXiv 2511.03942) as a claim-level contrary entry per redteam-C03.json (RP-140) claim_level.audit.missed_contrary (missing)
- [X] T021 Verify and merge ComposerX (arXiv 2404.18081) as a claim-level contrary entry per redteam-C03.json (RP-140) claim_level.audit.missed_contrary (missing)
- [X] T022 Verify and merge Zhou et al. 2024 (arXiv 2407.21531) as a claim-level contrary entry (mixed) per redteam-C03.json (RP-140) claim_level.audit.missed_contrary (missing)
- [X] T023 Answer the strongest counterargument in counterargument and in the node's Counterargument field per redteam-C03.json (RP-140) strongest_counterargument (missing)
- [X] T024 Align docs/lab/paper/argument-nodes/C03.md with the reconciled claim and reasons and add each reason's red-team answer, staying within 275 words per redteam-C03.json (RP-140) verdicts (missing)

## Phase 9: Convergence

- [X] T025 Lead: independent re-review of the four claim_contrary entries merged from redteam-RP-140 (ChatMusician, MIDI-LLM, ComposerX, Zhou et al.), the new revised_claim and the claim-level redteam_response; teach integrate.py to read claim_contrary if it should appear in the register per redteam-C03.json (RP-140) and the merge rule (revision 3 needs independent re-review) (missing; owned by the lead) — done (re-review): lit/review-round4-C03.json and review-round5-C03.json contrary_reviews (claim: ChatMusician, MIDI-LLM, ComposerX, Zhou et al.); integrate.py still ignores claim_contrary (review-round5-C03.json integrate_py_note); the four works reach counterarguments.md through the counterargument prose; a tools/integrate.py change is a lead decision outside this feature

## Phase 10: Convergence

- [X] T026 Mark the reproducibility clause of revised_claim "by design; measured for this engine in X1" (reviewer proposed_revised_claim) and log it in wording_log per review-round4-C03.json claim_wording and lead decision 3 (partial)
- [X] T027 Fix MIDI-LLM: 14.8% is pooled over all three systems; one user-study baseline is MIDI-LLM with text controls stripped, so 13.0% vs 7-8% measures text control plus adaptation per review-round4-C03.json contrary_reviews (contradicts)
- [X] T028 Fix ComposerX in both directions: training-free pipeline tied MuseCoco and beat text2music on prompt match (Sec 3.3), and wrote notes outside instrument ranges despite directives (Sec 4); use both in counterargument and redteam_response ("mostly" specialized training) per review-round4-C03.json contrary_reviews and redteam_response_review[claim] (contradicts)
- [X] T029 Fix Zhou et al. 2024: GPT-4 25.6/36.7 are taken from ChatMusician (Table 2 caption), the AB-form failure is one illustrative example per review-round4-C03.json contrary_reviews (contradicts)
- [X] T030 Align the ChatMusician work_key with C01 (acl:2024.findings-acl.373); record published versions (rule-guided diffusion ICML 2024 PMLR 235; ComposerX and Zhou ISMIR 2024); add music_domain to claim_contrary per review-round4-C03.json consistency_notes (partial)
- [X] T031 Rewrite docs/lab/paper/argument-nodes/C03.md from the reviewer's proposed_node adjusted to the new R3, <= 275 words per review-round4-C03.json node_review (contradicts)

## Phase 11: Convergence

- [X] T032 Verify Text2Score (arXiv 2605.13431) with full text, screen it in screening-C03.csv and add it to closest_work and claim_contrary (LLM plan + trained realiser beat the LLM-only ComposerX pipeline) per review-round5-C03.json missed_contrary[claim 2605.13431] (missing)
- [X] T033 Rewrite argument-nodes/C03.md: R3 warrant per proposed_warrant_r3 (at most 0.089; checks also serve LLMs), qualifier that R3's direct link is also its main contrary, counterargument response with the training-free comparison (reranking 0.637 untrained vs RL training) and naming Text2Score; keep <=275 words per review-round5-C03.json node_review (partial)
- [X] T034 Name Text2Score in gaps and counterargument, narrow the revised_claim's open question to training-free realisers, and record claim-level redteam_response items per review-round5-C03.json claim_wording and missed_contrary (partial)
- [X] T035 Relabel the ComposerX claim_contrary entry as published at ISMIR 2024 (read as arXiv copy) per review-round5-C03.json contrary_reviews[claim doi:10.48550/arxiv.2404.18081] (partial)
- [X] T036 Simulate integrate.py counting on C03.json and confirm R1 3/0, R2 4/4, R3 3/1, R4 6/0 and that every link keeps source_url and access full_text; leave the integrate.py run to the lead per review-round5-C03.json matrix_check (missing)

## Phase 12: Convergence

- [X] T037 Lead (covered by review-round6..8-C03.json): independent re-review of the round-5 claim-level changes (Text2Score in closest_work and claim_contrary, revision 3; narrowed revised_claim; gaps, counterargument, CL-01..CL-03; ComposerX ISMIR label) and the rewritten node C03.md (272 words), then rerun integrate.py (matrix stale) per review-round5-C03.json (missing; owned by the lead)

## Phase 13: Convergence

- [X] T038 Add M6(GPT)3 (doi:10.1109/icmew68306.2025.11152218, arXiv 2409.12638v3) to C03 closest_work and screening after own verification; reword "untested for training-free realisers" in revised_claim, gaps and node to "tested once, weakly" per review-round6-C03.json missed_closest_work and wording_proposals (contradicts)
- [X] T039 Narrow revised_claim per redteam-C03-R3.json claim_verdict and proposed_claim_wording (constraints held by construction; surface constraints of any output checkable; key, harmony and sections not reliably checkable on arbitrary note output), combined with review-round6 revised_claim_clause; record adoption in wording_log (contradicts)
- [X] T040 Answer redteam-C03-R3.json claim_level_comment, claim_verdict, strongest_counterargument and proposed_claim_wording in the claim-level redteam_response (CL-04.., answer_type a-d) and update the counterargument field (missing)
- [X] T041 Rewrite argument-nodes/C03.md: remove "(Text2Score, pending re-review)", add M6(GPT)3 per proposed_final_wording, restore the poorly documented affect qualifier, R3 warrant narrowed to surface constraints, counterargument response per proposed_counterargument_response updated for the red team; <=275 words per review-round6-C03.json node_review (partial)
- [X] T042 Fix Text2Score entries: directness scoped (direct for LLM plan + realiser vs LLM-only, indirect for the training-free scope), p = 0.003 vs text "<0.001" inconsistency, subjective study on three systems with ComposerX-valid prompts only, plan-quality ablation and cost in how_it_compares, clear review_status per review-round6-C03.json contrary_reviews[claim arxiv:2605.13431] (partial)
- [X] T043 Add answer_type to the five claim-level and six displaced-R3 redteam_response items per review-round6-C03.json structural_check (partial)

## Phase 14: Convergence

- [X] T044 Lead (covered by review-round6..8-C03.json): independent re-review of the round-6 revision-3 merges (M6(GPT)3 closest_work; Vasileva R3 link; 8 R3 red-team contraries) and of the narrowed revised_claim and node, then clear review_status per FR-004 and redteam-C03-R3.json/review-round6-C03.json (partial; lead-owned, not implementable by the worker)

## Phase 15: Convergence

- [X] T045 Replace the node's M6(GPT)3/Text2Score Final-wording sentence with the FR-005-compliant "Complementarity is unmeasured: ..." sentence, drop "costing variety" and write "R3's music evidence is one preprint" (proposed node scratchpad/rr7-c03/C03-node-proposed.md, <=275 words) per FR-005, FR-003 and review-round7-C03.json fr005_decision/node_review (contradicts)
- [X] T046 Correct the counterargument field's verifier-cost sentence (text RLVR quality cost avoidable with a calibrated reward; music variety gap pre-exists training) and re-answer CL-06 per FR-004 and review-round7-C03.json claim_wording/liu_tang_contrary_review (contradicts)
- [X] T047 Clear review_status/'Unreviewed' markers on the M6(GPT)3 closest_work entry (reviewed round 7) and add a claim-level review-round7 redteam_response item set with answer_type per review-round7-C03.json closest_work_review/structural_check (partial)

## Phase 16: Convergence

- [X] T048 Lead: re-review the round-7 node (FR-005 sentence, 275 words), counterargument correction and CL-14..CL-17, then rerun integrate.py per review-round7-C03.json fr005_decision and matrix_check (missing; owned by the lead) — verified 2026-12-03: committed claim-evidence-matrix.csv (integrate.py rerun, 8497f7c2, 369 counted) lists Vasileva2026large under C03-R3 (indirect, independent-review-round8-C03, supports, counted True); C03 counts R1 3/0, R2 4/4, R3 4/1, R4 6/0 match review-round8-C03.json matrix_check

## Phase 17: Convergence

- [X] T049 Apply the CALIF trade-off to the claim-level counterargument field and add a round-8 wording_log entry; node untouched unless needed (<=275 words) per review-round8-C03.json fixes_needed (partial)

## Phase 18: Convergence

- [X] T050 Lead: decide whether `docs/lab/paper/tools/integrate.py` renders the claim-level `claim_contrary` entries (ChatMusician, MIDI-LLM, ComposerX, Zhou et al., Text2Score) in counterarguments.md and the evidence register with role contrary, or record that the counterargument prose suffices, per T025 and review-round5-C03.json integrate_py_note (partial) — done: lead decision (render the red-team side, not only counted links); `tools/integrate.py` now also writes `redteam-register.md`/`redteam-register.json` and appends a per-claim "Red-team side" table to counterarguments.md: claim_contrary, reasons[].contrary and displaced contrary entries with stance, review_status and the review files whose contrary_reviews name them, a/b/c/d answer tallies over redteam_response and review-response structures (claim-level CL- items separately), findings without an answer type, wording_log counts and unrecognised shapes; counting rule and matrix columns unchanged (scratch-copy run byte-identical for evidence-register.json, claim-evidence-matrix.csv, bibliography.bib, search-log.jsonl, screening.csv, validation-report.md, assertionoutline.md; 460 links, 366 counted); self-check `tools/test_integrate_redteam.py`; the evidence register keeps role contrary out (report only)

## Phase 19: Red-team side in integrate.py

- [X] T051 Verify the T050 integrate.py extension on a scratch copy of docs/lab/paper (old vs new script on one snapshot: counted-link outputs byte-identical, counterarguments.md old text is an exact prefix) and run `python -I docs/lab/paper/tools/test_integrate_redteam.py` — done: identical outputs, prefix identical, self-check ok; integrate.py is not run in the repo (lead reruns it once all fixes land)

## Phase 20: Warrant joining clause (RP-002 FR-002, checklist review 2026-12-03)

- [X] T052 Add the FR-002 joining clause to the Warrant of docs/lab/paper/argument-nodes/C03.md (RP-002 T046, spec Checklist review 2026-12-03): "Jointly, R1 addresses R3's zero-shot failure; R2 and R4 add some steering and reproducibility." (from revised_claim and C03-R1..R4 argument_notes; review-round7-C03 suggested tying R3 to R1's measured need). Trims, no qualifier, concession or reviewed number removed: "Tested affect and tension settings" (word order), Warrant R4 tag "; X1" (X1 stays in Claim and Experiments), Qualifiers "seed evidence: trained models only", Response "narrowed (see Claim);" (scope restated by Claim), Experiments "byte-identical" ("repeats" dropped), "X3 (mixed)" for "(for and against)", "`energy` weak, thresholded". Six fields 273 -> 275 (RP-002 rule: six field lines, bold labels included; heading, bullet markers, Check excluded); Edges unchanged
- [X] T053 Update the node heading in spec.md (Clarifications), contracts/node.md and data-model.md from `## C03` to `### C03 (RP-120) - <title>` with a dated note (RP-002 T049)

## Phase 21: Joining-clause review (independent reviewer, 2026-12-03)

- [X] T054 Review the T052 joining clause against lit/C03.json (revised_claim; C03-R1..R4 revised_text, argument_note) and FR-002, and the T052 trims against review-round3..8-C03 node_review — done: clause rewritten as a plain sentence that says how the reasons reach the claim: "Jointly, the realiser keeps written constraints zero-shot LLMs miss (R1, R3), with some steering and reproducibility (R2, R4)." (R1 hold-by-construction, R3 zero-shot miss, R2 small-study steering, R4 replay from a recorded plan; nothing beyond Claim (final)); restored Warrant R4 "; X1" (review-round3-C03: repeatability for this engine comes from X1) and the Response's training-free axis ("narrowed to training-free realisers; ... never compared with them", review-round5/6-C03); to stay at 275: R3 "Only surface constraints are reliably checkable" (same content: key, harmony and sections excluded) and Experiments "(same build, input, seed, machine)". Six fields 275 by the RP-002 rule

## Phase 22: Convergence

- [X] T055 Update quickstart.md step 1: it counts the whole file with `split()` (288 today; FR-003/SC-001 use the RP-002 rule since T049) and checks labels `Final wording` and `Counterargument`, which the node no longer uses (`Claim (final)`, `Strongest counterargument`), so it prints False for two fields; replace with the RP-002 six-field count over the six current labels per SC-001 (contradicts) — done: quickstart step 1 now runs the RP-002 six-field count over the current labels (prints '6 275'), with a dated note on the old whole-file split() (288) and old labels; contracts/node.md item 2 states the RP-002 rule

## Phase 23: Convergence

- [x] T056 Add the Check line to the C03 node (it has none) in the recorded form "- **Check:** review-round8-C03 — pass; closed (adversarial-review.md, Round 2 (node checks))" (lead decision 2026-12-03), outside the word count, per rp-002 FR-007 and the umbrella contract (missing) — open: C03 node edits belong to the agent holding C03-C08 (lead) — done: Check line added to C03 (2026-12-03), word count unchanged (275)
