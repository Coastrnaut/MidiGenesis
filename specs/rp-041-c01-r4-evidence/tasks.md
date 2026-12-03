# Tasks: Evidence C01-R4 (RP-041)

**Input**: specs/rp-041-c01-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-040 (serialized writes to lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ for extracted text and registry responses

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json and snapshot C01-R4's four links (DeepBach, AMT, MMM, SketchNet) with work_key, DOI and arXiv IDs to the scratch dir

## Phase 3: User Story 1 - Edit locality rests on more than one music study (P1)
Goal: Composer's Assistant and MusIAC each verified and merged as direct, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.

Composer's Assistant (lit/candidates/scout-music/C01-R4.json, item 1):
- [X] T003 [P] [US1] Identity: OpenAlex W4318752072 by DOI 10.5281/zenodo.10265291 and by arXiv 2301.12525 (bearer header, never printed), plus doi.org resolution of the Zenodo record; compare title, author (Malandro), year 2023, venue ISMIR 2023; log calls to lit/search-log-C01.jsonl tagged "RP-041"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2301.12525.pdf; must equal the candidate's `cache_sha256`
- [X] T005 [P] [US1] Read Sec 1 (p.1), Sec 6 / Table 1 (pp.5-6) and Sec 7 / Table 2 (p.6) in extracted text; confirm selected track-measures are regenerated with the rest as context, 16 of 18 objective comparisons vs MMM, 25-listener test, expert comment on direction; note which arXiv version was read

MusIAC (item 2):
- [X] T006 [P] [US1] Identity: Crossref for doi:10.1007/978-3-031-03789-4_22 and OpenAlex W4225570023 / arXiv 2202.05528; compare title, authors (Guo; Simpson; Kiefer; Magnusson; Herremans), year 2022, venue EvoMUSART 2022 (LNCS); log calls tagged "RP-041"
- [X] T007 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2202.05528.pdf; must equal the candidate's `cache_sha256`
- [X] T008 [P] [US1] Read Sec 3 / Fig 1 (p.4), Sec 5.1 / Table 2 (pp.10-11), Sec 5.2 / Figs 6-7 (pp.11-13); confirm masked track or bar regeneration with surrounding context and the 7-metric comparison over 1000 songs

Merge:
- [X] T009 [US1] Duplicate check against C01-R4.links (work_key, DOI, arXiv); for each candidate passing its three checks, append to C01-R4.links in lit/C01.json with every candidate field, "revision": 3, "merged_from": "scout-music", "verified" {identity, hash_match, locator_read, date}, `directness` "direct" per research.md D3, and limitations naming the version read ("arXiv version read; LNCS version not read" for MusIAC, `version: preprint` kept)
- [X] T010 [US1] For a failing candidate, do not merge; reason goes to its screening row (T012) (not needed: both candidates passed)

## Phase 4: User Story 2 - Note keeps the concession (P1)
Independent test: quickstart.md step 3.
- [X] T011 [US2] Rewrite C01-R4.argument_note in lit/C01.json per research.md D4 (<= 4 sentences): DeepBach/AMT/MMM establish the mechanism; SketchNet plus each merged candidate test it on symbolic music; joint entailment; concede preservation by construction (unmeasured) and infills below originals (SketchNet ratings, Composer's Assistant expert comment if merged)

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T012 [US3] Append one screening row per candidate (2301.12525, 2202.05528) to lit/screening-C01.csv (stage=full_text, decision, reason, claim_reason=C01-R4)
- [X] T013 [US3] Ensure every T003/T006 call has a line in lit/search-log-C01.jsonl

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-5; fix failures in the three lit files only
- [X] T015 Validate lit/C01.json parses; report C01-R4 counts (up to 6 links, up to 3 direct); status "implemented, awaiting re-review"

## Dependencies
T001 → T002 → {T003, T004, T005} and {T006, T007, T008} [P] → T009 → T010 → T011 → T012 → T013 → T014 → T015. Starts after RP-040.

## Parallel opportunities
The two candidates' verification chains (T003-T005, T006-T008) are independent.

## Implementation strategy
MVP = US1 merge decisions; then US2 note, US3 logs, polish. Writes only to the three lit files; no git writes.

## Phase 7: Convergence
Source: lit/review-round3-C01.json (independent re-review, round 3) and the lead's round-3 decisions (2026-12-03).
- [X] T016 Relabel the Anticipatory Music Transformer `directness` "direct" with lead_fix "directness per music-claim rule (lead, round 3)" per lead decision and review reasons C01-R4 (contradicts)
- [X] T017 Add MusIAC limitations: no significance test or confidence interval; controllability (Sec 5.2) rests on one worked example; the authors leave a listening test to future work (Sec 6) per review links C01-R4 MusIAC (partial)
- [X] T018 Reword the C01-R4 `note` and `argument_note` preservation statement to "none of the counted studies measures preservation of unaffected material" (no preservation trail was logged) per review no_direct_search_review C01-R4 (contradicts)
- [X] T019 Add `music_domain` to every C01-R4 link (DeepBach, AMT, MMM, SketchNet, Composer's Assistant, MusIAC true) per lead decision (missing)
- [X] T020 Drop "awaiting re-review" from C01-R4.argument_note, add "no significance test" for MusIAC there, and mark the merged items' `change` as reviewed in round 3 per review argument_notes C01-R4 (partial)
- [X] T021 Log the round-3 fixes (no new queries) as one search-log line tagged "RP-041 round3"; validate C01.json; R4 becomes 6 links / 4 direct per FR-006 (partial)

## Phase 8: Convergence

- [X] T022 Check the red team's "R4 does not bear on adherence" finding; if it holds, move the edit-locality reason (text, six links, notes) intact into the claim-level `displaced_reasons` of lit/C01.json with target "C07 (proposal)" so C01 keeps four reasons per lead rule 1 and redteam R4 verdict (contradicts)
- [X] T023 Replace C01-R4 with an adherence-bearing reason: a deterministic compiler realises a plan's explicit attributes by construction, whereas learned realisers follow explicit attributes only partially; back the premise with verified music-direct evidence (MuseBarControl 2407.04331 bar-level chords 65-78%; MuseCoco Table 13 per-attribute 50-99%, Key 57.42%; Text2midi key below 36% for both systems) and mark the compiler half as a design property with X2 as limited system evidence, with contrary entries (NotaGen near-ceiling label accuracy; MusicRLVR) per lead rule 1 and FR-003 (missing)
- [X] T024 Correct the false gap statement "preservation of unaffected material is still unmeasured anywhere" in lit/C01.json `gaps` and in the displaced R4 note ("none of the counted studies"): arXiv 2609.34994 measures it (8,886 of 9,043 non-target bars kept after fine-tuning; base model admissible in 29.37% of states) per redteam R4 overstated_links and lead rule 3 (contradicts)
- [X] T025 Merge arXiv 2609.34994 (W7214754139) and Tan et al. 2022 (2210.02829, W4303647705; MOS structureness 2.75-3.12 for structure-agnostic infills vs 3.40) as contrary entries of the displaced edit-locality block, revision 3, merged_from "redteam-RP-138", after identity/sha256/locator checks per redteam R4 missed_contrary (missing)
- [X] T026 Mark DeepBach, AMT and MMM in the displaced block as direct only for "the mechanism exists", not for a measured effect per redteam R4 directness_disputes (partial)
- [X] T027 Record the red team's edit-locality wording as the proposed C07 wording in the displaced block per redteam R4 proposed_wording (missing)
- [X] T028 Add `redteam_response` to the new C01-R4 and to the displaced block mapping each R4 finding to answer a/b/c/d per lead rule 1 (missing)
- [X] T029 Log identity lookups as search-log lines tagged "RP-041 redteam", add screening rows, validate C01.json and recount the new R4 links/direct per FR-007 (missing)

## Phase 9: Convergence

- [X] T030 Add the twelve-tone Table 6 contrast as a direct C01-R4 link (properties set by code near ceiling: row-form/order 27.1 -> 99.4%, no premature repetition 85.2 -> 99.8%, segmentation 85.4 -> 99.8%; left to the LLM partial: vertical non-collision 33.5 -> 58.3%, texture 69.0 -> 74.6%) per lead decision 2 and review-round4 missed_support (missing)
- [X] T031 Remove Text2midi from the R4 links (prose captions, estimated-key agreement with the reference, missing provenance fields); keep it in the claim-level counterargument with locator Table 2, PDF p.7 and TB p = 0.1102 (not significant) per lead decision 2 and review-round4 links C01-R4 (contradicts)
- [X] T032 Fix the MuseCoco R4 locator to "App. B.4, Table 13 (PDF p.16)", remove the 57.42 vs 57.64 equivalence from its limitations, and note extractor/listening-test measurement error per review-round4 links C01-R4 (contradicts)
- [X] T033 Rewrite C01-R4 revised_text and argument_note per the review's proposed R4 text: state attribute-extractor error, describe X2 as a tie at ceiling with no LLM (no system evidence of an advantage), compiler "designed to" not achieved; note MusicRLVR still falls to 0.419 at four constraints per review-round4 argument_notes C01-R4 and claim_wording (partial)
- [X] T034 Run and log a contrary/no-direct search of at least 6 queries for the new R4 and write the C01-R4 `no_direct_search` string (narrow gap: no study compares a deterministic compiler with a learned attribute-conditioned realiser on the same brief) per review-round4 no_direct_search_review (missing)
- [X] T035 Record Tan et al.'s published ISMIR 2022 version (Zenodo 10.5281/zenodo.7316792) in the displaced C07 block and log "RP-041 round4" per review-round4 contrary_reviews and FR-007 (partial)

## Phase 10: Convergence

- [X] T036 State the learned-realiser gap per encoded field in C01-R4 revised_text and argument_note: key 57.42% but tempo 92.71% and time signature 99.14% (MuseCoco Table 13), chords 40.63% base and 65.27-78.33% after targeted training (MuseBarControl Table 1); large for key and chords, small for tempo and metre per review-round5 links C01-R4, reason_tests C01-R4 and claim_wording (contradicts)
- [X] T037 Add the MuseBarControl base 40.63% to its finding and fix its author string ("Haiming Xu") per review-round5 links C01-R4 (partial)
- [X] T038 Remove the R1 text copied into the MuseCoco R4 limitations (21 prompts, ambiguity, unmatched arms) and temper "Table 12 puts the text-to-attribute stage near 100%" with Table 6 (75.88-78.11% on 17 musician-written texts) per review-round5 links C01-R4 and missed_support (contradicts)
- [X] T039 Replace "left to the LLM"/"LLM-dependent" with "not controlled by code alone" in the twelve-tone R4 link, revised_text and argument_note, and state that the near-ceiling Table 6 properties are enforced by the harness's own repair (row projection) and measured by its own checkers, so near-ceiling there is close to true by design per review-round5 links C01-R4 and reason_tests (contradicts)
- [X] T040 Fix the 0.797 vs 0.419 conflation in the R4 contrary entry and argument_note ("0.797 on Mixed; over all items 0.992 at one constraint and 0.419 at four (Fig. 1)") and add source_url and cache_sha256 to that revision-3 contrary entry; say the extractor-error point is unmeasured per review-round5 contrary_reviews C01-R4 and argument_notes C01-R4 (contradicts)
- [X] T041 Add round-5 redteam_response items for R4, keep the "needs a blind red team" open item, log "RP-041 round5" per review-round5 redteam_needed and FR-007 (partial)

## Phase 11: Convergence

- [X] T042 Rerun the C01-R4 contrary/no-direct trail on the arXiv API (OpenAlex if the budget allows), log and screen the results, and update the R4 no_direct_search string per review-round5 no_direct_search_review C01-R4 and fixes_needed (missing)

## Phase 12: Convergence

- [X] T043 Narrow C01-R4 (red-team verdict narrow) to a realiser- and measurement-specific profile: limit the large key gap to MuseCoco (rule-judged major/minor), state that general LLMs writing notes miss metre and length more than key, and that a compiler removes the gap by construction mainly for metre, length and bar-level chords; update revised_text, status, note, argument_note, open_items per redteam-C01-R3R4 R4 proposed_wording and review-round6 fixes_needed (contradicts)
- [X] T044 Merge MusicConstraintBench Table 23 (p.25; zero-shot key 0.719-0.767, meter <=0.378, length <=0.281, structure <=0.150; MusicRLVR key 0.735, meter 0.820) as a direct R4 link (revision 3, merged_from "redteam-RP-138") per FR-001/FR-003 (missing)
- [X] T045 Merge the verified R4 contrary works (Text2midi 2412.16526 TB 21.71/TBT 54.63/CK 13.70; Text2Score Table 2 end-to-end key 25.42-56.65% and fine-grained plans; SCG 2402.14285 chord mismatch 0.273; Anticipation-RNN 1709.06404 10000/10000; Mustango Table 2; key-verifier agreement 0.890/0.750) with source_url, cache_sha256 and review_status per FR-002/FR-003 (partial)
- [X] T046 Add the MuseCoco construct caveat (Tables 9-10 p.14: key major/minor by rules, tempo and time signature read from MIDI header, tempo in 3 bins) to the R4 MuseCoco link and answer why header tempo counts as small when independent tempo-bin matches are 21-41% per FR-004 (partial)
- [X] T047 Rename `answer` to `answer_type` in the R4 redteam_response and add a/b/c/d answers for every redteam-C01-R3R4 R4 audit item, verdict and must_answer per FR-008 (partial)

## Phase 13: Convergence

- [X] T048 Check the DOIs of the round-6 red-team entries (R4 links and contrary, and the shared R3 entries) against DataCite or doi.org (OpenAlex refuses with 429; never keyless) and record the result in each entry's verified.identity per FR-010 (partial)

## Phase 14: Convergence

- [X] T049 Correct MuseBarControl in the R4 link (finding, entailment, bearing) and R4 revised_text/note/argument_note: MuseCoco cannot take bar-level chords (40.63% is musicality), bar-level training reaches 65.27-78.33%; drop chords as a general-LLM field; add correction notes to text_round5 per review-round7 and FR-005 (contradicts)
- [X] T050 Reword the 0.378 explanation as a scope error (paper's Sec 5.6 bound over all zero-shot models, set by ChatMusician-7B; general LLMs at most 0.248, MiniMax-M3) in R4-R6-02, the R4 note and the MusicConstraintBench link limitations; add that gate-rejected outputs fail every family (p.24) per FR-002 (contradicts)
- [X] T051 Replace the stale MuseCoco R4 context and add Bar 71.80% and Time 65.82%; set Mustango's R4 contrary directness indirect and doi to the NAACL DOI; make Anticipation-RNN's doi field match its work_key per FR-004/FR-010 (partial)

## Phase 15: Convergence

- [X] T052 Add the meter-family header check (M: header plus every bar's duration, App. C; gate rejections count as failures) to the MusicConstraintBench R4 limitations; write MuseBarControl "chord accuracy 65.27-78.33%" and de-duplicate its bearing; add the Mustango predictor note to the R4 contrary per review-round8-C01 and FR-005 (partial)
- [X] T053 Add code alignment (mismatch item 11, verified at main 753a1b38) to the R4 argument_note and gaps: promptAdherence and evaluateStructureAdherence reachable only from test tools; the key item scores the declared key, not the estimate; an accepted LLM plan's TEMPO/METER replace the brief's unchecked per FR-005 (missing)
- [X] T054 Clear review_status "awaiting re-review" on the R4 revision-3 entries reviewed in review-round7/round8-C01 and add R4-R8-* redteam_response items per FR-008 (partial)
