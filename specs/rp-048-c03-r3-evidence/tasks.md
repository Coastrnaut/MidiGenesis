# Tasks: Evidence C03-R3 (RP-048)

**Input**: Design documents from `specs/rp-048-c03-r3-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested; validation by quickstart.md.
**Order**: runs after RP-047; Phase B only after "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/evidence/literature/C03.json` to scratchpad `sk-c03/C03.before-rp048.json`
- [X] T002 [P] Recompute sha256 of `docs/pdf/brown2004-rule-vs-ga.pdf`, `docs/pdf/collins2016-aiedam-style.pdf`, `docs/pdf/arxiv-2309.08027.pdf`; compare with the `cache_sha256` values in `docs/lab/paper/evidence/literature/candidates/scout-music/C03-R3.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: Crossref DOI 10.1017/S1355771804000275 and 10.1017/S0890060414000687, OpenAlex W1573864769, W1968754505, W4386840110 (arXiv 2309.08027); compare title, authors, year, venue; log each lookup in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`

## Phase 3: User Story 1 - Primary comparisons merged (P1)

**Goal**: >= 1 direct primary comparison counted under C03-R3. **Independent test**: quickstart steps 1-3.

- [X] T004 [US1] Read Brown 2004 locator (Sec 4, PDF p.3; Sec 6.1-6.8 and results table, PDF p.4-5) in `docs/pdf/brown2004-rule-vs-ga.pdf`; confirm rule-based melodies coherent but conservative, GA mutation alone poor, combination complementary
- [X] T005 [US1] Read Collins et al. locator (Sec 3 intro, PDF p.7; Sec 4.3.2 and Table 3, PDF p.21) in `docs/pdf/collins2016-aiedam-style.pdf`; confirm EMI rated more stylistically successful than constrained Markov excerpts and the selection-bias caveat
- [X] T006 [US1] Read Hsu and Greer locator (Results, PDF p.3-6) in `docs/pdf/arxiv-2309.08027.pdf`; confirm RNN lower pitch-class entropy than Markov and the rhythmic counterpart
- [X] T007 [US1] Merge each candidate that passed T002-T006 into C03-R3 `links` in `docs/lab/paper/evidence/literature/C03.json`: all scout fields kept, `"revision": 3` (integer), `"merged_from": "scout-music"`, Collins year as resolved by Crossref; Brown direct, Collins and Hsu-Greer indirect; skip work_keys already present
- [X] T008 [US1] Set `directness` "indirect" for doi:10.1613/jair.3908 and doi:10.3389/frai.2020.00014 in C03-R3; append the reason to C03-R3 `note`
- [X] T009 [US1] Write one row per candidate to `docs/lab/paper/evidence/literature/screening-C03.csv` (stage full_text, decision, reason, claim_reason C03-R3)

## Phase 4: User Story 2 - Argument note (P1)

- [X] T010 [US2] Rewrite C03-R3 `argument_note` in `docs/lab/paper/evidence/literature/C03.json` (<= 4 sentences): Brown shows distinct rule vs GA tendencies on one task and gains from combining them; Collins and Hsu-Greer show family-dependent outcomes; the reviews generalise; concede small, qualitative or single-style studies and no measured complementarity with general LLMs

## Phase 5: Polish

- [X] T011 Run quickstart.md steps 1-4 and contract checks; confirm other reasons unchanged against T001; JSON parses
- [X] T012 Record outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001 → T002, T003 [P] → T004-T006 → T007-T009 → T010 → T011-T012. RP-049 starts after T011.

## Implementation strategy

MVP = Brown 2004 merged as the direct anchor; then the other two and the note.

## Phase 6: Convergence

- [X] T013 Lead (covered by review-round5..8-C03.json): independent re-review of the three revision-3 links in C03-R3 (Brown 2004 proposed direct; Collins et al. 2015 and Hsu and Greer 2023 indirect) and the two review-directness changes in `docs/lab/paper/evidence/literature/C03.json`, then rerun `docs/lab/paper/tools/integrate.py`; until then: implemented, awaiting re-review per FR-009 (missing; owned by the lead)

## Phase 7: Convergence

- [X] T014 Rewrite the C03-R3 argument_note so that only Brown 2004 plus the three reviews entail the reason; cite Collins et al. 2015 and Hsu and Greer 2023 as context only (both partial) per review-round3-C03.json argument_notes (contradicts)

## Phase 8: Convergence

- [X] T015 Answer the R3 verdict "concede": reword C03-R3 revised_text so it is true (families designed with different assumptions; output differences rarely tested; largest test found none) and record it in `redteam_response` per redteam-C03.json (RP-140) reasons[R3].verdict (missing)
- [X] T016 Verify and merge Yin et al. 2023 (doi:10.1007/s10994-023-06309-w) as a C03-R3 contrary entry (perceptual equivalence of two different families), revision 3, merged_from "redteam-RP-140" per redteam-C03.json (RP-140) R3 audit.missed_contrary (missing)
- [X] T017 Verify and merge MusicAgent (arXiv 2310.11954) as a C03-R3 contrary entry (LLM-plus-tools complementarity asserted, not measured) per redteam-C03.json (RP-140) R3 audit.missed_contrary (missing)
- [X] T018 State that Brown 2004 is one author's qualitative judgement and draw Fernandez and Vico's "not evaluated comparably" warning into R3 per redteam-C03.json (RP-140) R3 audit.cherry_picking (partial)
- [X] T019 Mark Carnovalini and Roda's GA-vs-rules statement as second-hand (Phon-Amnuaisuk and Wiggins 1999 not read) per redteam-C03.json (RP-140) R3 audit.overstated_links (partial)
- [X] T020 Decide Brown 2004 directness (direct in domain, weak in method) with a rationale per redteam-C03.json (RP-140) R3 audit.directness_disputes (partial)
- [X] T021 Answer R3 must_answer in redteam_response per redteam-C03.json (RP-140) R3 must_answer (missing)

## Phase 9: Convergence

- [X] T022 Lead (covered by review-round5..8-C03.json): independent re-review of the two revision-3 C03-R3 contrary entries merged from redteam-RP-140 (Yin et al. 2023, MusicAgent), the conceded revised_text (which must still pass the why/because tests) and redteam_response, then rerun integrate.py per redteam-C03.json (RP-140) and the merge rule (revision 3 needs independent re-review) (missing; owned by the lead)

## Phase 10: Convergence

- [X] T023 Replace C03-R3 (fails "because" against the revised claim) with a reason the claim needs (procedural realisers are checkable: output can be verified against the written constraints), after a logged gap search of >=6 queries (OpenAlex if available, else Crossref/DataCite) for support and contrary; mark it blocked with a no_direct_search string if no countable support is found per review-round4-C03.json argument_notes[R3] and lead decision 1 (contradicts)
- [X] T024 Keep the old R3 with its links, contrary and redteam_response under top-level displaced_reasons (C01 precedent) and log the decision in wording_log per review-round4-C03.json lead decision 1 (missing)
- [X] T025 Reword Yin et al. 2023 as a null result between two corpus-trained statistical models (MusicVAE also level; 50 recruited, 41 analysed) per review-round4-C03.json contrary_reviews (contradicts)
- [X] T026 Relabel MusicAgent indirect, move it from contrary to gap evidence, and record the published identity (EMNLP 2023 demos, doi:10.18653/v1/2023.emnlp-demo.21) per review-round4-C03.json contrary_reviews and lead decision 2 (contradicts)
- [X] T027 Add music_domain fields to every C03-R3 entry per review-round4-C03.json consistency_notes (missing)

## Phase 11: Convergence

- [X] T028 Lead (covered by review-round5..8-C03.json): independent re-review of the replacement C03-R3 (checkability): links Liu and Tang 2026 (direct, preprint), Prismriver (indirect, doi:10.1145/3830435.3830954) and ComposerX Sec 4 (indirect), the MusicRLVR contrary, the no_direct_search trail (9 productive queries, Crossref/DataCite) and the why/because tests against revised_claim; confirm the displaced_reasons entry; then rerun integrate.py per lead decision 1 after review-round4-C03.json (missing; owned by the lead)

## Phase 12: Convergence

- [X] T029 Reword C03-R3 text and revised_text to the reviewer's non-circular form (zero-shot LLMs miss explicit constraints as they accumulate; written constraints can be checked mechanically), set status "replaced" and log it in wording_log per review-round5-C03.json wording_proposals and argument_notes[R3] (contradicts)
- [X] T030 Fix the Liu and Tang 2026 R3 link: locator "App. D.20 and Table 52 (PDF p.35)", finding "at most 0.089 of four-constraint items across zero-shot models (Llama-3.1-70B 0.630 -> 0.044)", limitations add the pooled-suite caveat (Fig. 1; Mixed only 0.720 -> 0.050, n = 40) per review-round5-C03.json links[R3 doi:10.48550/arxiv.2609.23665] (contradicts)
- [X] T031 Add verifier reranking of the untrained Qwen3-4B (0.393 best-of-8, Table 3; 0.637 best-of-64, Fig. 5) and the authors' conclusion that selection does not substitute for training to the Liu-Tang R3 contrary finding and bearing; state in the R3 note that direct support and main contrary rest on one preprint per review-round5-C03.json contrary_reviews[R3] (partial)
- [X] T032 Correct Prismriver locator pages (Sec 5.1 PDF p.7; Listings 10-12 and Sec 5.1.2 PDF p.8; Sec 6 PDF p.9) per review-round5-C03.json links[R3 doi:10.1145/3830435.3830954] (partial)
- [X] T033 Fix the ComposerX R3 link: locator "Sec 4 Discussion (PDF p.8)", counterevidence adds the Controllability passage (tempo, key, metre, chords, instrumentation translated well), venue ISMIR 2024 not arXiv preprint per review-round5-C03.json links[R3 doi:10.48550/arxiv.2404.18081] (partial)
- [X] T034 Append corrected search-log-C03.jsonl lines for the three "invalid client filter" DataCite queries (filter valid; 0 because DataCite requires all terms to match) and fix the no_direct_search conclusion and the "9 productive queries" wording per review-round5-C03.json no_direct_search_review[R3] (contradicts)
- [X] T035 Screen arXiv 2604.18489 (Meng et al., rule-based constraints align an LLM by DPO/KTO) with full text in screening-C03.csv and, if verified, add it as a C03-R3 contrary entry per review-round5-C03.json missed_contrary[R3] (missing)
- [X] T036 Rewrite the C03-R3 argument_note, note and redteam_response (round-5 items) to match: at most 0.089, training-free reranking 0.637 vs RL 0.797, one-preprint dependence per review-round5-C03.json argument_notes[R3] (partial)

## Phase 13: Convergence

- [X] T037 Lead (covered by review-round5..8-C03.json): independent re-review of the round-5 C03-R3 changes (reworded text/revised_text, Liu-Tang locator and 0.089 wording, reranking numbers in the contrary, Prismriver and ComposerX locators) and the new revision-3 contrary Meng et al. 2026 (arXiv 2604.18489, ICASSP 2026), then rerun integrate.py per review-round5-C03.json and the merge rule (missing; owned by the lead)

## Phase 14: Convergence

- [X] T038 Restrict C03-R3 "decided mechanically and reliably" to surface constraints (tempo, metre, length, range, leaps, literal repetition); state that key, chords and sections are checkable on arbitrary note output only through analysers of limited accuracy or against the generator's own labels; adopt the red team's proposed wording with round-6 corrections and log why per redteam-C03-R3.json verdict, must_answer and proposed_wording (contradicts)
- [X] T039 Answer every redteam-C03-R3.json audit item, the verdict and must_answer in C03-R3 redteam_response (round tag redteam-RP-140-R3, answer_type a-d) and add answer_type to the older R3 item per redteam-C03-R3.json and review-round6-C03.json structural_check (missing)
- [X] T040 Fix the Liu and Tang link: "the four zero-shot models in Table 52"; limitations add trained k = 4 rates (best 0.419, SFT 0.277) and the key family (content analysis agrees with headers on 0.750 of 400 tunes; hybrid rule 0.890; header alone gameable; Sec 3.2, Table 19) and validation without annotators per review-round6-C03.json links[R3] and redteam-C03-R3.json cherry_picking (partial)
- [X] T041 Fix the Liu and Tang contrary: add the untrained Qwen3-8B matching its trained policy with 32-64 reranked samples and "training and selection are complementary"; scope "well below 1.0" to the 4B model; add the Table 57 variety cost (distinct-bar 0.313 vs 0.758; 22.9% of tunes with at most three pitches) per review-round6-C03.json contrary_reviews[R3] and redteam-C03-R3.json missed_contrary (partial)
- [X] T042 Merge the red team's verified opposing works as C03-R3 contrary entries (tismir.65, arXiv 2307.03544, 1810.10002, mto.23.3.4, 2409.03055, 2610.19525, 2609.35677, 2611.21538), revision 3, merged_from "redteam-RP-140-R3", review_status "awaiting re-review", after own identity, sha256 and locator checks per redteam-C03-R3.json audit.missed_contrary (missing)
- [X] T043 Add Vasileva 2026 (arXiv 2608.12426) as an indirect, non-music C03-R3 link supporting the accumulation premise, after own verification per redteam-C03-R3.json missed support (missing)
- [X] T044 Reword "proofs of rule adherence" to a design demonstration of provable rule adherence (Prismriver) and scope "validated verifiers" to code-level validation per redteam-C03-R3.json overstated_links (partial)
- [X] T045 Fix the Meng et al. contrary: limitations per meng_limitations_replacement, locator add Sec 3.1 (PDF p.3), venue pages 15112-15116, clear review_status and the "Unreviewed" marker per review-round6-C03.json contrary_reviews[R3 arxiv:2604.18489] (partial)
- [X] T046 Rewrite the C03-R3 argument_note and note: 8B reranking result, trained models also fail at k = 4, analysis-dependent limits, cross-reference R1 Anticipation-RNN and rule-guided diffusion per review-round6-C03.json argument_notes[R3] and redteam-C03-R3.json prior_coverage (partial)
- [X] T047 Add Text2Score's measured ComposerX pitch-range rate (85.11% vs 97.75%, valid files only) to the ComposerX R3 link per review-round6-C03.json links[R3 ComposerX] (partial)
- [X] T048 Add cache_file to the displaced Carnovalini entry; add screening-C03.csv rows and search-log-C03.jsonl identity lines for the red-team works per review-round6-C03.json structural_check (partial)

## Phase 15: Convergence

- [X] T049 Lead (covered by review-round5..8-C03.json): independent re-review of the round-6 C03-R3 narrowing (surface constraints only), the eight revision-3 contrary entries merged from redteam-RP-140-R3, the Vasileva 2026 link (revision 3) and redteam_response R3S-01..R3S-23, then rerun integrate.py per redteam-C03-R3.json and the merge rule (missing; owned by the lead)

## Phase 16: Convergence

- [X] T050 Correct the Liu-Tang variety reading in the C03-R3 contrary finding/bearing, revised_text cost clause and argument_note with review-round7 wording_proposals (liu_tang_contrary_variety; r3_revised_text_cost_clause: corpus gap present in the untrained base 0.276; D.21 entropy 2.06 -> 2.15; Table 54 0.449 -> 0.381) and re-answer R3S-15 per review-round7-C03.json liu_tang_contrary_review (contradicts)
- [X] T051 Restrict the Liu-Tang link entailment to surface families (wording_proposals liu_tang_link_entailment) per review-round7-C03.json redteam_response_review R3S-16 (partial)
- [X] T052 Update the C03-R3 no_direct_search conclusion (four links incl. Vasileva; Prismriver a design demonstration; verifiers validated at code level; red team's 14 preregistered + 11 supplementary queries as the source of the eight merged contraries) and R3S-17/R3S-18 per review-round7-C03.json no_direct_search_review (partial)
- [X] T053 Add the in-source remedies to Yoon et al. (CALIF) and Moya et al. (audit-based selective control); mark the key/chords/sections and relative-key-tolerance mappings in Moya and V et al. entailments as red-team inference/analogy; update R3S-08..R3S-10 per review-round7-C03.json contrary_reviews and contrary_bearing_comment (partial)
- [X] T054 Fix Masada-Bunescu (full-chord 70.1-83.2%, previous best 77.2, root only 79.3-88.9%; venue TISMIR 2019 doi:10.5334/tismir.18, arXiv v2 read), Chen-Su (eight recognisers; locator Sec 4 Discussion PDF pp.8-9) and SymPAC (indirect for the 'reliably' point) per review-round7-C03.json contrary_reviews (contradicts)
- [X] T055 Vasileva link: 41%/5.7% as 15-model averages (Fig. 1 p.6) with the Sec 5 caveat (wording_proposals vasileva_finding); argument_note 'averaged over 15 LLMs' and 'non-peer-reviewed' per review-round7-C03.json argument_notes (partial)
- [X] T056 Update the stale top-level C03-R3 redteam_response.response ('checkable realisers' clause) per review-round7-C03.json reason_wording_review (contradicts)
- [X] T057 Clear review_status 'awaiting re-review', 'Unreviewed until the lead re-review' verification text and 'pending re-review' markers on all C03-R3 entries reviewed in rounds 5-7; record SymPAC directness change only as set by the reviewer per review-round7-C03.json structural_check (partial)

## Phase 17: Convergence

- [X] T058 Lead: re-review the round-7 C03-R3 corrections (Liu-Tang variety wording and entailment, remedies in Yoon/Moya/V et al., Masada-Bunescu, Chen-Su, SymPAC, Vasileva, no_direct_search conclusion, R3S-15 re-answer) and rerun integrate.py so the matrix lists Vasileva (R3 4/1) per review-round7-C03.json matrix_check (missing; owned by the lead) — verified 2026-12-03: committed claim-evidence-matrix.csv (integrate.py rerun, 8497f7c2, 369 counted) lists Vasileva2026large under C03-R3 (indirect, independent-review-round8-C03, supports, counted True); C03 counts R1 3/0, R2 4/4, R3 4/1, R4 6/0 match review-round8-C03.json matrix_check

## Phase 18: Convergence

- [X] T059 Apply review-round8-C03.json optional refinements to C03-R3: Vasileva limitations (training-route reading), CALIF trade-off in revised_text and argument_note, variety clause separated from "not free", Liu-Tang contrary diagnostic entropy 2.06 -> 1.89, Liu-Tang link limitations "not peer-reviewed", Masada openalex W2883116200 (verified), "tempo" marked as ours in R3 text/revised_text; counts, verdicts and directness unchanged per review-round8-C03.json wording_proposals/fixes_needed (partial)
