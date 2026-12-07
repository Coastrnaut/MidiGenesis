# Tasks: Evidence C14-R2 (RP-091)

**Input**: Design documents from `specs/rp-091-c14-r2-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-090 T012; all C14 evidence features edit `docs/lab/paper/evidence/literature/C14.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Re-read `docs/lab/paper/evidence/literature/C14.json`, snapshot it to the scratchpad `sk-c14/C14.before-rp091.json`, confirm it parses, and re-derive the C14-R2 baseline (Akhter direct, Freitas and Guimaraes, Kapoor counted; contrary Akhter Sec 2.4 and Allmendinger et al.)
- [X] T002 [P] Recompute sha256 of `docs/pdf/arxiv-2202.03728.pdf`, `docs/pdf/emmerich2018-natcomp.pdf`, `docs/pdf/arxiv-2209.11379.pdf`, `docs/pdf/pmlr-v119-zhang20i.pdf` and compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-eval/C14-X7-context.json` and `docs/lab/paper/evidence/literature/candidates/scout-contra/C14.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref 10.1145/3514233 and OpenAlex W4221016682 (Chen and Li); Crossref 10.1007/s11047-018-9685-y and OpenAlex W2807637204 (Emmerich and Deutz); Crossref/OpenAlex 10.52202/068431-0988 and arXiv 2209.11379 (Xin et al.); PMLR v119 page and OpenAlex search for arXiv 2006.04655 (Golovin and Zhang); log each query in `docs/lab/paper/evidence/literature/search-log-C14.jsonl` with notes starting "RP-091 C14-R2"

## Phase 3: User Story 2 - Scalarization counterevidence merged and answered (P1)

**Goal**: two contrary entries verified and merged or dropped. **Independent test**: quickstart steps 1-2.

- [X] T004 [US2] Read the Xin et al. locator (Abstract; Sec 2; Sec 4) and the Golovin and Zhang locator (Abstract; Sec 1) with `pdftotext`; confirm the findings (swept scalarization matches specialized optimizers; random hypervolume scalarizations recover the front) and record their settings (training-time weighting; Bayesian optimization); edge cases: Xin et al.'s bearing is limited to "a weight sweep can stand in for Pareto selection in the convex case", and an arXiv and published version of one study are recorded once with both IDs (published preferred, version read stated)
- [X] T005 [US2] For each passing contrary candidate: append to C14-R2 `contrary` in `docs/lab/paper/evidence/literature/C14.json` with all fields kept, `"revision": 3`, `"merged_from": "scout-contra"`, `"music_domain": false`, empty `openalex` filled only with the resolved ID; Xin et al.'s convex-case limit appended to the end of its `bearing` (never replacing scout text); arXiv/published versions recorded once with both IDs; skip a work_key already present
- [X] T006 [US2] Write one row per contrary candidate to `docs/lab/paper/evidence/literature/screening-C14.csv` (stage full_text, decision include|exclude, reason, claim_reason C14-R2)

## Phase 4: User Story 1 - Set-versus-point reason gains independent support (P2)

**Goal**: two supporting links verified and merged or dropped. **Independent test**: quickstart steps 1-2.

- [X] T007 [US1] Read the Chen and Li locator (Abstract; Sec 1 RQ findings, pp. 4-5; Sec 5.1, p. 18; Sec 5.2, pp. 21-24) and the Emmerich and Deutz locator (linear scalarization and Fig. 3, PDF p. 7); confirm the 604-comparison / up-to-77% result and the non-convexity statement
- [X] T008 [US1] For each passing supporting candidate: append to C14-R2 `links` in `docs/lab/paper/evidence/literature/C14.json` with all fields kept, `"revision": 3`, `"merged_from": "scout-eval"`, `"music_domain": false`; append to the end of Emmerich and Deutz's `entailment` that it corroborates Akhter's mechanism rather than adding an independent finding (keep the scout text; analyze M1); skip duplicates
- [X] T009 [US1] Write one row per supporting candidate to `docs/lab/paper/evidence/literature/screening-C14.csv` (claim_reason C14-R2)

## Phase 5: User Story 3 - X7 stated honestly (P1)

**Goal**: note answers the objections and states X7. **Independent test**: quickstart step 3.

- [X] T010 [US3] Rewrite C14-R2 `argument_note` in `docs/lab/paper/evidence/literature/C14.json`: at most 4 sentences; Akhter (and Emmerich and Deutz, unreviewed) give the non-convexity result, Freitas and Guimaraes the music trade-off set, Kapoor the first conjunct only, Chen and Li (unreviewed) an empirical Pareto-versus-weighted comparison; answer Xin et al. and Golovin and Zhang by scope (one fixed weighting versus a sweep or randomized family); state X7 (median 8 of 10 nondominated, expected with 5 objectives on a pool of 10; 0.68 vs random 0.70; near-zero correlations, median |rho| <= 0.22, read as neither conflict nor agreement) as the paper's own counterevidence; quotes under 15 words

## Phase 6: Polish

- [X] T011 Run quickstart.md steps 1-4 and the checks in `specs/rp-091-c14-r2-evidence/contracts/reason-evidence.md`; confirm C14-R1, R3, R4 and claim-level fields are byte-identical to the T001 snapshot
- [X] T012 Record the outcome (merged or dropped per candidate; counted 3; direct 1 with the Akhter label flag) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-090 T012 → T001 → T002, T003 (parallel) → US2 (T004-T006) → US1 (T007-T009) → US3 (T010) → T011-T012. RP-092
starts after T011.

## Parallel example

T002 and T003 touch different resources; T004 and T007 read different PDFs and may run in parallel; writes to
`lit/C14.json` are sequential.

## Implementation strategy

MVP = US2 (the strongest objections recorded). US1 adds support; US3 closes the reason with the honest note.

## Phase 7: Convergence

- [X] T013 Correct the Chen and Li (doi:10.1145/3514233) `finding` to "In 540 two-objective cases on 30 systems (of 604 cases on 38), NSGA-II-based Pareto search beat its best weighted-sum counterpart, judged by the weighted score, in 77% (70% significant)" and set `status` partial (search quality under the weights, not trade-off retention) per review-round3-C14.json worker_field_fixes (contradicts)
- [X] T014 Fix the Emmerich and Deutz (doi:10.1007/s11047-018-9685-y) `locator` to "Sec 4.1, Proposition 9 and Fig. 2 (article p. 591, PDF p. 7); Fig. 3 (Chebychev)" and mark it countable (supports, indirect) per review-round3-C14.json (partial)
- [X] T015 Set directness per the C14 rule: Akhter et al. (arxiv:2405.01480) direct -> indirect; Freitas and Guimaraes (R2) indirect -> direct for the first conjunct only; Kapoor et al. (arxiv:2407.01502) indirect -> direct (first conjunct only), each with a `directness_note` per review-round3-C14.json totals.directness_changed (contradicts)
- [X] T016 Add to the Golovin and Zhang contrary entry the nuance that the method still returns the set of evaluated points scored by hypervolume per review-round3-C14.json contrary_reviews (partial)
- [X] T017 Rewrite C14-R2 `argument_note` with the review's replacements (Emmerich and Deutz Proposition 9/Fig. 2 and Chebyshev; Chen and Li partial clause; drop "unreviewed" for Xin et al. and Golovin and Zhang; Golovin set nuance; X7 "nearly unrelated objectives (median |rho| <= 0.22; strongest pair weakly negative)"); stop reading conflict from 0.68 vs 0.70; <= 4 sentences; bump `argument_note_revision` per FR-007 (contradicts)
- [X] T018 Validate `docs/lab/paper/evidence/literature/C14.json` parses and that only C14-R2 changed in this phase per FR-010 (partial)

## Phase 8: Convergence

- [X] T019 Append to the Chen and Li (doi:10.1145/3514233) `limitations` a round-3 correction that 77% is the NSGA-II win rate on the 540 two-objective cases (421/540; 377 significant, 70%), not a maximum across all 604, so the earlier worker gloss is superseded per review-round3-C14.json worker_field_fixes (contradicts)

## Phase 9: Convergence

- [X] T020 Verify Kurin et al. 2022, Jakob and Blume 2014 and Royer et al. 2023 yourself (identity, sha256, locator) and add each as a C14-R2 `contrary` entry (merged_from "redteam-RP-151", revision 3, awaiting re-review) per redteam-C14.json R2 audit.missed_contrary (missing)
- [X] T021 Verify Hu et al. 2023 (doi:10.52202/075280-2106) and add it as a C14-R2 link (supports the second conjunct; indirect under both rules) with the same merge fields per R2 audit.missed_support (missing)
- [X] T022 Concede in C14-R2 `revised_text` with the red team's proposed wording (fixed weighted sum misses non-convex and balanced interior points, Hu; conceded: sweeps or tuned scalarization matched Pareto-seeking optimizers, Xin and Kurin; Chebyshev reaches non-convex points; a five-objective front needs hundreds of points, Jakob and Blume), set status conceded-narrowed, log in `wording_log` per R2 verdict concede (contradicts)
- [X] T023 Resolve the Kapoor dual use: restrict the R2 link to the first conjunct and record in its `limitations` that the same figure (R1 contrary) shows simple baselines dominating, per R2 cherry_picking (partial)
- [X] T024 Add `directness_music_rule` to every C14-R2 link (Akhter round-2 label direct flagged as a label error under either rule) per R2 directness_disputes (partial)
- [X] T025 Rewrite C14-R2 `argument_note` to concede the practical-equivalence replications, the front-density cost and answer must_answer (with pools of ten and five objectives nothing is shown to be retained that a few weightings or a Chebyshev score would not), <= 4 sentences, bump revision per FR-007 (missing)
- [X] T026 Add `redteam_response` to C14-R2 answering every audit item, verdict, must_answer and base_rate_comment (Chen and Li in node warrant already removed in round 3) (missing)
- [X] T027 Validate C14.json parses and only C14-R2 changed per FR-010 (partial)

## Phase 10: Convergence

- [X] T028 Append screening rows (stage full_text; include as contrary or link; reason "RP-091: red team RP-151 ...") for Kurin et al. 2022, Jakob and Blume 2014, Royer et al. 2023 and Hu et al. 2023 to `docs/lab/paper/evidence/literature/screening-C14.csv` (claim_reason C14-R2) per FR-009 (missing)

## Phase 11: Convergence

- [X] T029 Set the Hu et al. 2023 (doi:10.52202/075280-2106) `counterevidence` to "Sec 4.2 and App. D.3: randomizing between two scalarized models convexifies the region so scalarization traces the whole front, and the MGDA solutions become dominated"; delete "even where the front is reachable" from `entailment`; describe the mechanism as "unsupported points of a non-convex front, including balanced interior ones"; set `review_status` reviewed round 4 (supports, indirect) per FR-003 and review-round4-C14.json links[] (contradicts)
- [X] T030 Set C14-R2 `status` to "narrowed" (schema vocabulary) and keep the concession in `note` and `redteam_response` per review-round4-C14.json status_review (contradicts)
- [X] T031 Rewrite the Hu mechanism in C14-R2 `revised_text` as unsupported points of a non-convex front, including balanced interior ones (one mechanism), per review-round4-C14.json links[] (contradicts)
- [X] T032 Kurin et al. (doi:10.52202/068431-0884) contrary: "independent replication of Xin et al." -> "concurrent independent study"; add that both arms return one trained model judged by averaged metrics, so it says nothing about retaining a set, per review-round4-C14.json contrary_reviews (partial)
- [X] T033 Jakob and Blume (doi:10.3390/a7010166) contrary: method -> "Conceptual comparison with a support-point count"; bearing adds that CWS is a weighted sum with epsilon-type constraints compared against a cascaded weighted sum and its advantage is optimization cost, not applicable to ranking a pool of ten, per review-round4-C14.json contrary_reviews (partial)
- [X] T034 Royer et al. (doi:10.52202/075280-0740) contrary: add locator "Sec 5, Tables 1-2 (pp. 8-9)" and the finding that PBT-tuned weights beat all MTO methods on DomainNet and tied the best on CelebA by average accuracy, per review-round4-C14.json contrary_reviews (partial)
- [X] T035 Apply the two C14-R2 `argument_note` replacements (Hu: theory and a 3-task experiment, full sweep still misses balanced interior points of a non-convex front, randomizing recovers them; "matched Pareto-seeking optimizers in training, each returning one model judged by averaged metrics"); <= 4 sentences; bump revision per FR-007 (contradicts)
- [X] T036 Correct RT2-03 ("in training", one model each, averaged metrics) and RT2-06 (Hu counterevidence Sec 4.2/App. D.3 recorded) in C14-R2 `redteam_response` per review-round4-C14.json redteam_answers_review (contradicts)
- [X] T037 Fill `music_domain` on every C14-R2 link and contrary entry where missing and recompute `directness_music_rule` (direct only if music_domain and directness == "direct") per FR-002 and review-round4-C14.json directness_rule_review (partial)

## Phase 12: Convergence

- [X] T038 Update the `docs/lab/paper/evidence/literature/screening-C14.csv` rows for Hu et al. 2023 (reviewed round 4, countable, unsupported points of a non-convex front) and Kurin et al. 2022 (in training; one model per arm; concurrent independent study) to match the round-4 C14.json state per FR-009 (partial)

## Phase 13: Convergence

- [X] T039 Royer et al. (doi:10.52202/075280-0740) contrary: replace the CelebA clause with "PBT-tuned weights beat all MTO methods on DomainNet; on CelebA differences were very narrow, with PB2-tuned weights and CAGrad best and comparable (PBT 91.21 below CAGrad 91.27 and uniform 91.23)"; locator pages Sec 5 and Table 1 p. 9, Table 2 p. 10; `verification` adds Sec 5 Tables 1-2 and Sec 6 per review-round5-C14.json contrary_reviews (contradicts)
- [X] T040 Jakob and Blume (doi:10.3390/a7010166) contrary: delete "which describes per-brief ranking" from `bearing`/`entailment` and add Sec 4.3.3 (pp. 181-182) to `locator` per review-round5-C14.json contrary_reviews (contradicts)
- [X] T041 Kurin et al. (doi:10.52202/068431-0884) contrary: "plain sum of task losses" -> "unitary scalarization with standard regularization" in `finding` per review-round5-C14.json contrary_reviews (partial)
- [X] T042 Hu et al. (doi:10.52202/075280-2106) link: refresh stale `status` (drop "awaiting re-review": reviewed, supports, indirect, countable) and add Sec 4.1-4.2 and App. D.3 to `verification` per review-round5-C14.json links[] (partial)
- [X] T043 RT2-01 in C14-R2 `redteam_response`: status field is "narrowed"; concede is the red-team verdict, per review-round5-C14.json redteam_answers_review (partial)

## Phase 14: Convergence

- [X] T044 RT2-05 (Royer et al., doi:10.52202/075280-0740) in C14-R2 `redteam_response`: add to the answer that Sec 5 Tables 1-2 (pp. 9-10) and Sec 6 were read in round 5 (CelebA: PB2-tuned weights and CAGrad best and comparable, PBT below uniform) per review-round6-C14.json redteam_answers_review (partial)
- [X] T045 RT2-04 (Jakob and Blume, doi:10.3390/a7010166) in C14-R2 `redteam_response`: add Sec 4.3.3 (journal p. 181) to the sections read per review-round6-C14.json redteam_answers_review (partial)
- [X] T046 Optional precision: Royer et al. contrary `finding` notes GradDrop also averages 91.27 on CelebA (Table 2), re-read in the cached PDF; add a C14 `review_response` item for the round-6 findings per review-round6-C14.json contrary_reviews (partial)
