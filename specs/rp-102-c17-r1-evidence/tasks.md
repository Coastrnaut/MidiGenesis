# Tasks: Evidence C17-R1 (RP-102)

**Input**: Design documents from `specs/rp-102-c17-r1-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" (another agent is editing `docs/lab/paper/evidence/literature/C17.json`).
Single writer: RP-102..RP-105 edit `C17.json` serially in this order.

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-102-c17-r1-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c17/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv` to `sk-c17/backup-rp102/` and record their sha256
- [X] T002 Re-read the current C17-R1 object in `docs/lab/paper/evidence/literature/C17.json` (the review-fix pass may have changed it) and list existing link and contrary `work_key`s and directness values in `sk-c17/rp102-existing.txt`

## Phase 2: Foundational

- [X] T003 Load both candidates: `docs/lab/paper/evidence/literature/candidates/scout-music/C17-R1.json` (doi:10.5281/zenodo.1492519) and `lit/candidates/scout-contra/C17.json` item with `target_reason` C17-R1 (doi:10.24963/ijcai.2025/1134); skip any whose `work_key` or arXiv/published twin is in `sk-c17/rp102-existing.txt` and log the skip in `lit/screening-C17.csv`
- [X] T004 Create `specs/rp-102-c17-r1-evidence/trace.md` with header `| target (work_key / field) | old | new | source |`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: StructureNet in `links` (direct, pending re-review), NotaGen in `contrary`, each with `revision: 3`, `merged_from`, `music_domain`; or dropped with a logged reason.
**Independent test**: quickstart steps 1-3, 7.

- [X] T005 [P] [US1] Verify identity of doi:10.5281/zenodo.1492519 via DataCite and OpenAlex W2902052009 (bearer header from `openalex_key`, never printed): title, 8 authors, 2018, ISMIR 2018; record in `sk-c17/rp102-verify.json`
- [X] T006 [P] [US1] Verify identity of doi:10.24963/ijcai.2025/1134 via Crossref and arXiv 2502.18008 via OpenAlex (title, authors, 2025, IJCAI 2025); record in `sk-c17/rp102-verify.json`
- [X] T007 [US1] Hash `docs/pdf/ismir2018-medeot-structurenet.pdf` and `docs/pdf/arxiv-2502.18008.pdf` (fallback `out/paper-cache`); compare with scout `cache_sha256`; on mismatch re-fetch once from `source_url` into `docs/pdf/` (arXiv >= 3 s spacing, 60 s on 429); record in `sk-c17/rp102-verify.json`
- [X] T008 [US1] Extract text and read each locator (StructureNet: Sec 5.3-5.4, Table 1, Figs 2 and 4; NotaGen: Sec 4.1, Sec 4.3, Fig. 4); confirm or correct the finding (<= 2 sentences, quotes < 15 words) in `sk-c17/rp102-verify.json`
- [X] T009 [US1] Merge StructureNet into C17-R1 `links` in `docs/lab/paper/evidence/literature/C17.json`: all scout fields, `"directness": "direct"`, `limitations` stating the 16-bar phrase-level span, `"revision": 3`, `"merged_from": "scout-music"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"` (only if T005, T007, T008 passed)
- [X] T010 [US1] Merge NotaGen into C17-R1 `contrary` in `docs/lab/paper/evidence/literature/C17.json` with all scout fields (keep `bearing`, `rebuttal_hint`), `"revision": 3`, `"merged_from": "scout-contra"`, `"music_domain": true`, `verification`, `"review_status": "awaiting re-review"` (only if T006-T008 passed)
- [X] T011 [US1] Append one row per candidate decision to `docs/lab/paper/evidence/literature/screening-C17.csv` (`work_key,title,year,full_text,include|exclude,reason,C17-R1`) and add trace rows for both merges in `specs/rp-102-c17-r1-evidence/trace.md`

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows only from counted or merged links, credits de Berardinis et al. with multi-level structure only, concedes Museformer and NotaGen.
**Independent test**: quickstart step 5.

- [X] T012 [US2] Rewrite C17-R1 `argument_note` in `docs/lab/paper/evidence/literature/C17.json` in at most 4 sentences per research D5; mark StructureNet and NotaGen "(pending re-review)"; append a "Revision 3: ..." sentence to the reason `note`; trace both in `trace.md`

## Phase 5: User Story 3 - Directness recorded honestly (P2)

**Goal**: existing directness equals the matrix; one-line `no_direct_search` with a logged trail.
**Independent test**: quickstart steps 4, 6.

- [X] T013 [US3] Set `directness` to `indirect` for doi:10.5281/zenodo.4245389, doi:10.1109/tmm.2022.3161851 and doi:10.1109/taslp.2022.3178203 in C17-R1 of `docs/lab/paper/evidence/literature/C17.json`; one trace row each (source: `claim-evidence-matrix.csv` / `review-round2-C01-C02-C03-C17.json`)
- [X] T014 [US3] Run >= 6 queries over >= 2 sources (OpenAlex works search, Crossref; one OpenAlex `cites:` step from arxiv:2209.00182, 2023-2026) per research D6; append each to `docs/lab/paper/evidence/literature/search-log-C17.jsonl` with notes tag `RP-102 no-direct`
- [X] T015 [US3] Screen any LLM or symbolic full-song structure hit at title/abstract level into `docs/lab/paper/evidence/literature/screening-C17.csv`; if a direct study is found, stop and report it to the lead instead of merging unverified
- [X] T016 [US3] Add `no_direct_search` (one-line string per research D6) to C17-R1 in `docs/lab/paper/evidence/literature/C17.json`

## Phase 6: Polish

- [X] T017 Validate `docs/lab/paper/evidence/literature/C17.json` parses and run all quickstart checks in `specs/rp-102-c17-r1-evidence/quickstart.md`
- [X] T018 Record status "implemented, awaiting re-review", "counted 3 + merged pending M", and flags for the lead (reviewer checklist `checklists/evidence.md` left open) in the converge section of `specs/rp-102-c17-r1-evidence/tasks.md`

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged items) → US3 (T013/T016 edit the same file) → Polish.
- T005 and T006 in parallel; T007-T011 sequential; T014 queries may run while T008 reading is in progress (different files).

## Parallel example

- T005 and T006 (identity lookups) together.

## Implementation strategy

MVP = US1 (verified merges). Then US2 note, then US3 directness and trail, then polish. Stop and report on any identity or locator failure instead of guessing.

## Phase 7: Convergence

- [X] T019 Record the closing status in this file: "implemented, awaiting re-review", "counted 3 + merged pending 2" (StructureNet in `links`, NotaGen in `contrary`), deferred LLM full-song candidates (TOMI arXiv 2506.23094, M6(GPT)3) and the cross-claim candidate Compose & Embellish reported to the lead, reviewer checklist `checklists/evidence.md` left open per FR-011 and SC-002 (missing)

## Status (2026-12-03)

- Implemented, awaiting re-review. C17-R1: counted 3 + merged pending 2 (StructureNet, direct, in `links`; NotaGen in
  `contrary`). Counted direct links stay 0, so `no_direct_search` is set (9 queries, 6 OpenAlex + 3 Crossref).
- Directness aligned to the review labels: Jazz Transformer, Theme Transformer, de Berardinis et al. now `indirect`
  (`trace.md`).
- Flags for the lead: TOMI (arXiv 2506.23094; instruction-tuned LLM organising clips into full-song sections) and
  M6(GPT)3 (LLM-authored JSON structure plan realised by a GA) are possible direct links for C17 found at
  title/abstract level and deferred, not merged; Compose & Embellish (in C02) is a cross-claim candidate.
- Reviewer checklist `checklists/evidence.md` left open. No ledger, git or argument-map writes.

## Phase 8: Convergence

- [X] T020 Set `directness` to `direct` for doi:10.5281/zenodo.4245389 (Jazz Transformer), doi:10.1109/tmm.2022.3161851 (Theme Transformer) and arxiv:2209.00182 (Dai et al. 2022) in C17-R1 of `docs/lab/paper/evidence/literature/C17.json` with `lead_fix` "directness per C17 rule (round-3 review)"; apply the same rule consistently to the not-counted de Berardinis entry; one `trace.md` row each per FR-007 and lead decision 1 of review-round3-C17.json (contradicts)
- [X] T021 Mark StructureNet (doi:10.5281/zenodo.1492519) reviewed (supports, direct, counted for the phrase-scale clause only), add the 4-bar / 16-crotchet lookback scope, no significance test and no listening test to `limitations` and narrow `entailment` per review-round3-C17.json links (partial)
- [X] T022 Reword NotaGen (doi:10.24963/ijcai.2025/1134) `bearing`/`entailment` to the 41.7% vs 50.0% vote share against human scores (no test, coherence not scored separately, classical scores), set directness `direct` per the C17 rule (no count effect) and mark reviewed per review-round3-C17.json contrary_reviews (partial)
- [X] T023 Rewrite the C17-R1 `no_direct_search` string to say what was not found (no study of section-level coordination by an LLM-authored or explicit full-song plan) and that the closure is provisional because TOMI and M6(GPT)3 were screened at title/abstract only, per review-round3-C17.json no_direct_search_review (partial)
- [X] T024 Rewrite the C17-R1 `argument_note` (<= 4 sentences): StructureNet phrase-scale "(repeat distances up to 4 bars)", replace the "gap persists" clause with the Museformer structural-prior wording, NotaGen vote shares, drop "(pending re-review)", per FR-006 and review-round3-C17.json argument_notes (contradicts)
- [X] T025 Record the round-3 closing status (counted/direct counts after the review, items not counted) in this file per FR-011 (missing)

## Status round 3 (2026-12-03)

- Review fixes from review-round3-C17.json applied. C17-R1 counted 4 / direct 4 under the C17 directness rule
  (Jazz Transformer, Theme Transformer, Dai et al. 2022, StructureNet phrase-scale only); de Berardinis partial,
  not counted (directness set direct for consistency). NotaGen contrary reworded (41.7% vs 50.0%).
- `no_direct_search` rewritten; TOMI and M6(GPT)3 still title/abstract only (lead / RP-154). Red-team answers pending
  lit/redteam-C17.json.

## Phase 9: Convergence

- [X] T026 Append a round-3 sentence to the C17-R1 reason `note` (review outcome; directness reversed to direct per C17 rule) per FR-011 and trace (partial)

## Phase 10: Convergence

- [X] T027 Verify and add TOMI (arxiv:2506.23094, ISMIR 2025) as a C17-R1 contrary entry (both LLM arms had the same section plan; plan-only ILS 0.16/0.10/0.09 vs random 0.16/0.22/0.48; gain from reuse links; ILS plan-shaped) with merged_from "redteam-RP-154", revision 3, awaiting re-review, per redteam-C17.json R1 missed_contrary/must_answer (missing)
- [X] T028 Verify and add ChatMusician (doi:10.18653/v1/2024.findings-acl.373; repeat signs 76.0%, GPT-4 70.2%) and Suri (doi:10.18653/v1/2024.findings-emnlp.94; 16% unmet, late constraints dropped, LLM judges 24-39% agreement) as R1 contrary entries, and Deng et al. 2022 (doi:10.18653/v1/2022.emnlp-main.815) as a not-counted text-analogue link, per R1 missed_contrary and evidence (missing)
- [X] T029 Update the Museformer contrary (6.72 vs 5.30-6.26, Wilcoxon p 0.0003-0.0424) and the Music Transformer contrary (relative attention not different from real music, p = 0.020; 10-15 s excerpts weaken structure conclusions), per R1 overstated_links (partial)
- [X] T030 Fill `directness` and `music_domain` on every C17-R1 link and contrary entry, per R1 directness_disputes (partial)
- [X] T031 Narrow C17-R1 `revised_text` to the red team's wording (2018-2021 models; plan, architecture or representation as coordinating mechanism; plans chosen for checkability, not shown superior), rewrite the argument_note, add a wording_log entry and a `redteam_response` list answering every audit item, the verdict and must_answer, per redteam-C17.json R1 (contradicts)

## Status red team RP-154 (2026-12-03)

- Every finding of lit/redteam-C17.json for this feature answered in `redteam_response`; red-team merges verified
  (identity, sha256, locator read) and marked awaiting re-review. Reviewer checklist left open.

## Phase 11: Convergence

- [X] T032 Append a red-team (RP-154) sentence to the C17-R1 reason `note` per the note-correction requirement and trace (partial)

## Phase 12: Convergence

- [X] T033 Correct the TOMI contrary entry (arxiv:2506.23094): every arm had the same user-given section sequence (not LLM-authored); the Standalone LLM is GPT-4o without reuse links, not plan-only, and scored at or below Random (0.16=0.16, 0.10<0.22, 0.09<0.48); the Random filler with links stayed below TOMI, so the gain needed LLM plus reuse links; FAD Standalone 5.84 vs Random 6.92; SDs as large as differences, no tests; ILS circularity marked as inference from Eq. 1-3; locator pp.4-6, per review-round4-C17.json contrary_reviews TOMI (contradicts)
- [X] T034 Rewrite the C17-R1 argument_note: TOMI arm renamed, "at or below", "LLM plus reuse links", Museformer p-values on overall scores, drop all "(pending re-review)" markers, per review-round4-C17.json argument_notes C17-R1 and FR-006 (contradicts)
- [X] T035 Read M6(GPT)3 (arXiv 2409.12638, open access): verify identity, cache PDF with sha256, read locator, record what it shows; add as link or contrary if verified, per review-round4-C17.json leads_review and no_direct_search_review (missing)
- [X] T036 Rewrite C17-R1 `no_direct_search` (TOMI read and merged; M6(GPT)3 outcome; red-team queries in search-log-redteam-C17.jsonl), and log any new query in search-log-C17.jsonl and screening-C17.csv, per FR-008 and no_direct_search_review (contradicts)
- [X] T037 Fix the Museformer R1 contrary: Wilcoxon p 0.0003-0.0424 test overall scores, not long-term structure; default structure bars are 1,2,4,8,12,16,24,32 back; 6.72 vs 6.26 inside one SD, per review-round4-C17.json Museformer C17-R1 (partial)
- [X] T038 Fix ChatMusician locator to arXiv v1 PDF p.8 and state that the authors explain ABC's compression ratio by repeat signs (not the models' repetition); repeat signs are a phrase-level proxy, per review-round4-C17.json ChatMusician (partial)
- [X] T039 Fix Suri: locator pp.1728-1729 (App. F.3.2 p.1748); human annotators also had low agreement; authors attribute missed final constraints to truncated gold training texts; bearing limited to "LLM-judged long-form adherence is unreliable", per review-round4-C17.json Suri (partial)
- [X] T040 Add to the Music Transformer contrary: relative attention not significantly better than the LSTM (p = 0.018), and the authors say real music is still better (non-significance attributed to short samples), per review-round4-C17.json Music Transformer (partial)
- [X] T041 Add source_url https://aclanthology.org/2022.emnlp-main.815.pdf to Deng 2022 and record the partial (not counted) verdict per review-round4, per review-round4-C17.json Deng 2022 (partial)
- [X] T042 Update review_status of the round-4-reviewed R1 merges, append a round-4 sentence to the R1 `note`, and add a wording_log entry, per FR-011 (partial)

## Status review round 4 (2026-12-03)

- review-round4-C17.json applied to C17-R1: TOMI, Museformer, ChatMusician, Suri, Music Transformer corrected; Deng 2022
  partial with source_url; M6(GPT)3 read (LLM-authored plan, no unplanned arm) and added as a partial, not-counted link
  awaiting re-review; no_direct_search rewritten. Counts unchanged: 4 counted / 4 direct (with the review's restatements).

## Phase 13: Convergence

- [X] T043 Correct the C17-R1 `redteam_response` TOMI item's response ("gain came from reuse links") to the round-4 reading (every arm had the given section sequence; LLM without reuse links at or below random; gain needed LLM plus reuse links), keeping the red team's finding text as quoted, per review-round4-C17.json redteam_answers (a) (contradicts)

## Phase 14: Convergence

- [X] T044 Mark M6(GPT)3 "(pending re-review)" in the C17-R1 argument_note, per FR-006 (partial)
- [X] T045 Add `answer_type` (a/b/c/d) to every C17-R1 `redteam_response` item, per the redteam_response answer-code contract (missing)

## Phase 15: Convergence

- [X] T046 Fix the M6(GPT)3 link: overlapping CIs only vs MMT (3.29 +/- 0.09 vs 3.20 +/- 0.09), not vs ComposerX (2.97 +/- 0.10); Table 6 CIs overlap on every aspect, no test; it compares with the unplanned MMT on curated outputs but has no plan ablation and no brief-adherence comparison with an unplanned arm; MIDICaps descriptions derive from the reference songs (reviewer's background, not in the paper); openalex W4414140891; review_status reviewed (review-round5), per review-round5-C17.json links M6(GPT)3 (contradicts)
- [X] T047 Reword the C17-R1 argument_note M6 clause to "has no plan ablation (it beat the unplanned MMT only on curated best outputs, CIs overlapping)" and drop "(pending re-review)", per review-round5-C17.json argument_notes C17-R1 (contradicts)
- [X] T048 Replace the stale R1 must_answer redteam_response TOMI wording with "every arm had the same given section sequence, so plan vs no plan was not tested; the gain needed the LLM plus reuse links", per review-round5-C17.json claim_wording stale_text (contradicts)
- [X] T049 Add "on brief adherence" to the R1 no_direct_search sentence on comparing an LLM-authored plan with an unplanned arm, per review-round5-C17.json no_direct_search_review (partial)
- [X] T050 TOMI contrary: note the given section sequence holds for the evaluation only (Sec 3.2: the ICL prompt can let the LLM plan structure); record that ILS/FAD are computed on audio embeddings, so under the strict rule directness is indirect (contrary, no count effect), per review-round5-C17.json contrary_reviews TOMI (partial)
- [X] T051 Add source_url to the TOMI, ChatMusician and Suri contrary entries, append a round-5 sentence to the R1 note and a wording_log entry, per review-round5-C17.json provenance contrary_hygiene (partial)

## Phase 16: Convergence

- [X] T052 Replace "(awaiting re-review)" after M6(GPT)3 in the C17-R1 note with "(reviewed partial in review-round5-C17)", per review-round5-C17.json claim_wording stale_text pending markers (partial)

## Phase 17: Convergence

- [X] T053 Reword the C17-R1 argument_note M6(GPT)3 clause "it beat the unplanned MMT" -> "it scored above the unplanned MMT" (point estimates, CIs overlapping), with a wording_log entry, per review-round6-C17.json argument_notes C17-R1 and fixes_needed 6 (partial)
- [X] T054 Append a Round 6 sentence to the C17-R1 note (counts 4 / 4 unchanged) and record the review-round6 findings for R1 in a `review_response` list with answer_type, per review-round6-C17.json fixes_needed 5 (partial)
