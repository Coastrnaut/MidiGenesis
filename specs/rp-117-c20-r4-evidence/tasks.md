# Tasks: Evidence C20-R4 (RP-117)

**Input**: specs/rp-117-c20-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c20-r4-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch:
`<scratch>/sk-c20/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed". No git writes. Edits to lit/C20.json are serialized with
RP-114..RP-116.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C20-R4: counted 3 = Pineau direct, Raji, Raff; Simmhan partial; contrary Pineau Sec 2.4, Raff Sec 3.2) to sk-c20/before-rp117.json from lit/C20.json
- [X] T002 [P] List the 4 candidates from lit/candidates/scout-repro/C20-R4.json with work_key, cache_file, cache_sha256, source_url, locator, directness in sk-c20/r4-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Confirm "proceed", re-read lit/C20.json, touch only the C20-R4 object in lit/C20.json
- [X] T004 Duplicate check of the 4 candidates against every C20-R4 link and contrary entry in sk-c20/r4-candidates.txt

## Phase 3: User Story 1 - C20-R4 gains checked music-computing support (P1)

Goal: each candidate merged with an eligibility label, or dropped as opinion-only.

Independent test: quickstart.md steps 1, 2, 4, 5.

- [X] T005 [P] [US1] Verify identity via Crossref and OpenAlex for 10.1007/s10844-013-0249-4, 10.5334/tismir.4, 10.1038/s41597-025-04976-z, 10.1162/comj_a_00147 (bearer header, never printed, per-page at most 10); log lookups with notes "RP-117" in lit/search-log-C20.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/repro-urbano-evalmir-jiis2013.pdf, repro-six-replication-tismir2018.pdf, repro-annotated-corpus-scidata2025.pdf, repro-gesturefollowing-cmj2012.pdf; record results and copy type (author copy for Urbano and CMJ, with repository URL) in specs/rp-117-c20-r4-evidence/verification.md
- [X] T007 [US1] Read Six et al. Sec. 1 (pp. 56-57) and Sec. 5 (pp. 64-65); record eligibility "tested" (replication), directness "direct", music_domain true, and the limit that values differed and some conditions could not be replicated, in specs/rp-117-c20-r4-evidence/verification.md
- [X] T008 [US1] Read Urbano et al. Sec. 7 (author copy pp. 14-15) and Sec. 8 (p. 17); record eligibility "reasoned analysis" only if specific practices and their consequence for replication are named, else "opinion-only" (drop); directness "indirect", in specs/rp-117-c20-r4-evidence/verification.md
- [X] T009 [US1] Read the corpus paper Background and Summary (pp. 2-3) and Methods (pp. 4, 8); record eligibility "design description" with what the recorded history lets a user trace, directness "indirect" (relabel from scout "direct"), in specs/rp-117-c20-r4-evidence/verification.md
- [X] T010 [US1] Read the CMJ paper Conclusion (pp. 74-75 of the author copy, page mapping stated); record eligibility "observed case" only if it reports what after-the-fact documentation missed, else drop; directness "indirect", in specs/rp-117-c20-r4-evidence/verification.md
- [X] T011 [US1] Merge passing candidates into reasons[C20-R4].links keeping all scout fields, adding "revision": 3, "merged_from": "scout-repro", "music_domain": true and a verification block {identity_source, identity_ok, sha256_ok, locator_read, eligibility, notes}; state "author copy" in version where applicable, in lit/C20.json
- [X] T012 [US1] Add one screening row per candidate (7 columns; reason starting "RP-117:" with eligibility and outcome; claim_reason C20-R4) to lit/screening-C20.csv

## Phase 4: User Story 2 - Directness is honest (P1)

Independent test: spec SC-004; contract item 3.

- [X] T013 [US2] Check that only entries with eligibility "tested" carry directness "direct"; log the corpus-paper relabel in verification.notes in lit/C20.json and in specs/rp-117-c20-r4-evidence/verification.md

## Phase 5: User Story 3 - The argument note concedes the strongest counterevidence (P1)

Independent test: quickstart.md step 3; contract item 4.

- [X] T014 [US3] Rewrite reasons[C20-R4].argument_note in at most 4 sentences: Pineau (code used by reviewers), Raji (audit relies on recorded artifacts), Raff (documented settings associated with reproduction; correlational); Six et al. (provisional) as the music instance; concession: code release alone not significant (Raff, reproducer avoided code), author help mattered (Pineau Sec 2.4), and trails make derivation inspectable without guaranteeing equal values (Six et al.); create "argument_note_revision": 3, in lit/C20.json
- [X] T015 [US3] Count sentences and check every named work is counted or merged by RP-117, in lit/C20.json

## Phase 6: Polish

- [X] T016 Check all lookups are in lit/search-log-C20.jsonl and all 4 candidates in lit/screening-C20.csv
- [X] T017 Validate lit/C20.json parses, lit/screening-C20.csv has 7 columns per row, other reasons and claim fields equal sk-c20/before-rp117.json
- [X] T018 Run quickstart.md steps 1-5 and append results ("counted 3 + merged pending M", music-domain links, dropped, stale ledger baseline 2 vs matrix 3) under "Results" in specs/rp-117-c20-r4-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (proceed) → US1 → US2 → US3 → Polish. T007-T010 need T006; T011 needs T005-T010.

## Parallel example

- T002, T005 and T006 can run together; T007-T010 read different files and can run in parallel after T006.

## Implementation strategy

MVP: US1. Then US2 and US3. Stop at "implemented, awaiting re-review".

## Phase 7: Convergence

- [X] T019 Verify (OpenAlex + Crossref identity, sha256, locator read) and merge Liang et al. 2024 (contrary) and Kapoor and Narayanan 2023 (contrary, mixed bearing) into C20-R4 with merged_from "redteam-RP-157", revision 3, review_status "awaiting re-review"; merge Raff and Farris 2023 as a weak contrary (position paper) only after verification; log Stodden 2018 and Gabelica 2022 as lead-only, per FR-004 and RP-157 R4 missed_contrary (missing)
- [X] T020 Set C20-R4 revised_text from the RP-157 proposed wording (precondition; makes audit possible, not shown to occur or detect errors; documentation often incomplete; trails self-recorded), status "conceded", and add a wording_log entry citing RP-157, per RP-157 R4 verdict and proposed_wording (partial)
- [X] T021 Rewrite C20-R4 argument_note (revision 4, at most 4 sentences): "can"; Pineau as reviewer self-reports from the 40% that provided code; Raji and Simmhan as frameworks (indirect); documentation gap (Gundersen and Kjensmo, moved from R1; Liang); keep the code-release concession, per FR-008, SC-005 and RP-157 R4 cherry_picking, overstated_links and directness_disputes (partial)
- [X] T022 Add reasons[C20-R4].redteam_response for every audit item, verdict, base_rate_comment and must_answer; answer the must_answer from artifact-manifest.json honestly (coverage not measured; manifest covers X1-X7 only; no independent check) and list the proposed experiment (missing)
- [X] T023 Add screening-C20.csv rows and search-log-C20.jsonl entries for every RP-157 R4 candidate per FR-007 (missing)
- [X] T024 Validate C20.json (parses; C20-R1..R3 and claim fields unchanged by this feature), CSV 7 columns; append RP-157 results to quickstart.md and verification.md per SC-006 (missing)

## Phase 8: Convergence

- [X] T025 Move Gundersen and Kjensmo 2018 (doi:10.1609/aaai.v32i1.11503) from C20-R4 links to C20-R4 contrary (documentation gap), adding source_url and cache_source_url (OJS PDF download, sha256 re-verified against docs/pdf/gundersen2018.pdf) and cache_file gundersen2018.pdf, per FR-004 and review-round3-C20 links C20-R4 provenance_failures (contradicts)
- [X] T026 Drop Raff and Farris 2023 (doi:10.1145/3589806.3600042) from C20-R4 contrary (position paper, no new measurement) and change its screening-C20.csv row to excluded, logging the decision in search-log-C20.jsonl, per FR-005 and review-round3-C20 rejected_or_drop (contradicts)
- [X] T027 Rewrite the C20-R4 argument_note (revision 5): delete Raff and Farris; restore Raff 2019's caveat (the reproducer did not use released code); scope Kapoor and Narayanan's 'not catchable by reading' to the civil-war reproductions; Hentschel partial; Gundersen and Kjensmo as contrary; remove provisional markers, per FR-008 and review-round3-C20 argument_notes C20-R4 (partial)
- [X] T028 Scope the Kapoor and Narayanan contrary finding/entailment/bearing: 'artifacts available' and 'not catchable by reading' apply to the civil-war reproduction; for the 329 papers say only that errors were published and found by later re-examination, per FR-003 and review-round3-C20 contrary C20-R4 (partial)
- [X] T029 Copy provenance fields (authors, year, venue, url, access, cache_sha256, cache_file, source_url) from the Raff 2019 link to its C20-R4 contrary entry, per FR-004 and review-round3-C20 contrary C20-R4 (partial)
- [X] T030 Correct the Urbano et al. locator: trec_eval/ntcireval observation on author-copy p. 19 (Sec 8 'Software standardization'), per FR-003 and review-round3-C20 links C20-R4 (partial)
- [X] T031 Add issue and pages to the Liang et al. 2024 venue (Nature Machine Intelligence 6(7):744-753), per FR-004 and review-round3-C20 contrary C20-R4 (partial)
- [X] T032 Set count_status "not counted: partial (design description)" on the Hentschel et al. 2025 link, per FR-010 and review-round3-C20 links C20-R4 (partial)
- [X] T033 Add reasons[C20-R4].round3_review_response and a wording_log entry; validate C20.json (parses; R1-R3 unchanged by this feature; every R4 link has source_url, access full_text, cache_sha256 where revision>=3), CSV 7 columns; append results to quickstart.md and verification.md, per SC-006 (missing)

## Phase 9: Convergence

- [X] T034 In the C20-R4 argument_note mark Simmhan "(partial, not counted)" and replace "likewise found only later" in the 329-paper clause with "were found only later, mostly from the papers themselves (a lower bound)", add that model info sheets detected the civil-war leakage in each case, per FR-008 and review-round4-C20 argument_notes C20-R4 (partial)
- [X] T035 Add to the Kapoor and Narayanan contrary bearing/entailment that model info sheets detected the leakage in every civil-war case (Sec 4, App. C) and that the 329 papers are a lower bound mostly found from paper content (Sec 2), per FR-003 and review-round4-C20 contrary C20-R4 (partial)
- [X] T036 Set music_domain false on the Raff 2019 link and contrary entries and on the Gundersen and Kjensmo contrary entry; make its finding say 325 empirical papers of 400 surveyed, per FR-004 and review-round4-C20 (missing)
- [X] T037 Add round4_review_response to C20-R4 and a wording_log entry; validate (parses; R1-R3 unchanged by this feature; counting fields intact; note at most 4 sentences) and append results to quickstart.md, per SC-006 (missing)

## Phase 10: Round-5 review (review-round5-C20, 2026-12-03)

**Goal**: the Kapoor and Narayanan contrary entry and the R4 note state model info sheets as the authors' argument, not an observed detection. **Independent test**: no "detected the leakage" wording remains in C20-R4; counting fields intact; counts R4 6/2 unchanged.

- [X] T038 Replace the model-info-sheet clause in the Kapoor and Narayanan contrary entailment and bearing with W1's text (authors argue the sheets would enable detection; App. C maps leakage types to sheet questions, an argument, not a test; Sec 3.4 sheet claims unverifiable without computational reproducibility), after re-reading Sec 4, Fig. 1 caption, Sec 3.4 and App. C in arxiv-2207.07048.pdf, per FR-003 and review-round5-C20 W1 (required)
- [X] T039 Replace the C20-R4 argument_note parenthesis with W2's text (revision 7), per FR-008 and review-round5-C20 W2 (required)
- [X] T040 Extend the Kapoor locator with Sec 2, Sec 3.4, Sec 4 Finding 1 and Fig. 1 caption, App. C, per FR-003 and review-round5-C20 W3 (optional)
- [X] T041 Add reasons[C20-R4].round5_review_response (answer_type per item) and wording_log entries with previous wording; validate C20.json (parses; every R4 link has source_url, access full_text, cache_sha256), per SC-006
