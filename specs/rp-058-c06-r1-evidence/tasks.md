# Tasks: Evidence C06-R1 (RP-058)

**Input**: Design documents from `specs/rp-058-c06-r1-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" (another agent is editing `docs/lab/paper/lit/C06.json`).
Single writer: RP-058..RP-061 edit `C06.json` serially in this order.

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-058-c06-r1-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c06/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/lit/C06.json`, `lit/search-log-C06.jsonl`, `lit/screening-C06.csv` to the scratch dir `sk-c06/backup-rp058/` and record their sha256
- [X] T002 Re-read the current C06-R1 object in `docs/lab/paper/lit/C06.json` (the other agent may have changed links or note) and list existing `work_key`s in `sk-c06/rp058-existing.txt`

## Phase 2: Foundational

- [X] T003 Load both candidates from `docs/lab/paper/lit/candidates/scout-hci/C06-R1.json` (arxiv:2206.05802) and `lit/candidates/scout-contra/C06.json` (item with `target_reason` C06-R1, arxiv:2310.08118); skip any whose `work_key` is in `sk-c06/rp058-existing.txt` and log the skip in `lit/screening-C06.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: each candidate merged with `revision: 3`, `merged_from`, or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T004 [P] [US1] Verify identity of arxiv:2206.05802 via OpenAlex (bearer header from `openalex_key`, never printed) and record title, authors, year, venue in `sk-c06/rp058-verify.json`
- [X] T005 [P] [US1] Verify identity of arxiv:2310.08118 via OpenAlex the same way in `sk-c06/rp058-verify.json`
- [X] T006 [US1] Locate each candidate's PDF in `docs/pdf/`, recompute sha256 and compare with the scout's `cache_sha256`; if missing or different, fetch `https://arxiv.org/pdf/<id>` once (>= 3 s spacing, 60 s wait on 429) into `docs/pdf/` and re-hash; record result in `sk-c06/rp058-verify.json`
- [X] T007 [US1] Extract text and read each locator yourself (Saunders: Sec 1 contribution 3, Sec 4.3, Fig 6; Valmeekam: Sec 5.1-5.3, Tables 1-3); confirm or correct the finding (<= 2 sentences, quotes < 15 words) in `sk-c06/rp058-verify.json`
- [X] T008 [US1] Merge Saunders et al. into C06-R1 `links` in `docs/lab/paper/lit/C06.json`: keep all scout fields, add `"revision": 3`, `"merged_from": "scout-hci"`, `"directness": "indirect"`, `"scout_directness": "direct"`, `verification`, `"review_status": "awaiting re-review"` (only if T004, T006, T007 passed)
- [X] T009 [US1] Merge Valmeekam et al. into C06-R1 `contrary` in `docs/lab/paper/lit/C06.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-contra"`, `verification`, `"review_status": "awaiting re-review"` (only if T005-T007 passed)
- [X] T010 [US1] Append one row per candidate decision to `docs/lab/paper/lit/screening-C06.csv` (`work_key,title,year,full_text,include|exclude,reason,C06-R1`)

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows only from counted or merged links and concedes the strongest counterevidence.
**Independent test**: quickstart step 4.

- [X] T011 [US2] Rewrite C06-R1 `argument_note` in `docs/lab/paper/lit/C06.json` in at most 4 sentences per research D6: joint entailment (Self-Refine, CRITIC, Self-Debug; Saunders et al. pending re-review), concession to Huang, Stechly and Valmeekam (a sound external check carries much of the gain), why the narrowed wording survives, and no music study

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: `no_direct_search` trail (no music link).
**Independent test**: quickstart step 5.

- [X] T012 [US3] Run >= 6 queries over >= 2 sources (OpenAlex works search and Crossref; one chaining step from Self-Refine citations) per research D5; append each to `docs/lab/paper/lit/search-log-C06.jsonl` with notes tag `RP-058 no-direct`
- [X] T013 [US3] Screen any music hit at title/abstract level into `docs/lab/paper/lit/screening-C06.csv`; if a direct study is found, stop and report it to the lead instead of merging unverified. Done: two direct music studies found and verified in full (identity, cached PDF hash, locators read): Ding 2026 doi:10.31224/7995 merged into links, Dai et al. 2026 arXiv 2607.11334 into contrary, both `found_by` the search and flagged to the lead
- [X] T014 [US3] Add `no_direct_search` to C06-R1 in `docs/lab/paper/lit/C06.json` with query refs, sources, result and date. Superseded: a direct link (Ding 2026) now exists, so no `no_direct_search` field is kept; the 8-query trail stays in the search log tagged `RP-058 no-direct`

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/lit/C06.json` parses and run all quickstart checks in `specs/rp-058-c06-r1-evidence/quickstart.md`
- [X] T016 Record in `specs/rp-058-c06-r1-evidence/tasks.md` (converge) the flag for the lead: counted Self-Refine and CRITIC are labelled direct under the round-1 reading but are not music; status "implemented, awaiting re-review"

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged items) ; US3 independent of US1 but its T014 edits the same file, so run after T009.
- T004 and T005 in parallel; T006-T009 sequential (same file at T008-T009).

## Parallel example

- T004 and T005 (identity lookups) together; T012 queries can run while T007 reading is in progress (different files).

## Implementation strategy

MVP = US1 (verified merges). Then US2 note, then US3 trail, then polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 7: Convergence

- [ ] T017 Lead re-review: confirm or reject the two non-scout items added under C06-R1 with `found_by` (Ding 2026 doi:10.31224/7995 in `links`, Dai et al. 2026 arXiv 2607.11334 in `contrary`), found and verified during the directness search beyond the two scout candidates; status "implemented, awaiting re-review" per FR-003, FR-010 (unrequested)

## Phase 8: Convergence (round-3 review, `lit/review-round3-C06.json`)

- [X] T018 Move Saunders et al. (arxiv:2206.05802) from C06-R1 `links` to `contrary` in `docs/lab/paper/lit/C06.json`, with a bearing worded "compute-matched best-of-N direct refinement appeared stronger (Sec 4.3.1, Fig 7b); the critique advantage needed best-of-N selection of critiques"; set `directness` "direct" with lead_fix "directness per C04-C06 rule (round-3 review)" per review links C06-R1 (contradicts)
- [X] T019 Remove Dai et al. 2026 (arxiv:2607.11334) from C06-R1 `contrary` (repair is a deterministic operator, not feedback to a reviser) per review contrary_reviews C06-R1 (contradicts)
- [X] T020 Correct the Valmeekam et al. C06-R1 contrary finding: 55% is the LLM+LLM loop's plan accuracy; the LLM verifier was 61% accurate and accepted 38 of 45 invalid plans (Table 2); detailed feedback added 12 points (6 of 50); 40% vs 74% crosses denominators, per review contrary_reviews C06-R1 (partial)
- [X] T021 Relabel Self-Debug (arxiv:2304.05128) under C06-R1 `direct` with lead_fix "directness per C04-C06 rule (round-3 review)" and add `music_domain` to every C06-R1 link from the review per lead directness rule (partial)
- [X] T022 Rewrite C06-R1 `argument_note` (<= 4 sentences): Saunders "appeared stronger"; drop the Dai concession; CRITIC beat best-of-N as a mean in the oracle setting; Ding is a single-author unrefereed preprint counted for the music case, per review argument_notes C06-R1 (partial)
- [X] T023 Add the 11 Self-Refine citing-chain results not yet in `docs/lab/paper/lit/screening-C06.csv` (MusicScaffold, CSP-MAS, the EMNLP 2026 video-editing planner, the video-to-audio hallucination paper, the agentic-AI assessment), title-level excludes tagged RP-058, per review no_direct_search_review C06-R1 (partial)

## Phase 9: Convergence (red team RP-143, `lit/redteam-C06.json` C06-R1)

- [X] T024 Verify (DataCite identity, sha256 of docs/pdf copy, Sec 4.1 Table 1 read) and merge Exact Feedback Is Not Control (arxiv:2609.28150) into C06-R1 `contrary` with `merged_from` "redteam-RP-143", `revision` 3, `review_status` "awaiting re-review"; answer the must_answer (local Qwen expectation) per redteam R1 missed_contrary/must_answer (missing)
- [X] T025 Verify and merge Hidaka et al. 2026 (arxiv:2608.30694, p. 7 mixed-effects -10.31) into C06-R1 `contrary` (music_domain true, indirect: preference feedback, not constraint violations) per redteam R1 missed_contrary/must_answer (missing)
- [X] T026 Add Kamoi et al. (doi:10.1162/tacl_a_00713, Sec 4 weak prompts p. 7; Verifiable Tasks p. 8) to C06-R1 `contrary` and record on the Self-Refine link that its setting is classed unfair and its task exceptionally verifiable per redteam R1 missed_contrary/cherry_picking (partial)
- [X] T027 Restate the CRITIC link finding as an oracle-setting mean with the ChatGPT TriviaQA loss (80.9 vs 82.0) and drop "pinpoint errors" as a measured claim per redteam R1 cherry_picking (partial)
- [X] T028 Add Ding 2026's absolute repair rates (16.00%, 19.17%: most repairs failed) to its R1 entailment and the argument note; scope it to "specific beats generic" per redteam R1 overstated_links (partial)
- [X] T029 State the scope of "direct" for Self-Refine (lexical constraint family, Exact Feedback plateau) in a directness_note per redteam R1 directness_disputes (partial)
- [X] T030 Narrow C06-R1 `revised_text` (wording_log entry citing RP-143), rewrite the argument_note (<= 4 sentences) and add `redteam_response` answering every R1 audit item, the verdict, must_answer and base_rate_comment per redteam R1 verdict/proposed_wording (missing)
- [X] T031 Keep Valmeekam Table 2 (C06-R1 contrary) and Ding (T017) marked "awaiting re-review"; log the red-team merges in `screening-C06.csv` and `search-log-C06.jsonl` (source Crossref/DataCite; OpenAlex budget exhausted) per FR-005, FR-010 (partial)
