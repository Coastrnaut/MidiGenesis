# Tasks: Evidence C19-R1 (RP-110)

**Input**: specs/rp-110-c19-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-r1-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C19.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Read the current C19-R1 entry (links, contrary, note, argument_note) and write a pre-merge snapshot of all four reasons and claim-level fields (C19-R1 counted 2, direct 0; Foscarin partial, not counted) to sk-c19/before-rp110.json from lit/C19.json
- [X] T002 [P] List the 2 candidates from lit/candidates/scout-eval/C19-R1.json with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c19/r1-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C19.json just before editing; confirm the lead has said "proceed" and that only C19-R1 will be touched (spec: concurrent-edit edge case) in lit/C19.json
- [X] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C19-R1 link and contrary entry; record that Souza et al. 2019 WORKS (arXiv 1910.04223) is the same study as doi:10.1002/cpe.6544, in sk-c19/r1-candidates.txt

## Phase 3: User Story 1 - C19-R1 reaches three verified links (P1)

Goal: C19-R1 gains verified links beside Miles et al. and Missier et al.

Independent test: quickstart.md steps 1, 2, 4 and 7.

- [X] T005 [P] [US1] Verify identity of Souza et al. (Crossref 10.1002/cpe.6544; OpenAlex W3090519803, bearer header from the key file, never printed) and Morreale et al. (arXiv 2510.08062; OpenAlex W4416401403, check for a published twin); log each lookup with notes starting "RP-110" in lit/search-log-C19.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2010.00330.pdf (f147a3e9...) and docs/pdf/arxiv-2510.08062.pdf (f1a7c372...) and record the comparison in specs/rp-110-c19-r1-evidence/verification.md
- [X] T007 [US1] Read Souza et al. Abstract, Sec. 2 and Table 1 (pp. 3-6) and Sec. 5 (pp. 12-14) in docs/pdf/arxiv-2010.00330.pdf; confirm backward/forward provenance queries, 393 nodes / 946 GPUs and the under-1% overhead; record in specs/rp-110-c19-r1-evidence/verification.md
- [X] T008 [US1] Read Morreale et al. Abstract, Sec. 2 (p. 2) and Sec. 3 (pp. 3-4) in docs/pdf/arxiv-2510.08062.pdf; decide eligibility against the worker brief's opinion-only exclusion (research R3) and record the decision, directness "indirect" (not measured) and music_domain true in specs/rp-110-c19-r1-evidence/verification.md
- [X] T009 [US1] Merge each passing candidate into reasons[C19-R1].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-eval", "music_domain" (Souza false, Morreale true) and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; relabel Morreale directness to "indirect" with the reason in verification.notes, in lit/C19.json
- [X] T010 [US1] Add one screening row per candidate (columns work_key,title,year,stage,decision,reason,claim_reason; stage full_text; reason starting "RP-110:" with the verification result; claim_reason C19-R1), including any drop, to lit/screening-C19.csv

## Phase 4: User Story 2 - The missing direct link is shown, not hidden (P1)

Goal: either a link measured on music exists, or a one-line `no_direct_search` with a logged trail.

Independent test: quickstart.md steps 1 and 5; contract item 3.

- [X] T011 [US2] Run at least 6 new queries over OpenAlex and Crossref (research R4 list), examine the top results for a lawfully readable study that measures provenance tracing on music, and append one line per query {date, source, query, filters, returned, examined, notes "RP-110: ..."} to lit/search-log-C19.jsonl
- [X] T012 [US2] If T011 finds a qualifying open-access study, verify it as in T005-T008 and merge it with "revision": 3, merged_from "rp-110-search", music_domain true and directness "direct" (FR-004); otherwise add the one-line string reasons[C19-R1].no_direct_search summarising the queries, sources and date, in lit/C19.json
- [X] T013 [US2] Add screening rows for any study examined in full text during T011 (include or exclude with reason starting "RP-110:") to lit/screening-C19.csv

## Phase 5: User Story 3 - The strongest counterevidence is conceded (P1)

Goal: the note states the joint entailment and concedes the non-music, after-the-fact limits.

Independent test: quickstart.md step 3; contract item 4.

- [X] T014 [US3] Rewrite reasons[C19-R1].argument_note in 4 sentences or fewer (research R5): (1) Miles et al., Missier et al. and, if merged, Souza et al.; (2) Morreale et al. if merged, as an argument; (3) Foscarin et al. only as the limit; (4) concession that all counted and merged evidence is non-music or unmeasured, answered by recording provenance at edit time; create argument_note_revision = 4, in lit/C19.json
- [X] T015 [US3] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C19.json

## Phase 6: Polish

- [X] T016 Check that every lookup and query from T005-T013 appears in lit/search-log-C19.jsonl and every candidate in lit/screening-C19.csv
- [X] T017 Validate the JSON (parse), the CSV (7 columns on every row) and the unchanged other reasons and claim-level fields (diff against sk-c19/before-rp110.json) for lit/C19.json and lit/screening-C19.csv
- [X] T018 Run quickstart.md steps 1-7 and append the counts ("counted 2 + merged pending M", dropped, direct state, whether SC-002 was met) under a "Results" heading in specs/rp-110-c19-r1-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 → US3 (the note depends on all merges and the direct-search outcome) → Polish.
- Within US1: T005 and T006 in parallel; T007-T008 need T006; T009 needs T005-T008.
- US2's T011 can run in parallel with US1's T005-T008 (different registries); T012 needs T011 and T009.

## Parallel example

- T005, T006 and T011 touch different sources or files and can run together.

## Implementation strategy

MVP: US1 (verified merges). Then US2 (direct search or `no_direct_search`) and US3 (note). Stop at "implemented,
awaiting re-review"; the lead re-reviews, counts and runs tools/integrate.py.

## Phase 7: Convergence

- [X] T019 When the OpenAlex search budget resets, repeat the 6 RP-110 direct-link queries on OpenAlex, append them to lit/search-log-C19.jsonl, and update reasons[C19-R1].no_direct_search (or merge a qualifying music study) per FR-009 (partial: the queries ran on Crossref and DataCite because OpenAlex returned HTTP 429) - closed 2026-12-03 by substitution (T035): keyed OpenAlex retry HTTP 429 x5 (daily_budget), queries rerun on the arXiv API and Europe PMC, logged in search-log-C19.jsonl

## Phase 8: Convergence

- [X] T020 Verify identity (Crossref/DataCite; OpenAlex returned HTTP 429 on 2026-12-03), sha256 of the docs/pdf copy and the locator of Li et al. 2025 (doi:10.18653/v1/2025.findings-emnlp.775), Cooper et al. 2025 (arXiv 2505.12546) and Basu et al. 2021 (arXiv 2006.14651), and merge each passing work into reasons[C19-R1].contrary with merged_from "redteam-RP-156", revision 3, review_status "awaiting re-review", directness and music_domain per FR-008, in lit/C19.json per red team RP-156 C19-R1 missed_contrary and FR-001..FR-004 (missing)
- [X] T021 Relabel Foscarin et al. (doi:10.1145/3358664.3358671) directness from "direct" to "indirect" in reasons[C19-R1].links (a score diff, not provenance, so the mechanism is not measured on music), keeping it partial and uncounted, in lit/C19.json per FR-008, FR-013 and red team RP-156 C19-R1 directness_disputes (contradicts)
- [X] T022 Narrow reasons[C19-R1].revised_text to provenance of the steps the system records (plan, engine version, seed, edits), excluding material imported through an LLM's training data, which attribution does not reliably recover, and add a wording_log entry citing RP-156, in lit/C19.json per red team RP-156 C19-R1 verdict narrow and must_answer (partial)
- [X] T023 Rewrite reasons[C19-R1].argument_note (4 sentences or fewer) to state Souza et al. as capture cost only, Morreale et al. as an argument that bears on R2's limits, and the concession that pipeline provenance cannot see LLM-imported material (Li et al.; Cooper et al.), naming similarity screening as the only control with unmeasured recall, in lit/C19.json per FR-010 and red team RP-156 C19-R1 cherry_picking and overstated_links (partial)
- [X] T024 Add reasons[C19-R1].redteam_response answering every RP-156 C19-R1 audit item (3 missed_contrary, 1 cherry_picking, 2 overstated_links, 1 directness_dispute, base_rate_comment), the verdict and must_answer as {finding, response, action}, in lit/C19.json per red team RP-156 (missing)
- [X] T025 Log every T020 lookup in lit/search-log-C19.jsonl (notes "RP-110 redteam-RP-156") and add one screening row per T020 work (reason starting "RP-110:") to lit/screening-C19.csv per FR-014 (missing)
- [X] T026 Validate lit/C19.json parses (indent 1, UTF-8, LF), screening CSV keeps 7 columns, and only C19-R1 plus the wording_log changed for this feature per FR-011 and SC-006 (partial)

## Phase 9: Convergence

- [X] T027 Move Morreale et al. (arxiv:2510.08062) out of reasons[C19-R1].links (reviewed partial: position paper, no measurement) into reasons[C19-R2].contrary with all provenance fields kept, a bearing (similarity does not establish which source shaped an output) and counterevidence "n/a", coordinating with RP-111, in lit/C19.json per review-round3-C19 links[C19-R1 Morreale] and FR-005 (contradicts)
- [X] T028 Reword reasons[C19-R1].revised_text to the review wording (recorded provenance lets the recorded steps be queried and differenced; not LLM-imported material) and rewrite argument_note: Souza et al. for backward and forward lineage queries (not only overhead); R1 passes only as "recorded lineage can be queried and compared"; that MidiGenesis records plan, engine version, seed and validated edits rests on X1, X4 and the code, not literature; drop stale "awaiting re-review" markers for reviewed works, in lit/C19.json per review-round3-C19 argument_notes[C19-R1] and claim_wording.reason_wording (partial)
- [X] T029 Replace reasons[C19-R1].no_direct_search with the corrected count (5 Crossref direct-link queries plus 1 published-twin check and 2 DataCite queries, top 10 each; red team RP-156 ran 9 more; OpenAlex repeat pending T019) per review-round3-C19 no_direct_search_review and FR-009 (partial)
- [X] T030 Set Li et al. version to "arXiv v2 read; published version not compared"; add verified source_url (download sha256 equal to cache_sha256) to the Li, Cooper and Basu contrary entries; copy cache_source_url and cache_sha256 onto the Foscarin contrary duplicate; set review_status of reviewed red-team merges to "reviewed (review-round3-C19)", in lit/C19.json per review-round3-C19 contrary_reviews and provenance_check (partial)
- [X] T031 Update reasons[C19-R1].redteam_response items for Morreale (moved to R2 contrary) and add a review_response list answering each review-round3-C19 R1 finding, in lit/C19.json per review-round3-C19 redteam_answer_review (partial)

## Phase 10: Convergence

- [X] T032 Replace the stale "awaiting re-review" markers in reasons[C19-R1].note and reasons[C19-R1].redteam_response[].action with "reviewed in review-round3-C19" (every merged work is covered by that review), in lit/C19.json per review-round3-C19 argument_notes and redteam_answer_review (partial)

## Phase 11: Convergence

- [X] T033 Change the Morreale et al. redteam_response answer_type from d to c (one link moved, reason kept), version the Souza et al. source_url to https://arxiv.org/pdf/2010.00330v3 (download sha256 equals cache_sha256) and note on the Foscarin et al. link and contrary duplicate that the HAL PDF was fetched by browser (HAL serves a bot-check page to scripts), in lit/C19.json per review-round4-C19 redteam_answer_review and provenance_review (partial)
- [X] T034 Add round-4 items to reasons[C19-R1].review_response and a wording_log entry citing review-round4-C19, in lit/C19.json (missing)

## Phase 12: Convergence (review-round5-C19)

- [X] T035 Repeat the five RP-110 direct-link queries once on OpenAlex with the bearer key; on HTTP 429 log the attempt in lit/search-log-C19.jsonl and rerun the query strings on the arXiv API and Europe PMC (never keyless), then restate reasons[C19-R1].no_direct_search and close T019 by substitution, per FR-009 and review-round5-C19 no_direct_search_review (partial)
- [X] T036 Reword cache_source_note on the Foscarin et al. link and contrary duplicate (scripted request refused once in review-round4-C19, succeeded 2026-12-03 with sha256 equal to cache_sha256 in review-round5-C19), with wording_log entries, per review-round5-C19 provenance_review issue 2 (contradicts)
- [X] T037 Add review-round5 items with answer_type to reasons[C19-R1].review_response (issue 2, optional issue 5 AI session audit app_version at include/midigenesis/ai/audit.h:62, src/ai/audit.cpp:101, T019 retry), per review-round5-C19 claims (missing)
