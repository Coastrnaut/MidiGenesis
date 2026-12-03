# Tasks: Evidence C19-R2 (RP-111)

**Input**: specs/rp-111-c19-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-r2-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C19.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C19-R2 counted 3, all direct; contrary Velardo et al.) to sk-c19/before-rp111.json from lit/C19.json
- [X] T002 [P] List the 3 candidates (1 from lit/candidates/scout-eval/C19-R2-offscope.json, 2 from lit/candidates/scout-contra/C19.json) with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c19/r2-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C19.json just before editing; confirm the lead has said "proceed" and that only C19-R2 will be touched, in lit/C19.json
- [X] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C19-R2 link and contrary entry; log the result in sk-c19/r2-candidates.txt

## Phase 3: User Story 2 - The validity limits of similarity are conceded (P1)

Goal: contrary evidence on similarity validity (Flexer; Daikoku et al.) is verified and merged.

Independent test: quickstart.md steps 1, 2, 4; contract items 1-3.

- [X] T005 [P] [US2] Verify identity of Flexer 2014 (DataCite/OpenAlex for 10.5281/zenodo.1416969; Zenodo record 1416970 recorded) and Daikoku et al. 2020 (DataCite/OpenAlex for 10.31234/osf.io/76fmq; look for a published twin and record it); log each lookup with notes starting "RP-111" in lit/search-log-C19.jsonl
- [X] T006 [P] [US2] Recompute sha256 of docs/pdf/zenodo-1416970-flexer14.pdf (5ecdcd59...) and docs/pdf/osf-76fmq-v5.pdf (1e1b6dc0...) and record the comparison in specs/rp-111-c19-r2-evidence/verification.md
- [X] T007 [US2] Read Flexer Abstract, Sec. 4.1 and Table 2, Sec. 4.2, and Daikoku et al. Sec. 4.1, Figure 2 and Sec. 4.2; confirm the grader-agreement upper bound and the r < .2 human-machine correlations; decide directness "direct" (audio, measured on music) and record the relabel from the scout's "indirect", in specs/rp-111-c19-r2-evidence/verification.md
- [X] T008 [US2] Merge each passing contrary candidate into reasons[C19-R2].contrary keeping all scout fields (bearing, rebuttal_hint) and adding "revision": 3, "merged_from": "scout-contra", "music_domain": true and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}, in lit/C19.json
- [X] T009 [US2] Add one screening row per contrary candidate (7 columns; stage full_text; reason starting "RP-111:"; claim_reason C19-R2) to lit/screening-C19.csv

## Phase 4: User Story 1 - Similarity flags are tied to a music-measured study (P2)

Goal: Deng et al. is verified and merged as a supporting link.

Independent test: quickstart.md steps 1, 2, 4 and 7.

- [X] T010 [P] [US1] Verify identity of Deng et al. (arXiv 2312.06646; OpenAlex W4389707967; version v5 recorded); log the lookup with notes starting "RP-111" in lit/search-log-C19.jsonl
- [X] T011 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2312.06646.pdf (d5911ab8...) and record it in specs/rp-111-c19-r2-evidence/verification.md
- [X] T012 [US1] Read Deng et al. Abstract and Sec. 4.3 (pp. 12-14); confirm the listening-study and attribution findings (perceived similarity captured the most influential samples; some low-similarity samples had high attribution) and the modality; record in specs/rp-111-c19-r2-evidence/verification.md
- [X] T013 [US1] Merge Deng et al. (if passing) into reasons[C19-R2].links with all scout fields plus "revision": 3, "merged_from": "scout-eval", "music_domain": true, a verification block, directness "direct" and its miss stated in counterevidence; note the lead's assignment to C19-R2 next to the scout claim_reason, in lit/C19.json
- [X] T014 [US1] Add the screening row for Deng et al. (reason starting "RP-111:") to lit/screening-C19.csv

## Phase 5: User Story 2 (continued) - Argument note

- [X] T015 [US2] Rewrite reasons[C19-R2].argument_note in 4 sentences or fewer (research R4): detection evidence (Yin et al., Malandrino et al., Deng et al. if merged); Velardo et al. as basis; concession naming Velardo's missing ground truth, Flexer and Daikoku et al. as two findings, Deng et al.'s miss, and the audio-to-symbolic gap; "possible overlap, not proof of copying or originality"; create argument_note_revision = 4, in lit/C19.json
- [X] T016 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C19.json

## Phase 6: Polish

- [X] T017 Check that every lookup from T005-T014 appears in lit/search-log-C19.jsonl and every candidate in lit/screening-C19.csv
- [X] T018 Validate the JSON (parse), the CSV (7 columns on every row) and the unchanged other reasons and claim-level fields (diff against sk-c19/before-rp111.json) for lit/C19.json and lit/screening-C19.csv
- [X] T019 Run quickstart.md steps 1-7 and append the counts ("counted 3 + merged pending M" links, merged contrary, dropped) under a "Results" heading in specs/rp-111-c19-r2-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US2 merges (Phase 3) and US1 merge (Phase 4) → note (Phase 5) → Polish.
- T005, T006, T010 and T011 can run in parallel; T007 needs T006; T012 needs T011; T015 needs T008 and T013.

## Parallel example

- T005, T006, T010 and T011 touch different registries or files and can run together.

## Implementation strategy

MVP: the contrary merges and the concession (US2, P1). Then the supporting merge (US1, P2) and the note. Stop at
"implemented, awaiting re-review"; the lead re-reviews, counts and runs tools/integrate.py.

## Phase 7: Convergence

- [X] T020 Record the OpenAlex identity (W2293132876 for Flexer; W3160765307 for Daikoku et al.) in the `openalex` field and verification.identity_source of both contrary entries, and log the lookups tagged RP-111, in lit/C19.json and lit/search-log-C19.jsonl per FR-001 (partial)

## Phase 8: Convergence

- [X] T021 Verify identity (Crossref/DataCite; OpenAlex HTTP 429 on 2026-12-03), sha256 of the docs/pdf copy and the locator of Yuan et al. 2023 (doi:10.5334/tismir.151, Sec. 5.1), Barron-Cedeno et al. 2013 (doi:10.1162/COLI_a_00153, p. 939 fn. 25) and Batlle-Roca et al. 2024 (arXiv 2407.14364, Sec. 4.1, 6), and merge each into reasons[C19-R2].contrary with a bearing, merged_from "redteam-RP-156", revision 3, review_status "awaiting re-review", directness and music_domain per FR-008, in lit/C19.json per red team RP-156 C19-R2 missed_contrary and FR-001..FR-005 (missing)
- [X] T022 Narrow reasons[C19-R2].revised_text to near-literal overlap with a stated reference set at a non-trivial, unmeasured error rate (Yuan et al.: 30/40 at an in-sample cutoff), transformed borrowings and material outside the references passing unflagged, with a wording_log entry citing RP-156, in lit/C19.json per red team RP-156 C19-R2 verdict narrow and must_answer (partial)
- [X] T023 Rewrite reasons[C19-R2].argument_note (4 sentences or fewer) to lead with Deng et al.'s near-zero headline correlation (Spearman 0.014-0.068) before the listening-study subset, place Malandrino et al.'s 22/25 and 23/25 beside Yuan et al.'s 30/40, present Velardo et al. as context rather than detection evidence, add the Yin et al. human baseline (69.9%), and replace the "both contrary studies are audio" modality sentence now that Yuan et al. measures symbolic melody, in lit/C19.json per FR-009, FR-013 and red team RP-156 C19-R2 cherry_picking and overstated_links (partial)
- [X] T024 Record in the Deng et al. link that it is direct on domain (symbolic music) but measures trained-model influence, so transfer to screening declared references is argued, not measured, in lit/C19.json per FR-008 and red team RP-156 C19-R2 directness_disputes (partial)
- [X] T025 Add reasons[C19-R2].redteam_response answering every RP-156 C19-R2 audit item (3 missed_contrary including the inconsistent audio exclusion of Batlle-Roca et al., 2 cherry_picking, 1 overstated_link, 1 directness_dispute, base_rate_comment), the verdict and must_answer, in lit/C19.json per red team RP-156 (missing)
- [X] T026 Log every T021 lookup in lit/search-log-C19.jsonl (notes "RP-111 redteam-RP-156") and add a screening row per T021 work (reason "RP-111: ...", including a row reversing the earlier Batlle-Roca audio exclusion) to lit/screening-C19.csv per FR-014 (missing)
- [X] T027 Validate lit/C19.json parses, the screening CSV keeps 7 columns, and only C19-R2 (plus wording_log) changed for this feature per FR-011 (partial)

## Phase 9: Convergence

- [X] T028 Move Deng et al. (arxiv:2312.06646, reviewed partial: headline contrary) from reasons[C19-R2].links to reasons[C19-R2].contrary keeping every provenance field, with a bearing (similarity correlated near zero with retraining attribution; missed hidden influencers) and counterevidence noting the narrow supportive arm; receive Morreale et al. from C19-R1 (RP-110 T027) as contrary, in lit/C19.json per review-round3-C19 links[C19-R2 Deng] (contradicts)
- [X] T029 Record Velardo et al. as partial (verdict_proposed "partial", note: not counted; one survey sentence does not answer why; its ground-truth finding is carried in contrary) and replace the redteam_response "counted context only" answer with a real concession (c), in lit/C19.json per review-round3-C19 links[C19-R2 Velardo] and redteam_answer_review (partial)
- [X] T030 Reword reasons[C19-R2].revised_text to the review wording ("an independent symbolic test"; re-rhythmed, re-harmonised or outside-reference borrowings pass) and rewrite argument_note: Yuan "an independent test"; Barron-Cedeno's 0.66 vs 0.48 is across two PAN competitions, the second adding paraphrased cases; Deng and Velardo as counterevidence; screen scope from code (library function screenOriginality, no shipped GUI/CLI/MCP caller, product diversity caller passes an empty reference list; compares each pitched track's top line as 6-grams of pitch interval and duration-ratio class, so transposed and uniformly time-scaled copies are caught and re-rhythmed, ornamented, re-harmonised or inner-voice borrowings are not); drop stale markers, in lit/C19.json per review-round3-C19 argument_notes[C19-R2] and claim_wording (partial)
- [X] T031 Add verified source_url (download sha256 equal to cache_sha256) to the Yuan, Barron-Cedeno and Batlle-Roca contrary entries, fix the Barron-Cedeno finding/bearing wording, and set review_status "reviewed (review-round3-C19)" on reviewed merges, in lit/C19.json per review-round3-C19 contrary_reviews and provenance_check (partial)
- [X] T032 Add reasons[C19-R2].review_response answering each review-round3-C19 R2 finding and update the Deng and Velardo redteam_response items, in lit/C19.json per review-round3-C19 redteam_answer_review (partial)

## Phase 10: Convergence

- [X] T033 Replace the stale "awaiting re-review" markers in reasons[C19-R2].note and reasons[C19-R2].redteam_response[].action with "reviewed in review-round3-C19" (every merged work is covered by that review), in lit/C19.json per review-round3-C19 argument_notes and redteam_answer_review (partial)

## Phase 11: Convergence

- [X] T034 Replace "re-harmonised" in reasons[C19-R2].revised_text with the review wording (re-rhythmed, ornamented, placed in an inner voice or outside the reference set can pass unflagged) and in argument_note with the review code description (transposed and uniformly time-scaled top-line copies caught; re-rhythmed or ornamented copies change the n-grams and can pass; inner voices not compared; a re-harmonised melody is caught while it stays its track top line; coarse ratio and interval clamps), per review-round4-C19 argument_notes[C19-R2] and claim_wording (contradicts)
- [X] T035 State R2 weaknesses openly in argument_note: exactly 2 counted links (one downgrade blocks the gate), Malandrino et al. evaluated by its authors, Yin et al. flags not validated against copying ground truth, neither tests the MidiGenesis detector, eight contrary entries against two links, per review-round4-C19 reasons[C19-R2] (partial)
- [X] T036 Correct the Deng et al. contrary finding/bearing (Table 2 is the Anticipatory Music Transformer fine-tuned on TheoryTab; MAESTRO only Table 1 and App. E), version source_url to v5 for Deng and v1 for Morreale (sha256 verified), add cache_file velardo2016.pdf to the Velardo contrary duplicate, change Deng answer_type d to c and reword the R2 must_answer response (a paper using the screen must report reference set, detector and threshold itself; the report stores neither), with R2 review_response items, in lit/C19.json per review-round4-C19 contrary_reviews and redteam_answer_review (contradicts)

## Phase 12: Convergence (review-round5-C19)

- [X] T037 Correct the Deng et al. contrary finding to "MAESTRO enters only the attribution validation (Table 1) and the setup in App. C" and the round-4 review_response item to "Table 1 and App. C", with wording_log entries, per review-round5-C19 issue 1 (contradicts)
- [X] T038 Add to reasons[C19-R2].argument_note the reference-normalised overlap and 0.35 default flag threshold (src/analysis/analysis.cpp:635, 640; analysis.h:86) and "a flag and a fixed disclaimer" (analysis.cpp:624), verified on origin/main, per review-round5-C19 issue 3 (partial)
- [X] T039 Append to the R2 must_answer redteam_response that recall for partial quotations is bounded by the 35% threshold before RQ19, and add review-round5 items with answer_type to reasons[C19-R2].review_response, per review-round5-C19 redteam_answer_review (partial)
