# Tasks: Argument node C01 (RP-118)

**Input**: specs/rp-118-c01-argument/ (spec.md, plan.md, research.md, data-model.md, contracts/c01-node.md, quickstart.md)
**Prerequisites**: Phase B, after RP-038..RP-041 are implemented and the lead says "proceed".
Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Create directory argument-nodes/ if missing (only C01.md is written there by this feature)

## Phase 2: Foundational
- [X] T002 [P] Collect the counted C01 links from claim-evidence-matrix.csv (rows starting `C01,`) into a trace table in the scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/trace-C01.md
- [X] T003 [P] Read the final C01 revised_claim, reason texts and argument notes from lit/C01.json (after RP-038..041) and the C01 section of counterarguments.md; add to the trace table
- [X] T004 [P] Read X1-X7 results and RQ labels in experiments.md; record X1 (72/72, 60/60; fixed build, input, seed, one machine) and X2 (tempo/key/metre tie, ceiling; genre 24/24 vs 6/24 exploratory, offline parser, no LLM path) in the trace table
- [X] T005 [P] Read revised claims of C02, C03, C07, C08, C15, C16, C17, C18, C20 in lit/C##.json and the provisional edges in argument-map.md (read only)

## Phase 3: User Story 1 - Reader sees why C01 holds and how far (P1)
Goal: six-field node in argument-nodes/C01.md. Independent test: quickstart.md steps 1-3.
- [X] T006 [US1] Write the heading `### C01 (RP-118) - Plan, then compile` and **Claim (final)** in argument-nodes/C01.md: two clauses per research.md D1 (primary: checkable targets and attribute adherence for general-purpose LLMs; secondary: repeatable realisation of a fixed plan and local edits), saying no more than lit/C01.json revised_claim
- [X] T007 [US1] Write **Warrant** in "C01, because R1 ...; R2 ...; R3 ...; R4 ..." form, stating that R1+R2 carry adherence and R3+R4 the secondary clause (research.md D2)
- [X] T008 [US1] Write **Qualifiers**: general-purpose LLMs; symbolic output; one 21-prompt preprint comparison (MuseCoco); no published compiler test; X1 scope (fixed build, input, seed, one machine)
- [X] T009 [US1] Write **Experiments**: X1 for (secondary clause) with numbers; X2 as limit (tie at ceiling, exploratory genre result, no LLM path); X3 (C03/C16), X4 (C07), X5 (C08), X6 (C13), X7 (C14) not bearing

## Phase 4: User Story 2 - Counterargument answered or conceded (P1)
Independent test: quickstart.md step 3 (counterargument traced to counterarguments.md C01).
- [X] T010 [US2] Write **Strongest counterargument** = the C01 entry of counterarguments.md (adherence from domain training: ChatMusician 99.6% parseable; Text2midi beats two-stage MuseCoco) and **Response**: rebut only in scope (general-purpose LLMs without music fine-tuning); concede fine-tuned models, the format cost (Tam et al.) and the missing compiler test

## Phase 5: User Story 3 - Edges explicit and non-circular (P2)
Independent test: quickstart.md step 3 and SC-004.
- [X] T011 [US3] Write **Edges** with relation (supports | depends on | qualifies) and one-line justification each, per research.md D5: confirm/revise/drop C01→C15, C16, C17, C18 (supports only where the target's revised claim relies on an explicit plan), C01 (secondary)→C20 supports, C03 relation, C07 qualifies, C02 sibling; mark each as confirmed | revised | dropped | new; no edge used as support in both directions
- [X] T012 [US3] Add `Open items` (outside the six fields): recommended split of C01 into adherence vs reproducibility/edit-locality; merged links pending re-review (named, not used as support); and `Check: pending (lead adversarial check)`

## Phase 6: Polish
- [X] T013 Count words of the six field bodies (quickstart step 2): <= 250, hard limit 275; trim if over
- [X] T014 Trace every factual statement to the trace table (matrix row, counterargument entry or X result); remove or fix any untraced statement; grep for music-quality wording (quickstart step 4)
- [X] T015 Confirm `git diff --stat argument-map.md` is empty and only argument-nodes/C01.md was created; report to the lead

## Dependencies
RP-038..RP-041 done → T001 → T002-T005 [P] → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014 → T015.

## Parallel opportunities
T002-T005 read different sources and can run together.

## Implementation strategy
MVP = US1 (claim, warrant, qualifiers, experiments), then US2 counterargument, US3 edges, then the word and trace
checks. One file written; no git writes.

## Phase 7: Convergence
Source: lit/review-round3-C01.json node_review and claim_wording, and the lead's round-3 decisions (2026-12-03).
Round-3 write scope adds the claim-level fields of lit/C01.json (revised_claim, counterargument, wording_log).
- [X] T016 Align lit/C01.json `revised_claim` with the node (one claim, two clauses: adherence via R1+R2; repeatable realisation (X1) and local edits via R3+R4) and mention NotaGen and GAD; append a wording_log entry per review claim_wording (contradicts)
- [X] T017 Replace the qualifier "counted R3 links are outside music" with the reviewer's qualifier ("R3's music link is one 11-run example with unstated settings") per review node_review issue 1 (contradicts)
- [X] T018 Add NotaGen to the counterargument field, described as attribute-conditioned, domain-trained and single-stage, close to the classifier ceiling, human scores still preferred per review node_review issue 2 (missing)
- [X] T019 Add Grammar-Aligned Decoding beside Tam et al. in the R2 cost concession per review node_review issue 3 (missing)
- [X] T020 Cite X1 in claim clause (b) per review node_review issue 4 (partial)
- [X] T021 Rewrite Open items (all five merges reviewed in round 3; NotaGen moved to the counterargument; red team RP-138 pending) per review node_review issue 6 (partial)
- [X] T022 Change the C15-C18 edge from "confirmed" to proposed, and the C02 edge to "same pillar (P1), no inferential edge; in MidiGenesis the typed plan carries the hierarchy (design)" per review node_review issue 7 and edge_c01_c02 (contradicts)
- [X] T023 Recount the six field bodies (<= 275 words, target 250) and re-trace every statement to the round-3 counted links per FR-002 and FR-004 (partial)

## Phase 8: Convergence

- [X] T024 Adapt the red team's proposed claim wording into lit/C01.json `revised_claim` (LLMs without music training; checkable targets and detectable malformed output; one small preprint; untested compiler; music-trained or verifier-trained direct generators can match or exceed; format cost; repeatability and edit locality argued elsewhere) and log it in `wording_log` per redteam proposed_claim_wording and lead rule 5 (contradicts)
- [X] T025 Rewrite the claim-level `counterargument` around the strongest counterargument (MusicConstraintBench/MusicRLVR 0.797 with no plan layer plus Text2midi): concede that adherence can come from checking plus training and state what the typed plan still adds only where evidenced per redteam strongest_counterargument and lead rule 2 (partial)
- [X] T026 Correct `gaps` (preservation is measured: 2609.34994; add MusicConstraintBench as the scoped-baseline measurement; record the R3/R4 replacement) per redteam R4 overstated_links and lead rule 3 (contradicts)
- [X] T027 Add a claim-level `redteam_response` summary (claim verdict narrow, adopted) beside the per-reason fields per lead rule 1 (missing)
- [X] T028 Rewrite the node's Claim, Warrant, Qualifiers and Strongest counterargument + Response for the new R3 (plan-level checking) and R4 (realisation by construction), answering MusicRLVR + Text2midi head-on; drop the two-clause (b) form; keep <= 275 words per lead rules 1-2 and FR-002 (contradicts)
- [X] T029 Update the node's Experiments and Edges: X1 moves with repeatability to C20 (proposal), X2 bears on the new R4 as limited evidence; drop "(b) supports C20" per lead rule 1 (partial)
- [X] T030 Rewrite the node's Open items: a per-finding red-team response summary (a/b/c/d), proposals to move repeatability to C20 and edit locality to C07 with the red team's wordings, no edits to other claims' files per lead rule 1 (missing)
- [X] T031 Recount the six fields (<= 275 words) and trace every statement to counted links after the red-team merges per FR-002 and FR-004 (partial)

## Phase 9: Convergence

- [X] T032 Shorten revised_claim to the review's proposed wording (numbers and concessions move to counterargument/qualifiers; two preprints; compiler untested; checking or verifier training raise adherence without a plan, incl. inference-time reranking 0.393) and log it in wording_log per review-round4 claim_wording (partial)
- [X] T033 Update the claim-level counterargument and gaps: Text2midi with correct key-agreement meaning and TB p = 0.1102; inference-time rerank 0.393; narrowed gaps for R3/R4 referencing the logged no-direct trails per review-round4 claim_wording and no_direct_search_review (partial)
- [X] T034 Rewrite the node: only counted links in the warrant, compiler "designed to" not achieved, mention the twelve-tone harness (comparative, mechanism not isolated), MusicRLVR answer weakened by Table 3, <= 275 words per review-round4 node_review (contradicts)
- [X] T035 Update Open items: new R3/R4 had no blind red team of their own (open item); explain the C17 edge (same pillar, not "enables" per argument-map); stale C01-R3 pointers in argument-map.md and experiments.md X1 for the lead per review-round4 node_review and displaced_reasons_review (partial)
- [X] T036 Add a wording_log entry for this round's corrections per review-round4 wording_log_review (missing)

## Phase 10: Convergence

- [X] T037 Align the node's Claim (final) word-for-word with lit/C01.json revised_claim (the JSON wording carries the concession) per review-round5 node_review (contradicts)
- [X] T038 Rewrite the node's Warrant and Response for the rescoped R3 (the plan is where a prose brief becomes explicit, checkable targets; Text2Score, MuseCoco text-to-attribute, nl2spec/NL2TL, marked pending re-review) so "plan makes prose briefs explicit targets" rests on R3's links; add the edge "C01 enables C06"; state the learned realisation gap as large for key and chords, small for tempo and metre (MuseCoco 92.71, 99.14); keep Text2midi to key; <= 275 words per review-round5 node_review and reason_tests (contradicts)
- [X] T039 Update the claim-level counterargument and gaps: "LLM-dependent properties" -> "properties not controlled by code alone", Table 6 true by design, per-field realiser gap, R3 rescoped (prose-to-targets) with the C06 edge, round-5 trails; add CL redteam_response items for the round-5 claim-level findings (cross-reason reuse of MusicConstraintBench/twelve-tone/MuseCoco stated) per review-round5 claim_wording and fixes_needed (partial)
- [X] T040 Update the node's Open items: round-5 applied; R3/R4 reworded need a blind red team before RP-118 closes; argument-map.md line 32 still cites C01-R3/X1 for deterministic compilation (lead to repoint); claim-evidence-matrix regeneration and verdict_proposed not applied by integrate.py (lead) per review-round5 node_review, redteam_needed and fixes_needed (partial)
- [X] T041 Run the never-break-counting check (every link has non-empty source_url, access "full_text", sha256) across all C01 reasons, adding source_url only where the cached PDF hash matches the stored cache_sha256, and report the rest per brief "Never break counting" and FR-004 (missing)

## Phase 11: Convergence

- [X] T042 Restore in the node's Experiments field X1 with its result (moves with repeatability to C20) and "X3-X7 do not bear", keeping the six fields within 275 words per FR-012 and FR-002 (partial)

## Phase 12: Convergence

- [X] T043 Narrow C01 revised_claim per redteam-C01-R3R4 claim_verdict "narrow" (advantage mainly on what direct writing gets structurally wrong: validity, metre, length, bar-level chords; plan-free LLM reads explicit key and metre as well; plan's brief-to-target fidelity lossy and unmeasured) with a wording_log entry per FR-006 (partial)
- [X] T044 Add claim-level redteam_response items CL-01... answering claim_verdict, strongest_counterargument, proposed_claim_wording, base rates and both must_answer questions with a/b/c/d `answer_type` codes per FR-006/FR-007 (missing)
- [X] T045 Update the C01 counterargument (ComposerX, LLM-only with the same GPT-5.1, key and metre 100% on valid outputs, key significantly above the plan route, valid ABC on only 50% of prompts) and gaps (brief-to-plan fidelity unmeasured) per review-round6 and FR-004 (partial)
- [X] T046 Rewrite argument-nodes/C01.md (<=275 words; Claim equals revised_claim; ComposerX counter; 33-78% LLM prose-to-spec range; R4 warrant scoped to MuseCoco and to metre/length/bar chords for general LLMs; drop "pending re-review"; weaken the C06 edge to "supplies one source of targets for C06 (non-inferential)"; keep X1/X2/X3-X7 and open items) per FR-001..FR-007 and FR-012 (partial)

## Phase 13: Convergence

- [X] T047 Revise revised_claim per review-round7 claim_wording (validity, bar-duration and bar-count bookkeeping; a plan-free LLM reads an explicitly requested key and time signature as well; drop bar-level chords), with wording_log and correction notes in counterargument_round5/wording_log for the 40.63% error per FR-006 (contradicts)
- [X] T048 Fix the claim counterargument (Text2Score formatting gap during generation, not the plan step), CL-R6-05 (scope error, not row offset) and the node (claim aligned, no chords, <=275 words by the round-6 method counting bullet markers) per FR-001/FR-002/FR-004 (contradicts)

## Phase 14: Convergence

- [X] T049 Fix the claim counterargument: "Text2Score's lower tempo match, which its authors compare with Midi-LLM, ..." and ComposerX "key and time signature" (also "on explicit key, time signature and tempo"); add CL-R8 items and a round-8 wording_log entry per review-round8-C01 and FR-004 (contradicts)
- [X] T050 Remove the stale argument-map line-32 open item from the node and the gaps text; keep the node at <=275 words with Claim equal to revised_claim per FR-002/FR-008 (partial)

## Phase 15: Convergence (RP-002 FR-002 joining clause, 2026-12-03)

- [X] T051 Add a joining clause to the C01 Warrant in docs/lab/paper/argument-nodes/C01.md saying how R1-R4 together reach the claim: "Jointly, R1 gives the gap; R2 and R4 confine it to structure; R3 bounds plan fidelity." (R1 adherence gap; R2 validity and R4 bar-duration/length bookkeeping = 'mainly where direct writing fails structurally'; R3 lossy translation = 'brief-to-target fidelity is lossy and unmeasured'); nothing stronger than Claim (final), no new facts, per specs/rp-002-argument-nodes/spec.md FR-002 and its 'Checklist review 2026-12-03' clarification (missing)
- [X] T052 Keep the six fields <= 275 words by the RP-002 count (node_words.py): trimmed 'and' to ';' in R4 and 'Not bearing: X3 (C03, C16), X4 (C07), X5 (C08), X6 (C13), X7 (C14)' to 'Not bearing: X3-X7' (the mapping is in the other nodes' Experiments fields); 269 -> 274 (partial)

## Phase 16: Joining-clause review (independent reviewer, 2026-12-03)

**Goal**: the Warrant's joining clause follows from the four reasons in lit/C01.json (revised_claim, revised_text, argument_note), adds no fact, is no stronger than Claim (final), says how the reasons together reach the claim (RP-002 FR-002) and reads as a plain sentence. **Independent test**: the clause below is in the node; six fields <= 275 by the RP-002 rule.

- [X] T053 Node Warrant joining clause: "Jointly: R1 gives the gap, R2/R4 confine it to structure, R3 bounds plan fidelity." -> "Jointly, R2 and R4 place R1's gap in structure; R3 exposes lossy plan fidelity." (round 6 reframed R3 to exposure for correction, so "bounds" overstated it; 14 words, word-neutral; node 275) — done
- [X] T054 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done

## Phase 17: Convergence

- [X] T055 Bring spec.md (Clarifications "two-clause structure (adherence via R1+R2; repeatable realisation and local edits via R3+R4)", the X1 "secondary clause" answer, US1/AC2, US2 "domain-training alternative") and contracts/c01-node.md items 2-5 (R3+R4 secondary clause, single 21-prompt comparison, X1 scope qualifier, domain-training counterargument, X1 "for, secondary clause") into line with the reviewed node with a dated note: since round 6 R3 is plan exposure for correction, R4 bar bookkeeping, old R3/R4 displaced to C20/C07, X1 bears on C20 and the counterargument is ComposerX/verifier training, per spec Edge Cases (re-review changes the wording) and contracts/c01-node.md items 2-5 (contradicts) — done: spec.md Clarifications got a dated 2026-12-03 supersession note (R3 plan exposure, R4 bar bookkeeping, old R3/R4 displaced to C20/C07, no secondary clause, X1 bears on C20, ComposerX/verifier-training counterargument); X1 answer, US1/AC2 and US2 annotated; contracts/c01-node.md items 2-5 rewritten to the reviewed node with a dated note

## Phase 18: Node Check line and edge status (RP-002 T057, T042; 2026-12-03)

- [X] T056 Node Check line (outside the word count): "**Check:** pending (lead adversarial check)." -> "**Check:** review-round8-C01 — pass; closed (adversarial-review.md, Round 2 (node checks)).", from docs/lab/paper/adversarial-review.md "Round 2 (node checks)" — done

## Phase 19: Compiler wording (RP-002 T060b; 2026-12-03)

**Goal**: the Claim's "the compiler is untested" read against manuscript Table 2, where MGL compilation is tested (tested-repo, X1, X5). lit/C01.json (revised_claim history, R4 note "compiler advantage untested", counterargument "a compiler sets these by construction, untested") shows the meaning is the compiler's advantage over direct writing, not compilation itself. **Independent test**: node wording below; six fields <= 275 by the RP-002 rule.

- [X] T058 Node Claim (final): "the compiler is untested" -> "the compiler's advantage is untested" (+1 word); offset by Warrant R3 "a plan exposes the lossy prose-to-targets translation" -> "a plan exposes lossy prose-to-targets translation" (article only; "lossy" kept; no qualifier or number removed); node 275 — done
- [X] T059 Run the RP-002 word count and `python -I scripts/quality_gate.py scan` — done

## Phase 20: Convergence

- [X] T060 Align lit/C01.json revised_claim "the compiler itself is untested" with the node's "the compiler's advantage is untested" (T058; compilation is tested per manuscript Table 2, X1, X5) and log it in wording_log, so Claim (final) says no more than revised_claim, per contracts/c01-node.md item 1 (partial) — done: lit/C01.json live fields aligned with a wording_log entry (lead, 2026-12-03)

## Phase 21: Convergence

- [X] T061 Amend FR-006 (counterargument = register entry) and FR-013 (one claim with two clauses recorded under Open items) with dated notes matching the reviewed node: the counterargument is ComposerX plus verifier training, and the old R3/R4 were displaced to C20/C07 (Open items "Proposals"), per FR-006 and FR-013 (contradicts) — done: dated notes added to FR-006 and FR-013 in spec.md
