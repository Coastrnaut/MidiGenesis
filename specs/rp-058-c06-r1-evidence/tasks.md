# Tasks: Evidence C06-R1 (RP-058)

**Input**: Design documents from `specs/rp-058-c06-r1-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" (another agent is editing `docs/lab/paper/evidence/literature/C06.json`).
Single writer: RP-058..RP-061 edit `C06.json` serially in this order.

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-058-c06-r1-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c06/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C06.json`, `lit/search-log-C06.jsonl`, `lit/screening-C06.csv` to the scratch dir `sk-c06/backup-rp058/` and record their sha256
- [X] T002 Re-read the current C06-R1 object in `docs/lab/paper/evidence/literature/C06.json` (the other agent may have changed links or note) and list existing `work_key`s in `sk-c06/rp058-existing.txt`

## Phase 2: Foundational

- [X] T003 Load both candidates from `docs/lab/paper/evidence/literature/candidates/scout-hci/C06-R1.json` (arxiv:2206.05802) and `lit/candidates/scout-contra/C06.json` (item with `target_reason` C06-R1, arxiv:2310.08118); skip any whose `work_key` is in `sk-c06/rp058-existing.txt` and log the skip in `lit/screening-C06.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: each candidate merged with `revision: 3`, `merged_from`, or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T004 [P] [US1] Verify identity of arxiv:2206.05802 via OpenAlex (bearer header from `openalex_key`, never printed) and record title, authors, year, venue in `sk-c06/rp058-verify.json`
- [X] T005 [P] [US1] Verify identity of arxiv:2310.08118 via OpenAlex the same way in `sk-c06/rp058-verify.json`
- [X] T006 [US1] Locate each candidate's PDF in `docs/pdf/`, recompute sha256 and compare with the scout's `cache_sha256`; if missing or different, fetch `https://arxiv.org/pdf/<id>` once (>= 3 s spacing, 60 s wait on 429) into `docs/pdf/` and re-hash; record result in `sk-c06/rp058-verify.json`
- [X] T007 [US1] Extract text and read each locator yourself (Saunders: Sec 1 contribution 3, Sec 4.3, Fig 6; Valmeekam: Sec 5.1-5.3, Tables 1-3); confirm or correct the finding (<= 2 sentences, quotes < 15 words) in `sk-c06/rp058-verify.json`
- [X] T008 [US1] Merge Saunders et al. into C06-R1 `links` in `docs/lab/paper/evidence/literature/C06.json`: keep all scout fields, add `"revision": 3`, `"merged_from": "scout-hci"`, `"directness": "indirect"`, `"scout_directness": "direct"`, `verification`, `"review_status": "awaiting re-review"` (only if T004, T006, T007 passed)
- [X] T009 [US1] Merge Valmeekam et al. into C06-R1 `contrary` in `docs/lab/paper/evidence/literature/C06.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-contra"`, `verification`, `"review_status": "awaiting re-review"` (only if T005-T007 passed)
- [X] T010 [US1] Append one row per candidate decision to `docs/lab/paper/evidence/literature/screening-C06.csv` (`work_key,title,year,full_text,include|exclude,reason,C06-R1`)

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows only from counted or merged links and concedes the strongest counterevidence.
**Independent test**: quickstart step 4.

- [X] T011 [US2] Rewrite C06-R1 `argument_note` in `docs/lab/paper/evidence/literature/C06.json` in at most 4 sentences per research D6: joint entailment (Self-Refine, CRITIC, Self-Debug; Saunders et al. pending re-review), concession to Huang, Stechly and Valmeekam (a sound external check carries much of the gain), why the narrowed wording survives, and no music study

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: `no_direct_search` trail (no music link).
**Independent test**: quickstart step 5.

- [X] T012 [US3] Run >= 6 queries over >= 2 sources (OpenAlex works search and Crossref; one chaining step from Self-Refine citations) per research D5; append each to `docs/lab/paper/evidence/literature/search-log-C06.jsonl` with notes tag `RP-058 no-direct`
- [X] T013 [US3] Screen any music hit at title/abstract level into `docs/lab/paper/evidence/literature/screening-C06.csv`; if a direct study is found, stop and report it to the lead instead of merging unverified. Done: two direct music studies found and verified in full (identity, cached PDF hash, locators read): Ding 2026 doi:10.31224/7995 merged into links, Dai et al. 2026 arXiv 2607.11334 into contrary, both `found_by` the search and flagged to the lead
- [X] T014 [US3] Add `no_direct_search` to C06-R1 in `docs/lab/paper/evidence/literature/C06.json` with query refs, sources, result and date. Superseded: a direct link (Ding 2026) now exists, so no `no_direct_search` field is kept; the 8-query trail stays in the search log tagged `RP-058 no-direct`

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/evidence/literature/C06.json` parses and run all quickstart checks in `specs/rp-058-c06-r1-evidence/quickstart.md`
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

- [X] T018 Move Saunders et al. (arxiv:2206.05802) from C06-R1 `links` to `contrary` in `docs/lab/paper/evidence/literature/C06.json`, with a bearing worded "compute-matched best-of-N direct refinement appeared stronger (Sec 4.3.1, Fig 7b); the critique advantage needed best-of-N selection of critiques"; set `directness` "direct" with lead_fix "directness per C04-C06 rule (round-3 review)" per review links C06-R1 (contradicts)
- [X] T019 Remove Dai et al. 2026 (arxiv:2607.11334) from C06-R1 `contrary` (repair is a deterministic operator, not feedback to a reviser) per review contrary_reviews C06-R1 (contradicts)
- [X] T020 Correct the Valmeekam et al. C06-R1 contrary finding: 55% is the LLM+LLM loop's plan accuracy; the LLM verifier was 61% accurate and accepted 38 of 45 invalid plans (Table 2); detailed feedback added 12 points (6 of 50); 40% vs 74% crosses denominators, per review contrary_reviews C06-R1 (partial)
- [X] T021 Relabel Self-Debug (arxiv:2304.05128) under C06-R1 `direct` with lead_fix "directness per C04-C06 rule (round-3 review)" and add `music_domain` to every C06-R1 link from the review per lead directness rule (partial)
- [X] T022 Rewrite C06-R1 `argument_note` (<= 4 sentences): Saunders "appeared stronger"; drop the Dai concession; CRITIC beat best-of-N as a mean in the oracle setting; Ding is a single-author unrefereed preprint counted for the music case, per review argument_notes C06-R1 (partial)
- [X] T023 Add the 11 Self-Refine citing-chain results not yet in `docs/lab/paper/evidence/literature/screening-C06.csv` (MusicScaffold, CSP-MAS, the EMNLP 2026 video-editing planner, the video-to-audio hallucination paper, the agentic-AI assessment), title-level excludes tagged RP-058, per review no_direct_search_review C06-R1 (partial)

## Phase 9: Convergence (red team RP-143, `lit/redteam-C06.json` C06-R1)

- [X] T024 Verify (DataCite identity, sha256 of docs/pdf copy, Sec 4.1 Table 1 read) and merge Exact Feedback Is Not Control (arxiv:2609.28150) into C06-R1 `contrary` with `merged_from` "redteam-RP-143", `revision` 3, `review_status` "awaiting re-review"; answer the must_answer (local Qwen expectation) per redteam R1 missed_contrary/must_answer (missing)
- [X] T025 Verify and merge Hidaka et al. 2026 (arxiv:2608.30694, p. 7 mixed-effects -10.31) into C06-R1 `contrary` (music_domain true, indirect: preference feedback, not constraint violations) per redteam R1 missed_contrary/must_answer (missing)
- [X] T026 Add Kamoi et al. (doi:10.1162/tacl_a_00713, Sec 4 weak prompts p. 7; Verifiable Tasks p. 8) to C06-R1 `contrary` and record on the Self-Refine link that its setting is classed unfair and its task exceptionally verifiable per redteam R1 missed_contrary/cherry_picking (partial)
- [X] T027 Restate the CRITIC link finding as an oracle-setting mean with the ChatGPT TriviaQA loss (80.9 vs 82.0) and drop "pinpoint errors" as a measured claim per redteam R1 cherry_picking (partial)
- [X] T028 Add Ding 2026's absolute repair rates (16.00%, 19.17%: most repairs failed) to its R1 entailment and the argument note; scope it to "specific beats generic" per redteam R1 overstated_links (partial)
- [X] T029 State the scope of "direct" for Self-Refine (lexical constraint family, Exact Feedback plateau) in a directness_note per redteam R1 directness_disputes (partial)
- [X] T030 Narrow C06-R1 `revised_text` (wording_log entry citing RP-143), rewrite the argument_note (<= 4 sentences) and add `redteam_response` answering every R1 audit item, the verdict, must_answer and base_rate_comment per redteam R1 verdict/proposed_wording (missing)
- [X] T031 Keep Valmeekam Table 2 (C06-R1 contrary) and Ding (T017) marked "awaiting re-review"; log the red-team merges in `screening-C06.csv` and `search-log-C06.jsonl` (source Crossref/DataCite; OpenAlex budget exhausted) per FR-005, FR-010 (partial)

## Phase 10: Convergence (round-4 review, `lit/review-round4-C06.json` C06-R1)

- [X] T032 Downgrade Self-Refine (arxiv:2303.17651) under C06-R1 to partial, not counted (self-generated feedback on preference-scored tasks; gaps 1.5/12.0/2.4, the large one on Sentiment Reversal, a Kamoi weak-prompt task) and correct its directness_note: Kamoi's weak-prompt criticism names Dialogue Response and Sentiment Reversal (Tables 9-10), and Kamoi's Verifiable Tasks paragraph (Sec 5.1, p. 8) says constrained generation works because it is easily checked, which supports the checkable-constraint scope, per review links C06-R1 arxiv:2303.17651 (contradicts)
- [X] T033 Rewrite the Kamoi (doi:10.1162/tacl_a_00713) C06-R1 contrary finding, entailment and bearing: weak initial prompts in Dialogue Response and Sentiment Reversal inflate Self-Refine gains; constrained generation succeeds because coverage is checkable (tool-like feedback), per review contrary_reviews C06-R1 Kamoi (contradicts)
- [X] T034 Qualify Valmeekam (arxiv:2310.08118) in C06-R1 contrary: same group and Blocksworld setup as Stechly (arxiv:2402.08115), so counted once; its 38 of 45 invalid plans accepted is not replicated by Stechly Table 2 (64 of 345, 18.55%); correct the Stechly C06-R1 contrary finding: in Blocksworld first-error feedback (87%) beat binary (60%) and resampling (68% k=15, 72% k=25), so binary gave most of the gain only in Game of 24 and Graph Coloring (two of three domains), per review argument_notes C06-R1 and links C06-R4 arxiv:2310.08118 (contradicts)
- [X] T035 Replace "17% to 100%"/"39%" in C06-R1 `revised_text` with "controller-level mean final success ranged from 17.4% to 99.8% across 19 models, 39.3% for local models" (wording_log entry citing review round 4) and add to the Exact Feedback contrary that exact feedback raised joint success well above round-0 drafts (no no-feedback arm), per review claim_wording r1_revised_text_fix and contrary_reviews C06-R1 Exact Feedback (partial)
- [X] T036 Add to Hidaka (arxiv:2608.30694) C06-R1 contrary that the baseline is the best of 61 pieces chosen by the true value function (oracle selector) and the conditions differed structurally; add to the CRITIC link note that critique-conditioned revision beat rejection sampling on average in the oracle setting, per review contrary_reviews C06-R1 Hidaka and links C06-R1 arxiv:2305.11738 (partial)
- [X] T037 Rewrite C06-R1 `note` and `argument_note` (<= 4 sentences): counted CRITIC, Self-Debug, Ding 2026 (no pending tag); Self-Refine partial; binary feedback gave most of the gain in two of three domains (Stechly), Valmeekam counted once with Stechly; 17.4-99.8% controller means, per review argument_notes C06-R1 and reasons C06-R1 (partial)
- [X] T038 Correct inherited errors in C06-R1 `redteam_response` (Kamoi misattribution; "17% to 100%" rounding) and add round-4 entries for each change, per review redteam_response_review C06-R1 (contradicts)
- [X] T039 Log the Kamoi arXiv identity lookup (DataCite 10.48550/arxiv.2406.01297 IsVersionOf 10.1162/tacl_a_00713) in `search-log-C06.jsonl`, per review no_direct_search_review (missing)

## Phase 11: Convergence

- [X] T040 Add the Stechly Table 2 qualifier (64 of 345 invalid Blocksworld plans accepted, 18.55%) inside the Valmeekam (arxiv:2310.08118) C06-R1 contrary `finding` itself, where "38 of 45" is stated, per review links C06-R4 arxiv:2310.08118 ("must carry that qualifier wherever used") (partial)

## Phase 12: Convergence (round-5 review, `lit/review-round5-C06.json` C06-R1)

- [X] T041 Correct the Stechly (arxiv:2402.08115) C06-R1 contrary `finding`, `bearing` and `lead_fix`: Table 1 has four domains; add Mystery Blocksworld (binary 10%, first-error 8%, all-errors 6%, sampling 9%/14%); 'two of three' -> 'three of four' (wording_log), per review W1-W2, fixes_needed 1 (contradicts)
- [X] T042 Replace 'two of three domains' with 'three of four domains' in C06-R1 `argument_note` and in the round-4 `redteam_response` item on Blocksworld (wording_log), per review W3-W4, FR-006 (contradicts)
- [X] T043 Correct the Exact Feedback (arxiv:2609.28150) C06-R1 contrary `finding`: 33.3 -> 50.8 is Llama 3.1 8B's lexical row; local lexical mean about 24.6 -> 33.0 (computed from the 12 local rows; Table 1); controller means are equal-weight over the three family columns, the 240/120/120 weighting sits inside the lexical column (App. A.1), per review W6, fixes_needed 2 (contradicts)
- [X] T044 Add `id` (RT1-NN) and `answer_type` (a/b/c/d) to every C06-R1 `redteam_response` item and add round-5 items for the Stechly and Exact Feedback corrections, per review W11, fixes_needed 5 (missing)
- [X] T045 Log the round-5 reconciliation decision (OpenAlex not used: 429 per review; tables re-read with pdftotext -raw) in `search-log-C06.jsonl`, per FR-005 (missing)
