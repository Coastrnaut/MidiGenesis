# Tasks: Evidence C06-R3 (RP-060)

**Input**: Design documents from `specs/rp-060-c06-r3-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-059 finished writing `docs/lab/paper/evidence/literature/C06.json`.

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-060-c06-r3-evidence`,
`SPECIFY_FEATURE_NO_PERSIST=1`; Python `-I`; scratch `.../scratchpad/sk-c06/`.

## Phase 1: Setup

- [X] T001 Back up the three C06 lit files to `sk-c06/backup-rp060/` with sha256
- [X] T002 List existing C06-R3 `work_key`s (links and contrary) from `docs/lab/paper/evidence/literature/C06.json` into `sk-c06/rp060-existing.txt`

## Phase 2: Foundational

- [X] T003 Load the five records from `docs/lab/paper/evidence/literature/candidates/scout-llm/C06-R3.json` into `sk-c06/rp060-candidates.json`, tagging the intended list per research D2 (links: 2026.emnlp-main.2337, arxiv:2410.08105, 2024.emnlp-main.714; contrary: arxiv:2408.03314, arxiv:2309.10691); skip and log any already present

## Phase 3: User Story 1 - Candidates verified and placed (P1)

**Goal**: five candidates decided; placement follows the finding as read.
**Independent test**: quickstart steps 1, 2, 4.

- [X] T004 [P] [US1] Identity for arxiv:2410.08105, arxiv:2408.03314, arxiv:2309.10691 via OpenAlex into `sk-c06/rp060-verify.json`
- [X] T005 [P] [US1] Identity for doi:10.18653/v1/2024.emnlp-main.714 via Crossref and for doi:10.18653/2026.emnlp-main.2337 via Crossref, else OpenAlex title search or the ACL Anthology (record the resolving identifier, scout's as `scout_work_key`), into `sk-c06/rp060-verify.json`
- [X] T006 [US1] PDF in `docs/pdf/` with sha256 compare for all five; lawful re-fetch once if missing (arXiv >= 3 s spacing); record in `sk-c06/rp060-verify.json`
- [X] T007 [US1] Read each locator yourself (Another Turn Sec 4.1, Fig 3, 4, 7; multi-turn code Sec 3 Fig 2, Sec 5.2 Fig 7; ProCo Sec 5 Fig 3-4; Snell Sec 6.1 Fig 6 left; MINT Sec 3.2 Table 2); confirm findings, write `limitations` (uninformative feedback, math/QA tasks, fixed-budget framing), and confirm the placement in `sk-c06/rp060-verify.json`
- [X] T008 [US1] Merge verified supporting works into C06-R3 `links` in `docs/lab/paper/evidence/literature/C06.json` (all scout fields, `"revision": 3`, `"merged_from": "scout-llm"`, `"directness": "indirect"`, `scout_directness` if different, `verification`, `"review_status": "awaiting re-review"`)
- [X] T009 [US1] Merge verified Snell et al. and MINT into C06-R3 `contrary` in `docs/lab/paper/evidence/literature/C06.json` with a `bearing` (bound is task- and model-dependent) plus the same added fields
- [X] T010 [US1] Append one decision row per candidate to `docs/lab/paper/evidence/literature/screening-C06.csv` with `claim_reason` C06-R3

## Phase 4: User Story 2 - Argument note (P1)

**Independent test**: quickstart step 5.

- [X] T011 [US2] Rewrite C06-R3 `argument_note` in `docs/lab/paper/evidence/literature/C06.json` in at most 4 sentences per research D6, naming at least one continued-gain contrary item and calling the bound a cost-quality setting to measure; merged support marked "pending re-review"

## Phase 5: User Story 3 - Directness settled (P2)

**Independent test**: quickstart step 3.

- [X] T012 [US3] Run >= 6 queries over >= 2 sources per research D5; append to `docs/lab/paper/evidence/literature/search-log-C06.jsonl` (tag `RP-060 no-direct`); screen hits into `lit/screening-C06.csv`
- [X] T013 [US3] Add `no_direct_search` to C06-R3 in `docs/lab/paper/evidence/literature/C06.json`

## Phase 6: Polish

- [X] T014 Validate `docs/lab/paper/evidence/literature/C06.json` parses; run `specs/rp-060-c06-r3-evidence/quickstart.md` checks
- [X] T015 During converge, record in `specs/rp-060-c06-r3-evidence/tasks.md` the flag that counted round-1 "direct" labels are not music, and status "implemented, awaiting re-review"

## Dependencies

Setup → Foundational → US1 → US2 → US3 (T013 edits the same file) → Polish.

## Parallel example

T004 and T005 identity lookups together; T012 queries while T007 reading proceeds (different files until T013).

## Implementation strategy

MVP = US1 placements; then note; then trail. Mixed results go to contrary with both sides stated.

## Phase 7: Convergence

- [ ] T016 Lead re-review of the five C06-R3 merges (three links, Snell and MINT in contrary); flags: round-1 links CRITIC, Self-Refine and Self-Debug keep their "direct" label though none is music, and Another Turn was relabelled indirect (scout said direct); status "implemented, awaiting re-review" per FR-009, T015 (partial)

## Phase 8: Convergence (round-3 review, `lit/review-round3-C06.json`)

- [X] T017 Relabel Another Turn, Zheng et al. (arxiv:2410.08105) and ProCo to `direct`, and the Snell contrary entry likewise, with lead_fix "directness per C04-C06 rule (round-3 review)"; add `music_domain` to every C06-R3 link per lead directness rule (contradicts)
- [X] T018 Correct contrary records: MINT bearing "gained little after turn 4" (claude-2 still +3.8 at turn 4; turns include tool calls); Snell R3 entry adds that the per-step gain is a few points (axis about 17-26% MATH) and coexists with the ~38% flips under R2, per review contrary_reviews C06-R3 (partial)
- [X] T019 Rewrite C06-R3 `argument_note` (<= 4 sentences): drop ProCo from support; Another Turn's plateau is under uninformative memoryless feedback; Zheng supports the cost clause only; MINT after turn 4; "one music study (Ding 2026 Fig 3b) plots cumulative repair at 1, 3, 5, 8 opportunities without values" per review argument_notes C06-R3 (partial)
- [X] T020 Update the C06-R3 `no_direct_search` string with the Ding Fig 3b nuance per review no_direct_search_review C06-R3 (partial)

## Phase 9: Convergence (red team RP-143, `lit/redteam-C06.json` C06-R3)

- [X] T021 Verify and merge Exact Feedback Is Not Control (arxiv:2609.28150, Fig. 3 p. 5: exact-length gains continue to round 8, lexical plateau early, compositional front-loaded) into C06-R3 `contrary` (direct, `merged_from` "redteam-RP-143", revision 3, awaiting re-review) and answer must_answer (which MidiGenesis constraints behave like which family; bound measured, not assumed) per redteam R3 missed_contrary/must_answer (missing)
- [X] T022 Verify and merge Brown et al. (arxiv:2407.21787) into C06-R3 `contrary` as indirect (resampling, not revision rounds) per redteam R3 missed_contrary (missing)
- [X] T023 Verify and merge Adnan and Kuhn 2025 (doi:10.1038/s41598-025-27846-5) and Stroebl et al. (arxiv:2411.17501) into C06-R3 `links` (supporting a small bound; both also say late budget is better spent on fresh samples) per redteam R3 base_rate_comment (missing)
- [X] T024 Record on the Self-Refine R3 link that the 4-iteration cap cannot show saturation, and on Another Turn that its feedback is uninformative and memoryless, so neither counts for "captures most gains" alone per redteam R3 cherry_picking (partial)
- [X] T025 Check Hidaka et al. (p. 7: iteration curve 25.25 at 1, 46.43 at 10, 51.75 at 20) as a music round-curve datum and update `no_direct_search` per redteam R3 directness_disputes (partial)
- [X] T026 Narrow C06-R3 `revised_text` (wording_log), rewrite the argument_note (<= 4 sentences, bound is a setting to measure) and add `redteam_response` for every R3 audit item, verdict, must_answer and base rate per redteam R3 verdict/proposed_wording (missing)
- [X] T027 Log merges in `screening-C06.csv` and `search-log-C06.jsonl` (DataCite/Crossref identity) per FR-005 (partial)

## Phase 10: Convergence (round-4 review, `lit/review-round4-C06.json` C06-R3)

- [X] T028 Add a verified `source_url` to Adnan and Kuhn (doi:10.1038/s41598-025-27846-5; https://www.nature.com/articles/s41598-025-27846-5.pdf, downloaded bytes sha256 a92cd6b5... match the cache) so the provenance rule passes; change "18 models" to "most of 18 models" and replace the "single dataset" limitation with the cross-dataset check (HumanEval-ET, MBPP, MBPP-ET for three models, Table 3), per review links C06-R3 Adnan-Kuhn (partial)
- [X] T029 Add `source_url` https://arxiv.org/pdf/2411.17501 to Stroebl et al. (arxiv:2411.17501; downloaded v3 bytes match sha256 b0f844bc...), set directness indirect for R3 (resampling, not revision rounds), record year 2024 and venue "arXiv preprint (v3 2026; DataCite 2024; no venue verified)" instead of "ICLR 2026", and note that its HumanEval+/MBPP+ ground truth is EvalPlus, per review links C06-R3 Stroebl and consistency_notes (contradicts)
- [X] T030 Rewrite C06-R3 `note` and `argument_note`: "most of 18 models"; Stroebl indirect (resampling); early saturation evidenced for code and reasoning, the lexical early plateau and exact-length late gains coming from contrary-filed Exact Feedback; no pending tags on reviewed items, per review argument_notes C06-R3 and why_because C06-R3 (partial)
- [X] T031 Add round-4 entries to C06-R3 `redteam_response` (source_url fix, Stroebl directness and venue, "most of 18 models") and log the decision in `search-log-C06.jsonl`, per review redteam_response_review C06-R3 (partial)

## Phase 11: Convergence

- [X] T032 Align C06-R3 `revised_text` with its counted links: "many code and reasoning settings" (counted links), with the lexical early plateau attributed to contrary-filed Exact Feedback, plus a wording_log entry, per review why_because C06-R3 (partial)

## Phase 12: Convergence (round-5 review, `lit/review-round5-C06.json` C06-R3)

- [X] T033 Add `id` (RT3-NN) and `answer_type` to every C06-R3 `redteam_response` item (no other C06-R3 change requested; counts stay 7/6), per review W11, fixes_needed 5 (missing)
