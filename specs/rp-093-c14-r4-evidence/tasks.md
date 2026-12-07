# Tasks: Evidence C14-R4 (RP-093)

**Input**: Design documents from `specs/rp-093-c14-r4-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-092 T011, last of the four C14 evidence features (sequential edits of `docs/lab/paper/evidence/literature/C14.json`).
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Re-read `docs/lab/paper/evidence/literature/C14.json`, snapshot it to the scratchpad `sk-c14/C14.before-rp093.json`, confirm it parses, and re-derive the C14-R4 baseline (Le Digabel and Wild, Sterne et al., Gelbart et al. counted, all indirect; contrary empty)
- [X] T002 [P] Recompute sha256 of `docs/pdf/arxiv-2504.08721.pdf`, `docs/pdf/shadbahr2023-commmed.pdf`, `docs/pdf/emmanuel2021-jbigdata.pdf` and compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-eval/C14-R4.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref 10.2514/6.2024-4401 and OpenAlex W4391949467 with a title/author match to arXiv 2504.08721 (Bussemaker et al.); Crossref 10.1038/s43856-023-00356-z and OpenAlex W4387407668 (Shadbahr et al.); Crossref 10.1186/s40537-021-00516-9 and OpenAlex W3170657538 (Emmanuel et al.); log each query in `docs/lab/paper/evidence/literature/search-log-C14.jsonl` with notes starting "RP-093 C14-R4"

## Phase 3: User Story 1 - Multi-objective failed-evaluation link (P1)

**Goal**: candidates verified and merged or dropped. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Read the Bussemaker et al. locator (Abstract; Sec III, pp. 7-8; Table 4, p. 11) and the Shadbahr et al. locator (Abstract; Results and summary, pp. 1-2) with `pdftotext`; confirm that the handling of failed or missing values changed results (regret, classifier performance, interpretation)
- [X] T005 [US1] Read the Emmanuel et al. locator (missingness mechanisms and deletion, pp. 3-5) and decide: merge only if it states a finding beyond Sterne et al. (for example pairwise deletion yielding inconsistent correlation matrices); otherwise drop as redundant
- [X] T006 [US1] For each passing candidate: append to C14-R4 `links` in `docs/lab/paper/evidence/literature/C14.json` with all fields kept, `"revision": 3`, `"merged_from": "scout-eval"`, `"music_domain": false`; if Shadbahr et al.'s scout entailment does not already say so, append that its support is limited to "how unknown values are filled changes downstream results" (never replace scout text); skip duplicates
- [X] T007 [US1] Write one row per candidate to `docs/lab/paper/evidence/literature/screening-C14.csv` (stage full_text, decision include|exclude, reason incl. "redundant with Sterne et al." if dropped, claim_reason C14-R4)

## Phase 4: User Story 2 - Missing direct evidence closed honestly (P1)

**Goal**: direct link or no-direct closure, plus a logged contrary search. **Independent test**: quickstart step 3.

- [X] T008 [US2] Run >= 6 queries across >= 2 sources (OpenAlex with bearer header and `select=`, per-page <= 10; Crossref second): missing metric values music generation evaluation; missing objective values Pareto ranking; imputation multi-objective selection; failed evaluations evolutionary music; missing data ranking candidates bias; and the contrary query "imputation does not change ranking"; log each tagged RP-093 in `docs/lab/paper/evidence/literature/search-log-C14.jsonl`
- [X] T009 [US2] Screen examined hits in `docs/lab/paper/evidence/literature/screening-C14.csv`; merge a direct or contrary hit only after the T002-T004 checks (a contrary goes to C14-R4 `contrary` with a `bearing`)
- [X] T010 [US2] If no direct link results, add a one-line `no_direct_search` to C14-R4 in `docs/lab/paper/evidence/literature/C14.json` naming the query families, sources and count

## Phase 5: User Story 3 - Argument note with limits (P2)

**Goal**: honest note. **Independent test**: quickstart step 4.

- [X] T011 [US3] Rewrite C14-R4 `argument_note` in `docs/lab/paper/evidence/literature/C14.json`: at most 4 sentences; Le Digabel and Wild (hidden constraints), Sterne et al. (complete-case bias) and Gelbart et al. (modelling failures beats worst-value substitution; method-versus-baseline caveat) plus Bussemaker et al. and Shadbahr et al. (unreviewed) entail explicit treatment; state that no work ranks music candidates, that no X experiment tested unknown values, and whether the logged contrary search found anything; quotes under 15 words

## Phase 6: Polish

- [X] T012 Run quickstart.md steps 1-4 and the checks in `specs/rp-093-c14-r4-evidence/contracts/reason-evidence.md`; confirm C14-R1..R3 and claim-level fields are byte-identical to the T001 snapshot
- [X] T013 Record the outcome (merged or dropped per candidate; counted 3; query count; contrary result) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-092 T011 → T001 → T002, T003 (parallel) → US1 (T004-T007) → US2 (T008-T010) → US3 (T011) → T012-T013. RP-131
starts after T012.

## Parallel example

T002 and T003 are independent; T004/T005 (PDF reading) and T008 (registry queries) may overlap; writes to
`lit/C14.json` are sequential.

## Implementation strategy

MVP = US1 (the multi-objective link). US2 closes direct and contrary searches; US3 writes the note.

## Phase 7: Convergence

- [X] T014 Correct the Shadbahr et al. (doi:10.1038/s43856-023-00356-z) `finding` and `counterevidence` with the main result (imputation method had minimal effect on downstream classifier performance; ANOVA p. 7, Fig. 4 p. 8, Discussion p. 12; satisfactory performance from poor imputation, p. 2; interpretation, not accuracy, compromised) after re-reading the cached PDF (sha256 recomputed) and set `status` partial (supports only "imputation can distort model interpretation") per review-round3-C14.json (contradicts)
- [X] T015 Add a C14-R4 `contrary` entry for Shadbahr et al. (same work, minimal performance effect of the imputation method) per review-round3-C14.json missed_contrary (missing)
- [X] T016 Change the Bussemaker et al. (doi:10.2514/6.2024-4401) `finding` "including multi-objective ones" to "including one multi-objective problem" and mark it counted (supports, indirect) per review-round3-C14.json worker_field_fixes (contradicts)
- [X] T017 Rewrite C14-R4 `argument_note` with the review's replacements (Bussemaker clause: up to 44% across 18 test problems, one multi-objective; Shadbahr partial clause; ending "a logged search found no direct study; the one partly contrary result is Shadbahr et al.'s minimal performance effect"; entailment rests on Le Digabel and Wild, Sterne et al., Gelbart et al. and Bussemaker et al.); bump revision per FR-007 (contradicts)
- [X] T018 Replace the `no_direct_search` ending "found no direct and no contrary study" with the review's replacement ending citing Shadbahr et al. per review-round3-C14.json no_direct_search_review (contradicts)
- [X] T019 Update the Shadbahr row reason in `docs/lab/paper/evidence/literature/screening-C14.csv` to record the round-3 partial/partly contrary status per FR-009 (partial)
- [X] T020 Validate `docs/lab/paper/evidence/literature/C14.json` parses and only C14-R4 changed in this phase per FR-010 (partial)

## Phase 8: Convergence

- [X] T021 Verify Stavseth et al. 2019 (doi:10.1177/2050312118822912; Europe PMC XML) yourself and add it as a C14-R4 `contrary` entry (mixed; merged_from redteam-RP-151, revision 3, awaiting re-review) per redteam R4 missed_contrary (missing)
- [X] T022 Narrow C14-R4 `revised_text` to the red team's conditional wording (handling changes results when values are often missing or samples small; matters little with few missing values on large samples), set status narrowed, log it per R4 verdict narrow (contradicts)
- [X] T023 Add `directness_music_rule` to every C14-R4 link (all indirect under both rules) per R4 directness_disputes (partial)
- [X] T024 Rewrite C14-R4 `argument_note` to concede the condition (Stavseth; Shadbahr) and answer must_answer (how often MidiGenesis values are unknown per pool and whether ranking changes is untested; proposed X experiment), <= 4 sentences per FR-007 (missing)
- [X] T025 Add `redteam_response` to C14-R4 answering every audit item, verdict, must_answer, base_rate_comment and sc003_statement (Shadbahr cherry-picking and "no contrary study" already fixed in round 3) (missing)
- [X] T026 Add a screening row for Stavseth et al. 2019 per FR-009 (missing)
- [X] T027 Validate C14.json parses and only C14-R4 changed per FR-010 (partial)

## Phase 9: Convergence

- [X] T028 Replace the Stavseth et al. 2019 (doi:10.1177/2050312118822912) contrary `finding` and `bearing` with the review's text (little or no bias at 5% missing at n = 200 and n = 1000; at 20-40% missing bias rose substantially at both, more at n = 200; too-low coverage for complete-case, hot deck and random forests) and drop "handling mattered only at n = 200 with >= 20% missing"; fix its `verification` note per FR-003 and review-round4-C14.json contrary_reviews (contradicts)
- [X] T029 Fix the Stavseth row in `docs/lab/paper/evidence/literature/screening-C14.csv` to the missingness-level reading per FR-009 (contradicts)
- [X] T030 Apply the C14-R4 `argument_note` replacements: Stavseth (5% little bias at both sizes; 20-40% rose substantially, more at n = 200); Shadbahr "minimal effect on classifier performance even at 25-50% missing"; delete "though pools of ten are the small-sample case where handling mattered"; condition becomes estimates, inference and optimizer behaviour when values are often missing; <= 4 sentences; bump revision per FR-007 (contradicts)
- [X] T031 Replace C14-R4 `revised_text` with the review's r4_revised_text_proposed (missingness level, not sample size) per review-round4-C14.json claim_wording (contradicts)
- [X] T032 Update the stale C14-R4 `no_direct_search` clause to name Shadbahr et al. (merged link) and, from red team RP-151, Stavseth et al. 2019 (bias grew with missingness level) per FR-008 and review-round4-C14.json no_direct_search_review (partial)
- [X] T033 Correct RT4-03 in C14-R4 `redteam_response` (missingness level drives bias at both sample sizes) per review-round4-C14.json redteam_answers_review (contradicts)
- [X] T034 Fill `music_domain` on every C14-R4 link and contrary entry where missing and recompute `directness_music_rule` per FR-002 and review-round4-C14.json directness_rule_review (partial)

## Phase 10: Convergence

- [X] T035 Stavseth et al. (doi:10.1177/2050312118822912) contrary: replace `finding` with the review's text (coverage per the body: hot deck, MI-LCA and partly random forests poor; complete-case analysis fine at n = 1000 but the most biased at n = 200; handling matters most with few observations and much missingness) and open `bearing` with "Mixed: bias grew with missingness at both sample sizes and most at the small one; with 5% missing the choice mattered little", dropping "missingness level, more than sample size"; note it partly supports the silent-deletion clause; update `verification` per review-round5-C14.json contrary_reviews (contradicts)
- [X] T036 Replace C14-R4 `revised_text` with the review's r4_revised_text_proposed per review-round5-C14.json claim_wording (partial)
- [X] T037 Add "complete-case analysis was the most biased method at n = 200" to the Stavseth parenthesis in C14-R4 `argument_note` (partly supports the Sterne clause); <= 4 sentences; bump revision per FR-007 (partial)
- [X] T038 Add the complete-case n = 200 result to RT4-03 and to the Stavseth row in `docs/lab/paper/evidence/literature/screening-C14.csv` per review-round5-C14.json redteam_answers_review and screening_review (partial)

## Phase 11: Convergence

- [X] T039 C14-R4 `argument_note`: add the code fact that MidiGenesis treats unknowns explicitly in dominance (incomparable, include/midigenesis/analysis/ranking.h:29-31,41; ranking.cpp:44) but orders each front by a score averaged over known objectives only (ranking.cpp:86-96), an available-case treatment whose effect is untested; verify at origin/main; <= 4 sentences; bump revision; wording_log per FR-008 and review-round6-C14.json r4_argument_note_sentence_proposed (partial)
