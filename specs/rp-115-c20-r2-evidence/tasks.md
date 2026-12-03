# Tasks: Evidence C20-R2 (RP-115)

**Input**: specs/rp-115-c20-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c20-r2-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch:
`<scratch>/sk-c20/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed". No git writes. Edits to lit/C20.json are serialized with
RP-114, RP-116, RP-117.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C20-R2: counted 2, both direct; MusPy, MARBLE partial; contrary mir_eval Sec 5) to sk-c20/before-rp115.json from lit/C20.json
- [X] T002 [P] List the 2 candidates from lit/candidates/scout-repro/C20-R2.json with work_key, cache_file, cache_sha256, locator, directness in sk-c20/r2-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Confirm "proceed", re-read lit/C20.json, touch only the C20-R2 object in lit/C20.json
- [X] T004 Duplicate check of both candidates against every C20-R2 link and contrary entry (by DOI and title) in sk-c20/r2-candidates.txt

## Phase 3: User Story 1 - C20-R2 reaches three verified links (P1)

Goal: at least 3 counted or merged supporting links, each labelled "confound:" or "isolation:".

Independent test: quickstart.md steps 1, 2, 4, 6.

- [X] T005 [P] [US1] Verify identity of mirdata (DataCite 10.5281/zenodo.3527749; OpenAlex) and Six et al. (Crossref 10.5334/tismir.4; OpenAlex; bearer header, never printed, per-page at most 10); log lookups with notes "RP-115" in lit/search-log-C20.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/repro-mirdata-ismir2019.pdf and docs/pdf/repro-six-replication-tismir2018.pdf against cache_sha256; record in specs/rp-115-c20-r2-evidence/verification.md
- [X] T007 [US1] Read mirdata Sec. 1 (pp. 99-100) and Sec. 4.2 (pp. 101-102); record which half it supports (expected "confound:" loader/data variants changed metric values; the shared loader is proposed, not tested as a swap), directness "direct", music_domain true, in specs/rp-115-c20-r2-evidence/verification.md
- [X] T008 [US1] Read Six et al. Sec. 3.1 (pp. 61-62); merge only if setup differences are shown to confound the comparison (half "confound:"); record directness "direct" (overrides scout "indirect", Clarifications) and music_domain true, or the exclusion reason, in specs/rp-115-c20-r2-evidence/verification.md
- [X] T009 [US1] Merge each passing candidate into reasons[C20-R2].links keeping all scout fields, adding "revision": 3, "merged_from": "scout-repro", "music_domain": true, a verification block, and an entailment starting "confound:" or "isolation:", in lit/C20.json
- [X] T010 [US1] Add one screening row per candidate (7 columns; reason starting "RP-115:"; claim_reason C20-R2) to lit/screening-C20.csv
- [X] T011 [US1] If fewer than 3 supporting links (counted plus merged) remain, run at least 6 queries over OpenAlex and Crossref (research.md D4 terms), log each {date, source, query, filters, returned, examined, notes "RP-115: ..."} in lit/search-log-C20.jsonl, read plausible open-access hits in full, and merge a verified hit with "merged_from": "rp-115-search"; otherwise record "search not needed" in specs/rp-115-c20-r2-evidence/verification.md

## Phase 4: User Story 2 - Directness follows the C20 rule (P1)

Independent test: contract item 2; spec SC-003.

- [X] T012 [US2] Record each merged entry's final directness against the scout label and the C20 rule, logging the Six et al. relabel in verification.notes in lit/C20.json and in specs/rp-115-c20-r2-evidence/verification.md
- [X] T013 [US2] Record the MARBLE label inconsistency (round-2 "indirect" under the older rule) for the lead without editing MARBLE, in specs/rp-115-c20-r2-evidence/verification.md

## Phase 5: User Story 3 - The argument note keeps the isolation step honest (P1)

Independent test: quickstart.md step 3; contract item 4.

- [X] T014 [US3] Rewrite reasons[C20-R2].argument_note in at most 4 sentences (research.md D5): mir_eval and Musgrave carry isolation; merged music links (provisional) show the confound; MARBLE only illustrates; concede that a fixed interface fixes its own design choices and dataset biases (mir_eval Sec 5; MARBLE Sec 5); create "argument_note_revision": 3, in lit/C20.json
- [X] T015 [US3] Count sentences and check every named work is counted or merged by RP-115, in lit/C20.json

## Phase 6: Polish

- [X] T016 Check all lookups and queries are logged in lit/search-log-C20.jsonl and all candidates screened in lit/screening-C20.csv
- [X] T017 Validate lit/C20.json parses, lit/screening-C20.csv has 7 columns per row, and other reasons and claim fields equal sk-c20/before-rp115.json
- [X] T018 Run quickstart.md steps 1-6 and append results ("counted 2 + merged pending M", target met or shortfall, MARBLE note) under "Results" in specs/rp-115-c20-r2-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (proceed) → US1 → US2 → US3 → Polish. T011 depends on T009. T014 depends on T009-T011.

## Parallel example

- T002, T005 and T006 can run together.

## Implementation strategy

MVP: US1 (reach 3 links or report the shortfall). Then labels (US2) and note (US3). Stop at "implemented, awaiting
re-review".

## Phase 7: Convergence

- [X] T019 Verify (OpenAlex + DataCite identity, sha256, locator read) and merge Biderman et al. 2024, Engstrom et al. 2020, Dehghani et al. 2021, Henderson et al. 2018 and Bouthillier et al. 2021 into C20-R2 contrary (mixed or opposing, with bearing) with merged_from "redteam-RP-157", revision 3, review_status "awaiting re-review"; log Sturm 2014 "horse" as lead-only, per FR-005 and RP-157 R2 missed_contrary and cherry_picking (missing)
- [X] T020 Rewrite C20-R2 argument_note (revision 4): mir_eval "avoids differences between implementations by fixing one documented implementation"; MARBLE not counted; state the Musgrave directness convention (research-software reproducibility, not music); concede interaction and variance from the merged works, per FR-009, FR-012 and RP-157 R2 overstated_links and directness_disputes (partial)
- [X] T021 Set C20-R2 revised_text from the RP-157 proposed wording (repeated over seeds and data; conditional on fixed data, prompts and metrics; may not transfer) and add a wording_log entry citing RP-157, per RP-157 R2 proposed_wording (partial)
- [X] T022 Add reasons[C20-R2].redteam_response with one {finding, answer_type, response, action} per audit item, verdict, base_rate_comment and must_answer; answer the must_answer honestly (no repeated-seed component-swap study run; X2/X3 average seeds 1-3 per brief only; interaction untested; proposed experiment) (missing)
- [X] T023 Add screening-C20.csv rows and search-log-C20.jsonl entries for every RP-157 R2 candidate, including the lead-only Sturm 2014, per FR-007 (missing)
- [X] T024 Validate C20.json (parses; R1, R3, R4 and claim fields unchanged by this feature), CSV 7 columns, and append the RP-157 results to quickstart.md and verification.md per SC-005 (missing)

## Phase 8: Convergence

- [X] T025 Relabel the C20-R2 MARBLE link (arxiv:2306.10548) directness indirect (benchmark interface, no reproducibility test) and add doi 10.48550/arxiv.2306.10548, recording that review-round3-C20 supersedes FR-012's "unchanged" for these two fields only (verdict stays partial), per FR-008 and review-round3-C20 links C20-R2 (contradicts)
- [X] T026 Rewrite the C20-R2 argument_note (revision 5): four counted links (mir_eval, Musgrave, mirdata, Six; mirdata and Six the confound half only), remove "(provisional)" markers, MARBLE "partial, indirect", keep the Henderson/Bouthillier/Biderman/Dehghani concessions, per FR-009 and review-round3-C20 argument_notes C20-R2 (partial)
- [X] T027 Relabel C20-R2 contrary Dehghani et al. 2021 directness indirect (ranking sensitivity to task selection, not reproducibility), per FR-008 and review-round3-C20 contrary C20-R2 (contradicts)
- [X] T028 Add reasons[C20-R2].round3_review_response (one item per review-round3-C20 R2 link and contrary entry) and a wording_log entry; validate C20.json (parses; R1, R3, R4 unchanged by this feature; R2 links keep source_url/access/cache_sha256) and append results to quickstart.md and verification.md, per SC-005 (missing)

## Phase 9: Convergence

- [X] T029 Set music_domain true on the C20-R2 MARBLE link (music audio benchmark) with a change note, per FR-004 and review-round4-C20 links C20-R2 (missing)

## Phase 10: Round-5 review (review-round5-C20, 2026-12-03)

- [X] T030 Add proceedings_doi 10.52202/075280-1722, pages 39626-39647 and cache_file arxiv-2306.10548.pdf to the C20-R2 MARBLE link (verdict partial and directness indirect unchanged), with a change note and reasons[C20-R2].round5_review_response, per FR-004 and review-round5-C20 W8 (optional)
