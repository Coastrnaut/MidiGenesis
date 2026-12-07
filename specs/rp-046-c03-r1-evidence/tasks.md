# Tasks: Evidence C03-R1 (RP-046)

**Input**: Design documents from `specs/rp-046-c03-r1-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: RP-046 runs first of the four C03 evidence features; all edit `docs/lab/paper/evidence/literature/C03.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/evidence/literature/C03.json` to the scratchpad `sk-c03/C03.before-rp046.json` (read-only reference; not in the repository) and confirm the JSON parses
- [X] T002 Confirm `docs/pdf/ax-2001.02360.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-contra/C03.json`

## Phase 2: Foundational

- [X] T003 Resolve Yeh et al. 2021 identity via Crossref (DOI 10.1080/09298215.2021.1873392) and OpenAlex (bearer header, `select=` fields); append both queries to `docs/lab/paper/evidence/literature/search-log-C03.jsonl` as {date, source, query, filters, returned, examined, notes}

## Phase 3: User Story 1 - Directness reconciled (P1)

**Goal**: directness labels follow the strict definition. **Independent test**: quickstart step 1 shows `C03-R1 3 1` or more.

- [X] T004 [US1] In `docs/lab/paper/evidence/literature/C03.json` reason C03-R1, set `directness` to "indirect" for doi:10.1613/jair.3908 and doi:10.1145/3108242 (narrative surveys); keep MorpheuS doi:10.1109/taffc.2017.2737984 "direct"; change no other field
- [X] T005 [US1] Append a sentence to C03-R1 `note` in `docs/lab/paper/evidence/literature/C03.json` recording the directness change and its reason (strict definition, round-2 review)

## Phase 4: User Story 2 - Contrary candidate merged (P1)

**Goal**: Yeh et al. verified and merged or dropped. **Independent test**: quickstart step 2.

- [X] T006 [US2] Read the locator (Sec 5.1.2, Figures 5-6; Sec 5.2, Table 1) in `docs/pdf/ax-2001.02360.pdf` (or its `.txt` extraction) and confirm the finding (deep harmonizers generally preferred over template, HMM and GA in a 202-participant study); note any discrepancy
- [X] T007 [US2] If T002, T003 and T006 pass: append the candidate to C03-R1 `contrary` in `docs/lab/paper/evidence/literature/C03.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-contra"`, empty `openalex` filled only with the resolved ID; skip if the work_key is already present
- [X] T008 [US2] Write one row to `docs/lab/paper/evidence/literature/screening-C03.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C03-R1)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged links. **Independent test**: quickstart step 3.

- [X] T009 [US3] Rewrite C03-R1 `argument_note` in `docs/lab/paper/evidence/literature/C03.json`: at most 4 sentences; surveys describe rule systems as encoding theory, MorpheuS demonstrates it directly; concede Yeh et al. (encoded constraints did not win listener preference) and DeepBach; state that R1 concerns encoding, not quality

## Phase 6: Polish

- [X] T010 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-046-c03-r1-evidence/contracts/reason-evidence.md`; confirm reasons C03-R2..R4 are byte-identical to the T001 snapshot
- [X] T011 Record the outcome (links merged or dropped, direct count) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T003 → US1 (T004-T005) → US2 (T006-T008) → US3 (T009) → T010-T011. RP-047 starts after T010.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 (correct direct count). Then US2 and US3 in one pass over C03-R1.

## Phase 7: Convergence

- [X] T012 Lead: independent re-review of the merged Yeh et al. 2021 contrary entry (revision 3) and the two directness changes in C03-R1 of `docs/lab/paper/evidence/literature/C03.json`, then rerun `docs/lab/paper/tools/integrate.py`; feature state until then: implemented, awaiting re-review per FR-010 and ledger acceptance (missing; owned by the lead, I1) — done: lit/review-round3-C03.json (Yeh et al. 2021 contrary and the R1 directness relabels re-reviewed; bearing fixed in 61e1ab5e), later rounds review-round4..8-C03.json; matrix regenerated 58648e90; ledger RP-046 done 0ff62d2e

## Phase 8: Convergence

- [X] T013 Correct the Yeh et al. 2021 contrary entry in C03-R1 of `docs/lab/paper/evidence/literature/C03.json` (GA fitness is corpus-probabilistic from training data, Sec 2.3; bearing moved to the claim-level quality counterargument) and rewrite the R1 argument_note concession accordingly per review-round3-C03.json contrary_reviews (contradicts)
- [X] T014 Add cache provenance (cache_file arxiv-1812.04186.pdf, source_url) to the ACM survey link doi:10.1145/3108242 in C03-R1 per review-round3-C03.json links (partial)

## Phase 9: Convergence

- [X] T015 Answer the R1 verdict "narrow": adopt or adapt the red-team proposed_wording as C03-R1 revised_text and record the answer in a new `redteam_response` field per redteam-C03.json (RP-140) reasons[R1].verdict (missing)
- [X] T016 Verify (Crossref/DataCite identity, recomputed sha256, locator read) and merge Anticipation-RNN (doi:10.1007/s00521-018-3868-4) as a C03-R1 contrary entry, revision 3, merged_from "redteam-RP-140" per redteam-C03.json (RP-140) R1 audit.missed_contrary (missing)
- [X] T017 Verify and merge rule-guided diffusion (arXiv 2402.14285) as a C03-R1 contrary entry and correct its earlier wrong screening exclusion in screening-C03.csv per redteam-C03.json (RP-140) R1 audit.missed_contrary (missing)
- [X] T018 Verify and merge MUS-ROVER (arXiv 1606.05572) as a C03-R1 contrary entry per redteam-C03.json (RP-140) R1 audit.missed_contrary (missing)
- [X] T019 State that MorpheuS supports R1 and R2 through one example piece and decide its directness label with a stated rationale per redteam-C03.json (RP-140) R1 audit.cherry_picking and directness_disputes (partial)
- [X] T020 Draw the consequence of Fernandez and Vico's "labor-intensive" finding (cost moves from training to knowledge engineering) into the R1 argument_note per redteam-C03.json (RP-140) R1 audit.overstated_links (partial)
- [X] T021 Answer R1 must_answer (hand-encoded rules vs constraint-enforcing learned generators; knowledge-engineering cost) in redteam_response per redteam-C03.json (RP-140) R1 must_answer (missing)

## Phase 10: Convergence

- [X] T022 Lead: independent re-review of the three revision-3 C03-R1 contrary entries merged from redteam-RP-140 (Anticipation-RNN, rule-guided diffusion, MUS-ROVER), the narrowed revised_text, the MorpheuS directness decision and redteam_response, then rerun integrate.py per redteam-C03.json (RP-140) and the merge rule (revision 3 needs independent re-review) (missing; owned by the lead) — done: lit/review-round4-C03.json (Anticipation-RNN, rule-guided diffusion, MUS-ROVER, MorpheuS indirect for R1, redteam_response), fixes confirmed in review-round5-C03.json (0e2612ca); matrix regenerated 58648e90

## Phase 11: Convergence

- [X] T023 Relabel MorpheuS indirect for C03-R1 (lead_fix; design description, Sec 5.4) and add its Sec 7.1 counter (dense pattern constraints nearly replicated the template); reword the R1 argument_note and redteam_response accordingly per review-round4-C03.json links[R1 MorpheuS] and lead decision 2 (contradicts)
- [X] T024 Fix the rule-guided diffusion contrary entry: lowest rule loss for 2 of 3 rules (pitch histogram: DPS-NN lower, Table 3), "random pitch" is the authors' hypothetical, measured version in appendix Tables 12-13; fix finding, bearing and R1 argument_note per review-round4-C03.json contrary_reviews (contradicts)
- [X] T025 Correct the MUS-ROVER locator (Sec 4 and Figs 1-2 on PDF pp.3-4) per review-round4-C03.json contrary_reviews (partial)
- [X] T026 Add music_domain fields to every C03-R1 link and contrary entry per review-round4-C03.json consistency_notes (missing)

## Phase 12: Convergence

- [X] T027 Add answer_type (equal to the recorded answer code) to the six C03-R1 redteam_response items that lack it per review-round6-C03.json structural_check (partial)

## Phase 13: Convergence

- [X] T028 Record the C03-R1 no-direct closure: add a `no_direct_search` string to C03-R1 in `docs/lab/paper/evidence/literature/C03.json` backed by >=6 logged queries across >=2 sources (Crossref, DataCite or arXiv; not keyless OpenAlex) in `lit/search-log-C03.jsonl` tagged C03-R1; today R1 is 3/0 after the round-4 relabel and the log holds only three R1 identity lookups, no direct-study search, per FR-002, SC-002 and the Clarification on the no-direct closure (partial)

## Phase 14: Convergence

- [X] T029 Run the C03-R1 direct-evidence search for T028: 10 queries (Crossref 4, arXiv API 4 at >=3 s spacing, Europe PMC 2; OpenAlex not called, 429 on 2026-12-03) logged in `docs/lab/paper/evidence/literature/search-log-C03.jsonl` tagged "RP-046 T028 C03-R1 no-direct search"; music hits screened by title/abstract into `docs/lab/paper/evidence/literature/screening-C03.csv` (10 rows tagged RP-046 T028); trail recorded as `no_direct_search` on C03-R1 in `docs/lab/paper/evidence/literature/C03.json` (object form used by C03-R2..R4) with a wording_log entry; no link, count, verdict or directness change per FR-002 and SC-002
- [X] T030 Lead: review the candidate arXiv 2607.06296 (Pavlicek 2026, training-free rule-based harmony optimisation with measured structural metrics) recorded under C03-R1 `no_direct_search.candidates_for_lead_review` through the full review cycle (identity, open full text, sha256, locator, directness) before any counted link is added, and rerun the OpenAlex queries once the 429 clears per FR-002 and FR-003 (owned by the lead) — done 2026-12-04: candidate reviewed in full in review-round9-C03.json (partial, indirect, not counted), arXiv abs page re-read, OpenAlex identity verified W7213462516; the 10 preregistered queries rerun on OpenAlex (200 records examined, trail in C03.json no_direct_search with work ids), no confirmed direct study, R1 stays 3/0; two new title-level candidates recorded for T031
- [X] T031 Lead: review the two candidates added by the T030 OpenAlex rerun to C03-R1 `no_direct_search.candidates_for_lead_review` (Herremans and Sorensen 2013, doi:10.1016/j.eswa.2013.05.071, OA accepted manuscript; Pavlicek et al. 2026, SSRN doi:10.2139/ssrn.6504432) through the full review cycle (identity, open full text, sha256, locator, directness) before any counted link is added, per FR-002 and FR-003 — done 2026-12-04: both read in open full text with sha256 and locators (C03.json R1 no_direct_search.candidates_for_lead_review; 2 rows in screening-C03.csv); Pavlicek et al. 2026 read as arXiv 2607.05007 (same OpenAlex work W7147572975): indirect, excluded; Herremans and Sorensen 2013 (W1982673570) read in its 2012 Antwerp working-paper version (QMUL accepted manuscript behind a bot-check, not read): plausibly direct, mixed stance (soft rules stay partly violated over 2304 runs), not counted pending a lead decision; OpenAlex search-log line replaced by 11 rerun lines (10 preregistered + 1 marked not preregistered)
- [X] T032 Lead follow-up to T031: find a lawful open copy of the Herremans and Sorensen 2013 accepted manuscript or version of record, confirm the working-paper reading with page anchors and sha256, record a directness/stance recommendation in the candidate entry (not a counted link), and correct the stale R1 count — done 2026-12-04: author-hosted accepted preprint (dorienherremans.com paper_preprint_cp5.pdf, read from its Internet Archive snapshot because the author site did not resolve; sha256 7151e4f4...) confirms the reading (38 soft subscores, 9 hard feasibility criteria held by a feasible-only search, 2304-run factorial, no run at f(s) = 0); recommended countable DIRECT link, stance qualifies; not counted; no_direct_search.conclusion corrected from a stale '3 countable / 0 direct' to the true 6 countable / 0 direct (wording_log entry 'RP-046 T031 follow-up 2026-12-04'); screening-C03.csv row updated
