# Tasks: Evidence C20-R3 (RP-116)

**Input**: specs/rp-116-c20-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c20-r3-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch:
`<scratch>/sk-c20/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed". No git writes. Edits to lit/C20.json are serialized with
RP-114, RP-115, RP-117.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C20-R3: counted 3, all direct, contrary empty) to sk-c20/before-rp116.json from lit/C20.json
- [X] T002 [P] Record the candidate from lit/candidates/scout-repro/C20-R3.json (arxiv:1306.1461, cache_file, cache_sha256, locator) in sk-c20/r3-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Confirm "proceed", re-read lit/C20.json, touch only the C20-R3 object in lit/C20.json

## Phase 3: User Story 1 - A music-computing negative finding is checked and merged (P1)

Goal: Sturm 2013 verified and merged as a direct music link, or dropped with reason.

Independent test: quickstart.md steps 1, 2, 5.

- [X] T004 [P] [US1] Verify identity of arXiv 1306.1461 via OpenAlex (bearer header, never printed, per-page at most 10) and run one OpenAlex title search for a peer-reviewed open-access version of the same study; log both with notes "RP-116" in lit/search-log-C20.jsonl
- [X] T005 [P] [US1] Recompute sha256 of docs/pdf/repro-sturm-gtzan-1306.1461.pdf against cache_sha256 (re-fetch from https://arxiv.org/pdf/1306.1461 only if missing or different, at least 3 s between fetches); record in specs/rp-116-c20-r3-evidence/verification.md
- [X] T006 [US1] Read Sec. 4 (p. 15), Sec. 4.2 (pp. 18-19), Fig. 5 and Sec. 5 (p. 22); confirm the 7-25 point accuracy drops and changed ranking; write the entailment naming the hypothesis removed (results on the faulty benchmark are comparable and rank systems reliably) and limitations (preprint; author's own systems tested), directness "direct", music_domain true, in specs/rp-116-c20-r3-evidence/verification.md
- [X] T007 [US1] Merge the passing candidate into reasons[C20-R3].links keeping all scout fields, adding "revision": 3, "merged_from": "scout-repro", "music_domain": true and a verification block; key by the published identifier if T004 found one, in lit/C20.json
- [X] T008 [US1] Add the candidate's screening row (7 columns; reason starting "RP-116:"; claim_reason C20-R3) to lit/screening-C20.csv

## Phase 4: User Story 2 - "No contrary study" is backed by a search (P2)

Goal: at least 6 logged contrary queries over 2 sources, or the sentence removed.

Independent test: quickstart.md step 4; contract item 3.

- [X] T009 [US2] Run at least 6 contrary queries over OpenAlex and Crossref (research.md D3 list), logging each {date, source, query, filters, returned, examined, notes "RP-116: contrary search ..."} in lit/search-log-C20.jsonl
- [X] T010 [US2] Screen the top hits per query by title/abstract; read plausible open-access contrary works in full; add a screening row per examined work (reason starting "RP-116:") to lit/screening-C20.csv
- [X] T011 [US2] Merge any verified contrary work into reasons[C20-R3].contrary with "revision": 3, "merged_from": "rp-116-search", music_domain and verification block; record publication-bias works only as context (research.md D4), in lit/C20.json

## Phase 5: User Story 3 - The argument note follows from the links (P1)

Independent test: quickstart.md step 3; contract item 4.

- [X] T012 [US3] Rewrite reasons[C20-R3].argument_note in at most 4 sentences: the three counted studies and the hypotheses they removed; Sturm (provisional) as the music instance; the contrary search result (none found in N queries, or the contrary work conceded); concession of publication bias and benchmark-bound scope; create "argument_note_revision": 2, in lit/C20.json
- [X] T013 [US3] Count sentences and check every named work is counted or merged by RP-116, in lit/C20.json

## Phase 6: Polish

- [X] T014 Check every lookup and query is in lit/search-log-C20.jsonl and every examined work in lit/screening-C20.csv
- [X] T015 Validate lit/C20.json parses, lit/screening-C20.csv has 7 columns per row, and other reasons and claim fields equal sk-c20/before-rp116.json
- [X] T016 Run quickstart.md steps 1-6 and append results ("counted 3 + merged pending M", music link, contrary search outcome) under "Results" in specs/rp-116-c20-r3-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (proceed) → US1 and US2 (independent; US2 can run beside US1's reading) → US3 → Polish.

## Parallel example

- T004, T005 and T009 use different sources and can run together.

## Implementation strategy

MVP: US1 (music link). Then US2 (contrary search) and US3 (note). Stop at "implemented, awaiting re-review".

## Phase 7: Convergence

- [X] T017 After the OpenAlex quota resets, look up arXiv 1306.1461 in OpenAlex (bearer header, per-page at most 10) and run the OpenAlex title search for a peer-reviewed version of Sturm's GTZAN study; log both with notes "RP-116" in lit/search-log-C20.jsonl and, if a published version exists, re-key the entry in lit/C20.json per FR-001 (partial)

## Phase 8: Convergence

- [X] T018 Verify (OpenAlex + DataCite identity, sha256, locator read) and merge Pawel et al. 2023 (arXiv 2305.04587; eLife version recorded), Henderson et al. 2018 and Bouthillier et al. 2021 as C20-R3 contrary entries with merged_from "redteam-RP-157", revision 3, review_status "awaiting re-review", per FR-004 and RP-157 R3 missed_contrary (missing)
- [X] T019 Set C20-R3 revised_text from the RP-157 proposed wording (negative finding delimits a hypothesis only when the test could have detected the effect; report configuration, runs and effect ruled out; single-configuration failures delimit only that configuration; most non-significant results inconclusive), status "conceded", and add a wording_log entry citing RP-157, per RP-157 R3 verdict and proposed_wording (partial)
- [X] T020 Rewrite C20-R3 argument_note (revision 3, at most 4 sentences): concede that the counted links are large negative re-evaluations (the favourable subset), label Clark et al. as about uptake, answer the informativeness objection with Pawel, Henderson and Bouthillier, per FR-008 and RP-157 R3 cherry_picking, overstated_links and directness_disputes (partial)
- [X] T021 Add reasons[C20-R3].redteam_response covering every audit item, verdict, base_rate_comment and must_answer, answering for MG-286 (H2 contradiction), MG-287, the Qwen tool-loop runs (MG-375, MG-607, P1a) and the P1a refusals the configuration, number of runs and effect ruled out (or that none was bounded), per RP-157 R3 must_answer (missing)
- [X] T022 Add screening-C20.csv rows and search-log-C20.jsonl entries for every RP-157 R3 candidate, including lead-only Aczel et al. 2018 and Lakens 2017, per FR-007 (missing)
- [X] T023 Validate C20.json (parses; C20-R1, R2, R4 and claim fields unchanged by this feature), CSV 7 columns; append RP-157 results to quickstart.md and verification.md per SC-005 (missing)

## Phase 9: Convergence

- [X] T024 Replace "Sturm's GTZAN re-evaluation (provisional, preprint)" with "(preprint)" and "Conceded contrary evidence (merged, provisional)" with "Conceded contrary evidence" in the C20-R3 argument_note (revision 4), keeping the favourable-subset concession and the Pawel design condition, per FR-008 and review-round3-C20 argument_notes C20-R3 (partial)
- [X] T025 Set count_status "not counted: partial (measures uptake, not informativeness)" on the C20-R3 Clark et al. 2023 link, keeping all provenance fields, per FR-010 and review-round3-C20 links C20-R3 (partial)
- [X] T026 Correct the C20-R3 Bouthillier contrary verification note ("added here for its bearing on R2" -> R3), per FR-004 and review-round3-C20 contrary C20-R3 (partial)
- [X] T027 Add reasons[C20-R3].round3_review_response and a wording_log entry; validate C20.json (parses; R1, R2, R4 unchanged by this feature) and append results to quickstart.md and verification.md, per SC-005 (missing)
