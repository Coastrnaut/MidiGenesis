# Tasks: Evidence C15-R1 (RP-094)

**Input**: specs/rp-094-c15-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C15.json; RP-095..RP-097 write the same files).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Create scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c15/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C15.json after "proceed" and save C15-R1's current links (work_key, directness), contrary keys and argument_note as a pre-merge snapshot in the scratch dir; confirm 3 counted / 2 direct against claim-evidence-matrix.csv

## Phase 3: User Story 1 - Verified scout candidates are merged or dropped (P1)
Goal: MPB Corpus and Classical NCT merged into links, Reed into contrary, or each dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Resolve identity of doi:10.5334/tismir.357, doi:10.2197/ipsjjip.34.998 and doi:10.30535/mto.28.2.6 via Crossref (plain User-Agent `MidiGenesis-research/0.1`) and OpenAlex by DOI (bearer header from openalex_key, never printed); compare title, authors, year, venue with lit/candidates/scout-theory/C15-R1.json; registry values win; log each call to lit/search-log-C15.jsonl with notes starting "RP-094"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/tismir2026-mpb-corpus.pdf (expect b18fe96f317a29d24e0cc023c291b4d0365ad3ea549478dc55552fcd90373363), docs/pdf/jip2026-classical-nct.pdf (expect e209581e563b56f9f7b6f62d9de79a7919a8b56cbd4179f0e69ccfd61e53937c) and docs/pdf/reed2022-mto-subcircle.pdf (expect edc506d3cb401ad598e2a6c867aaeec75c99171b9c7a407e3c9140e154159637)
- [X] T005 [P] [US1] Extract text of the three PDFs to the scratch dir and read the locators: MPB Sec 4 (pp. 572-573), Sec 5.4, Figs 11-12, Table 6 (pp. 577-579); Classical NCT abstract, Sec 2.2-3, Figs 6-7; Reed paras [1.1.1]-[1.2.4]; correct any paraphrase that the text does not support (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key and DOI of each candidate against all C15-R1 links and contrary items in lit/C15.json
- [X] T007 [US1] For MPB and Classical NCT passing T003-T006, append to C15-R1.links in lit/C15.json keeping every candidate field, setting "revision": 3, "merged_from": "scout-theory", "music_domain": true, "directness": "indirect" (scout label "direct" kept in a note, per research.md D2) and "verified" {identity, hash_match, locator_read, date}; fill openalex from T003
- [X] T008 [US1] For Reed passing T003-T006, append to C15-R1.contrary in lit/C15.json keeping every candidate field (bearing required), adding a limitation read from the text in T005 (the candidate has no `limitations` field), and adding "revision": 3, "merged_from": "scout-theory", "music_domain": true, "verified"
- [X] T009 [US1] For any candidate failing a check, do not merge; record the reason for the T012 screening row (decision=exclude)

## Phase 4: User Story 2 - Argument note follows from counted links and concedes (P1)
Goal: C15-R1.argument_note, at most 4 sentences, entailment from Yeh, Choi, Dai; merged items only "(pending re-review)".
Independent test: quickstart.md step 4.
- [X] T010 [US2] Check the Genchel contrary bearing and the current note in lit/C15.json against the reviewer wording ("conditioning that improved training loss did not necessarily improve the match to data statistics (MGEval)"); edit only if they differ (expected: no edit, lead pass 2026-12-03)
- [X] T011 [US2] Rewrite C15-R1.argument_note in lit/C15.json per research.md D6: Yeh and Choi (direct) define and compute chord-relative measures on generated melodies, Dai shows chord-relative melody structure in a corpus; concede maximal fit is not better (Yeh, MuseGAN), Genchel's loss-vs-statistics caveat and, if merged, Reed's stratified melody and harmony "(pending re-review)"; conclude checkability with human-referenced target ranges; at most 4 sentences

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 5.
- [X] T012 [US3] Append one screening row per candidate to lit/screening-C15.csv (work_key, title, year, stage=full_text, decision include|exclude, reason, claim_reason=C15-R1)
- [X] T013 [US3] Confirm every T003 registry call has a search-log line tagged RP-094 in lit/search-log-C15.jsonl

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T015 Validate lit/C15.json parses and C15-R1 still has 3 counted links and 2 direct in claim-evidence-matrix.csv (unchanged); keep any audit trace table in specs/rp-094-c15-r1-evidence/; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T005 (parallel) → T006 → T007/T008/T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions; US3 records US1's calls and decisions.

## Parallel opportunities
- T003 [registry], T004 [hash], T005 [read] touch different resources and can run together.
- Across features: RP-094..RP-097 serialize their writes to lit/C15.json, lit/search-log-C15.jsonl and lit/screening-C15.csv.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note, then US3 logs, then polish. Writes limited to lit/C15.json,
lit/search-log-C15.jsonl, lit/screening-C15.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T016 Restate directness to "direct" for MPB Corpus (doi:10.5334/tismir.357), Classical NCT (doi:10.2197/ipsjjip.34.998) and Dai 2020 (arxiv:2010.07518) in C15-R1.links of lit/C15.json under the C15 definition "measured on symbolic music" (lead decision, review-round3-C15), recording the definition in each directness_note per FR-012 (contradicts)
- [X] T017 Record review_status on MPB and Classical NCT (reviewed, supports, counted) with the reviewer's caveats (MPB manual single-annotator analysis, inflection defined by stepwise approach not pitch-class membership, locator MAI pp. 572-573 and Figs 11-12 pp. 580-582; NCT all voices, prior RWC harmony labels, multiple valid readings, Transformer 0.28 vs Bayesian 0.68) in lit/C15.json per FR-009/FR-013 (partial)
- [X] T018 Reword the Reed contrary bearing (doi:10.30535/mto.28.2.6) in C15-R1.contrary to "against a plain-triad chord label", mark the chord-tone-metric bearing as our inference (Reed's add9 labels would count the note as a chord tone) and set review_status in lit/C15.json per FR-003 and review contrary_reviews (partial)
- [X] T019 Rewrite C15-R1.argument_note (<= 4 sentences) naming Yeh, Choi, Dai, MPB and NCT as counted, dropping "pending re-review", conceding that a mechanical chord-tone ratio is a proxy for analysed chord-relative status (about 11% non-chord tones in classical scores; MPB about one fifth inflections, MAI 0.58-0.74) per FR-006/FR-013 and review argument_notes (partial)
- [X] T020 Append a wording_log entry citing review-round3-C15 and the lead decision, update C15-R1.note, validate lit/C15.json parses and report 5 counted / 5 direct for the lead per FR-008 (missing)

## Phase 8: Convergence
- [X] T021 Verify (Crossref/arXiv identity, sha256 of docs/pdf copy, locator read) and merge as C15-R1 contrary with merged_from "redteam-RP-152", revision 3, review_status "awaiting re-review": DeepChoir (doi:10.1109/icassp49357.2023.10096398, Sec 3.3 Fig. 6), Ji et al. CSUR 2023 (doi:10.1145/3597493, Sec 6), Lehmkuhl et al. 2025 (arxiv:2511.07268, Sec 4) per RP-152 missed_contrary (missing)
- [X] T022 Replace C15-R1.revised_text with the red team's wording adapted (label validity; human-referenced target bands, not maxima; DeepChoir dose-response) with a wording_log entry per RP-152 proposed_wording (partial)
- [X] T023 Answer RP-152 must_answer (target band and corpus) from the record: MidiGenesis's genre bands (src/generators/genre_profiles.cpp MG-635) are self-calibrated on engine output, not human corpora; human references on record (NCT ~89% chord tones, MPB MAI 0.58-0.74, Choi human 71.42%, DeepChoir Bach RS reference) - concede that per-style human-referenced bands are not yet set (missing)
- [X] T024 Record answers to cherry_picking (Choi matches the human reference 71.42% vs 72.53%; not more-is-better), overstated_links (Genchel MGEval not chord-relative; weak both ways; already partial), directness_disputes (controllable half rests on Yeh, Choi; Dai/MPB/NCT are measurability only), base_rate_comment and Parncutt/Koops as unread leads in redteam_response on C15-R1, update argument_note, log searches and screening rows per RP-152 audit (partial)

## Phase 9: Convergence
- [X] T025 Correct the Lehmkuhl et al. contrary entry (arxiv:2511.07268) in C15-R1: locator to Sec 3 (Table 1 discussion), finding to "FMD, KLD and OA tracked the five raters' rankings, only perplexity diverged for the two largest models; no metric fully captured quality", not a survey and not "weak correlation"; record review_status from review-round4-C15 per FR-003/FR-013 (contradicts)
- [X] T026 Rewrite the C15-R1 argument_note sentence on Ji and Lehmkuhl with the reviewer's wording (a survey asserts lack of correlation, narrative; Lehmkuhl distributional metrics tracked rankings, perplexity did not) and add "about 0.06 on a 0.2-1 scale, with no test" to the DeepChoir sentence per FR-006/FR-013 and review-round4 argument_notes (contradicts)
- [X] T027 Fix the Ji et al. contrary entry (doi:10.1145/3597493): locator "Sec 6 opening (p. 65), Sec 6.2 opening (p. 74), Sec 7.1 (p. 78), 96-page 2020 arXiv draft", finding as what the survey "asserts", limitation unreferenced narrative assertion in a draft differing from the journal; review_status per FR-003 (partial)
- [X] T028 Add the DeepChoir strength caveat (decline about 0.06 on the rescaled 0.2-1 scale, about 0.3 of a point on 1-5; per-h means with no test; one study; h is a sampling control) to its limitations and to C15-R1.revised_text ("slightly lowered listener ratings in one study, without a significance test"), with review_status, per FR-006 and review-round4 contrary_reviews (partial)
- [X] T029 Restate the must_answer response in C15-R1.redteam_response so the pop chord-tone band (0.81-0.97) is compared only with Choi 71.42% and NCT about 89% (MPB MAI is not a chord-tone ratio) per review-round4 argument_notes (contradicts)
- [X] T030 Add source_url and cache_sha256 (with cache_file) to the Genchel revision-3 contrary entry (arxiv:1907.05208) from the verified docs/pdf copy per review-round4 totals.provenance (partial)
- [X] T031 Update C15-R1.note and append a wording_log entry citing review-round4-C15, validate lit/C15.json parses and that every C15-R1 link keeps access full_text and a URL; report 5 counted / 5 direct per FR-008/FR-009 (missing)

## Phase 10: Convergence
- [X] T032 Replace the C15-R1 must_answer response band comparison with review-round5-C15 claim_wording.proposed_r1_band_response (no human reference uses the same measure: harmony.chord_tone_ratio counts on-beat notes of all pitched parts, analysis.cpp 244-271; Choi melody notes; NCT all voices; 0.89 lies inside 0.81-0.97), and correct the round-4 item's "band compared with Choi and NCT only", per review-round5 redteam_response_review.r1_must_answer_band (contradicts)
- [X] T033 Give every C15-R1 redteam_response item an answer_type (a/b/c/d per the legend) and refresh stale "awaiting re-review" action text with the re-review outcome, per review-round5 answer_type_coverage (missing)
- [X] T034 Add access "full_text" to the Genchel revision-3 contrary entry (arxiv:1907.05208), update C15-R1.note and append a wording_log entry citing review-round5-C15; validate JSON per review-round5 contrary_reviews (partial)
