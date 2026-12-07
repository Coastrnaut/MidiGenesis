# Tasks: Evidence C14-R1 (RP-090)

**Input**: Design documents from `specs/rp-090-c14-r1-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: RP-090 runs first of the four C14 evidence features; all edit `docs/lab/paper/evidence/literature/C14.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Re-read `docs/lab/paper/evidence/literature/C14.json` (updated by 560379dd and possibly by another agent), snapshot it to the scratchpad `sk-c14/C14.before-rp090.json` (not in the repository), confirm it parses, and re-derive the C14-R1 baseline (links; counted per `docs/lab/paper/claim-evidence-matrix.csv`: Freitas and Guimaraes, Jaques et al.; Cideron partial)
- [X] T002 [P] Recompute sha256 of `docs/pdf/scirea2017-metacompose-gpem.pdf`, `docs/pdf/arxiv-2511.17879.pdf`, `docs/pdf/arxiv-1811.02549.pdf` and compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-eval/C14-R1.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref DOI 10.1007/s10710-017-9307-y and OpenAlex W2621854987 (MetaCompose); OpenAlex W4416815079 and arXiv 2511.17879 (Wu et al.); OpenAlex search for arXiv 1811.02549 (Caccia et al.); OpenAlex only with the bearer header and `select=`; append each query to `docs/lab/paper/evidence/literature/search-log-C14.jsonl` as {date, source, query, filters, returned, examined, notes} with notes starting "RP-090 C14-R1"

## Phase 3: User Story 1 - Conflict reason gains music-domain support (P1)

**Goal**: verified candidates merged with revision 3. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Read the MetaCompose locator (Abstract; Sec 3.1, manuscript p. 7; Sec 5.2, pp. 13-14) with `pdftotext` and confirm the finding (three music-theory objectives, partially conflicting, Pareto front kept); note that conflict is asserted by design, not measured
- [X] T005 [US1] Read the Wu et al. locator (Sec 1 and Fig. 1, pp. 1-2; Tables 1-2, p. 15) and confirm that coherence-only optimization collapsed chord diversity and that adding a realism term improved both
- [X] T006 [US1] Read the Caccia et al. locator (Sec 1, p. 2; Sec 3 and Fig. 1, pp. 3-4) and confirm the temperature quality-diversity trade-off
- [X] T007 [US1] For each candidate passing T002-T006: append it to C14-R1 `links` in `docs/lab/paper/evidence/literature/C14.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-eval"`, `"music_domain"` (true for MetaCompose and Wu et al., false for Caccia et al.); skip a work_key already present; for a failing candidate do not merge
- [X] T008 [US1] Write one row per candidate to `docs/lab/paper/evidence/literature/screening-C14.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C14-R1)
- [X] T009 [US1] (Not triggered: MetaCompose and Wu et al. verified as direct.) If no direct candidate (MetaCompose, Wu et al.) passed, run >= 6 direct queries across >= 2 sources, log them tagged RP-090, and add a one-line `no_direct_search` to C14-R1 in `docs/lab/paper/evidence/literature/C14.json`

## Phase 4: User Story 3 - Partial or method-dependent conflict at real strength (P2)

**Goal**: limits recorded in the merged entries. **Independent test**: fields of each merged entry.

- [X] T010 [US3] In the merged entries of `docs/lab/paper/evidence/literature/C14.json`, make sure `limitations` states "conflict asserted by design, not measured" (MetaCompose), `counterevidence` states the combined-reward result (Wu et al.) and Caccia et al. is marked as a set-level trade-off like Cideron; keep each scout's text and only append a narrowing sentence to the end of `entailment` or `limitations`, never replace it (analyze M1); change no other field

## Phase 5: User Story 2 - X7 stated honestly (P1)

**Goal**: note follows from counted or merged links and concedes X7. **Independent test**: quickstart step 3.

- [X] T011 [US2] Rewrite C14-R1 `argument_note` in `docs/lab/paper/evidence/literature/C14.json`: at most 4 sentences; Freitas and Guimaraes and Jaques et al. carry the reason, MetaCompose and Wu et al. (unreviewed) add symbolic-music cases; Caccia and Cideron are set-level only; concede joint optima (Akhter), method-dependent conflict (Wu's combined reward) and X7 as the paper's own counterevidence, reported as numbers only (near-zero correlations, median |rho| <= 0.22, read as neither conflict nor agreement; median 8 of 10 nondominated, expected with 5 objectives on a pool of 10) (analyze M2), not a link; quotes under 15 words

## Phase 6: Polish

- [X] T012 Run quickstart.md steps 1-5 and the checks in `specs/rp-090-c14-r1-evidence/contracts/reason-evidence.md`; confirm reasons C14-R2..R4 and claim-level fields are byte-identical to the T001 snapshot
- [X] T013 Record the outcome (merged or dropped per candidate; counted 2; awaiting re-review count; direct candidates) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001 → T002, T003 (parallel) → US1 (T004-T009) → US3 (T010) → US2 (T011) → T012-T013. RP-091 starts after T012.
US3 runs before US2 because the note depends on the recorded limits.

## Parallel example

T002 (hashes) and T003 (registry lookups) touch different resources; T004-T006 read different PDFs and may run in
parallel; all writes to `lit/C14.json` are sequential.

## Implementation strategy

MVP = US1 (the new music-domain evidence). US3 records limits; US2 closes the reason with the honest note.

## Phase 7: Convergence

- [X] T014 Set `status` of the MetaCompose link (doi:10.1007/s10710-017-9307-y) in `docs/lab/paper/evidence/literature/C14.json` to partial per review-round3-C14.json (conflict asserted from the general MOO definition, not measured; not counted) per FR-001/FR-007 (partial)
- [X] T015 Replace the Wu et al. (arxiv:2511.17879) `finding` opening "Optimizing a harmonic-coherence reward alone" with "Optimizing a KL-regularized harmonic-coherence reward" (Eq. 4; Vendi 29.49 to 20.97 test, 16.40 to 8.42 OOD, Table 1), set `status` partial (set-level diversity across training methods, like Cideron), keep the independence note (Jaques co-author) per review-round3-C14.json worker_field_fixes (contradicts)
- [X] T016 Set `status` of Caccia et al. (arxiv:1811.02549) to partial (set-level trade-off across sampling settings; Fig. 1 simulated) per review-round3-C14.json (partial)
- [X] T017 Set Jaques et al. (arxiv:1611.02796) `directness` to direct under the stated C14 rule with a `directness_note` per review-round3-C14.json totals.directness_changed (partial)
- [X] T018 Reword the X7 contrary entry `finding`/`bearing` to "nearly unrelated, one pair weakly negative" (median |rho| <= 0.22; chord-tone vs groove median rho -0.22, post hoc 95% -0.29 to -0.13) per review-round3-C14.json contrary_reviews (partial)
- [X] T019 Replace C14-R1 `revised_text` with claim_wording.r1_revised_text_proposed and log it in `wording_log` citing review-round3-C14.json per FR-007 (contradicts)
- [X] T020 Replace the middle and X7 sentences of C14-R1 `argument_note` with the review's replacement sentences (MetaCompose, Wu, Caccia, Cideron partial; X7 nearly unrelated, one pair weakly negative); keep <= 4 sentences; bump `argument_note_revision` per FR-007/SC-004 (contradicts)
- [X] T021 Validate `docs/lab/paper/evidence/literature/C14.json` parses (indent=1, UTF-8, LF) and that C14-R2..R4 are untouched by this phase per FR-010 (partial)

## Phase 8: Convergence

- [X] T022 Verify Yang et al. 2025 (doi:10.52202/085713-3757) and Astolfi et al. 2024 (arxiv:2406.10429) yourself (Crossref/DataCite identity, sha256 of docs/pdf copy, locator read) and add each as a C14-R1 `contrary` entry with `merged_from: "redteam-RP-151"`, `revision: 3`, `review_status: "awaiting re-review"` per redteam-C14.json R1 audit.missed_contrary (missing)
- [X] T023 Narrow C14-R1 `revised_text` to the red team's per-pair wording (some pairs conflict, others improve together; conflict must be measured per pair on the candidates ranked; X7 nearly unrelated) and log it in `wording_log` citing RP-151; set reason `status` narrowed per redteam-C14.json R1 verdict (contradicts)
- [X] T024 Record on the Caccia et al. (arxiv:1811.02549) link that its measured result (MLE dominated GANs along the whole temperature curve) is partly contrary (trade-offs between systems can vanish), in `counterevidence` per redteam R1 cherry_picking (partial)
- [X] T025 Add `directness_music_rule` to every C14-R1 link (music-only convention vs C14 rule) so directness is reported under both rules, noting Cideron is direct only for music generation broadly (audio, set-level) per redteam R1 directness_disputes (partial)
- [X] T026 Update C14-R1 `argument_note` to concede that conflict is pair-specific (Yang; Astolfi) and answer the must_answer (no evidence in MidiGenesis's objective set justifies a Pareto layer; measure conflict per pair first and apply Pareto only to conflicting pairs), <= 4 sentences, bump revision per FR-007 (missing)
- [X] T027 Add `redteam_response` to C14-R1 ({source, verdict, applied_by, date, responses[{id, finding, answer_type, answer, evidence}]}) answering every R1 audit item, the verdict, must_answer and base_rate_comment (incl. the Wu "coherence-only" remnant, already corrected in round 3) per the brief (missing)
- [X] T028 Validate `docs/lab/paper/evidence/literature/C14.json` parses and only C14-R1 changed in this phase per FR-010 (partial)

## Phase 9: Convergence

- [X] T029 Append screening rows (stage full_text; include as contrary; reason "RP-090: red team RP-151 ...") for Yang et al. 2025 and Astolfi et al. 2024 to `docs/lab/paper/evidence/literature/screening-C14.csv` (claim_reason C14-R1) per FR-009 (missing)

## Phase 10: Convergence

- [X] T030 Set the Yang et al. 2025 (doi:10.52202/085713-3757) C14-R1 contrary `directness` to direct under the C14 rule (objective relations measured on LLM outputs across training configurations, consistent with Astolfi and Cideron), with a `directness_note`, per FR-002 and review-round4-C14.json worker_field_fixes (contradicts)
- [X] T031 Fix the Astolfi et al. 2024 (arxiv:2406.10429) C14-R1 contrary `locator` to "Abstract (p. 1); Sec 3.1 \"Consistency-realism\" paragraph and Fig. 1 (pp. 6-7)" and its `verification` note (Sec 3.1, not Sec 4) per FR-003 and review-round4-C14.json contrary_reviews (contradicts)
- [X] T032 Fill `music_domain` (verified from title and method) on every C14-R1 link and contrary entry where missing and recompute `directness_music_rule` as direct only if music_domain and directness == "direct" per FR-002 and review-round4-C14.json directness_rule_review (partial)
- [X] T033 Add to the C14-R1 `argument_note` that Yang's and Astolfi's relations are between training or sampling configurations, not among ranked candidates, so they bound the reason only by analogy; <= 4 sentences; bump `argument_note_revision` per FR-007 and review-round4-C14.json argument_notes (partial)
- [X] T034 Correct the Astolfi et al. limitation: the LDM family is external and only PerCo is from the authors' group, per FR-003 and review-round4-C14.json contrary_reviews (partial)

## Phase 11: Convergence

- [X] T035 Add to the C14-R1 `argument_note` the reviewer's sentence (two counted links show musical objective pairs can conflict, one constructed by design, one across training configurations; neither measures conflict among the candidates being ranked, so "measure conflict per pair" is an inference from the pair-specific contrary results and X7); keep R1 at >= 2 counted links; <= 4 sentences; bump revision per FR-007 and review-round5-C14.json r1_why_test (contradicts)
- [X] T036 Correct RT1-03 in C14-R1 `redteam_response`: Yang et al. was reviewed in round 4 (no longer awaiting re-review) per review-round5-C14.json redteam_answers_review (partial)
- [X] T037 Add PerCo (the I-T2I compression model) to the Astolfi et al. R1 contrary `method` per review-round5-C14.json contrary_reviews (partial)
