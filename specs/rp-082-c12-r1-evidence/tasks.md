# Tasks: Evidence C12-R1 (RP-082)

**Input**: Design documents from `specs/rp-082-c12-r1-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only. Start after the lead's "proceed" (another agent is editing `docs/lab/paper/evidence/literature/C12.json`).
Single writer: RP-082 → RP-083 → RP-084 → RP-085 edit `C12.json` serially in this order; RP-082 goes first.

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-082-c12-r1-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups and temporary text only) in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
the audit trace lives in `specs/rp-082-c12-r1-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C12.json`, `lit/search-log-C12.jsonl`, `lit/screening-C12.csv` to `sk-c12/backup-rp082/` and record their sha256
- [X] T002 Re-read the current C12-R1 object in `docs/lab/paper/evidence/literature/C12.json` (changed by 560379dd and possibly by the other agent) and list existing `work_key`s (links and contrary) in `sk-c12/rp082-existing.txt`
- [X] T003 Create `specs/rp-082-c12-r1-evidence/verification.md` with the audit-trace table header (work key, identity source and result, cache file, sha256 match, locator read, decision, destination, note)

## Phase 2: Foundational

- [X] T004 Load the 6 candidates from `docs/lab/paper/evidence/literature/candidates/scout-sys/C12-R1.json` and the scout-contra item with `target_reason` C12-R1 (arxiv:2412.21187) from `lit/candidates/scout-contra/C12.json`; skip any whose `work_key` (or preprint/published twin) is in `sk-c12/rp082-existing.txt` and log the skip in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: each of the 7 candidates merged with `revision: 3`, `merged_from`, `music_domain`, or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [P] [US1] Verify identity of arxiv:2609.28585, arxiv:2502.02542, arxiv:2609.38699 and arxiv:2412.21187 via OpenAlex (bearer header from `openalex_key`, never printed); record title, authors, year, venue in `specs/rp-082-c12-r1-evidence/verification.md`; log each query in `lit/search-log-C12.jsonl` with notes `RP-082 verify`
- [X] T006 [P] [US1] Verify identity of doi:10.18653/2026.findings-emnlp.363 (CoIn), doi:10.1109/hpca68181.2026.11408569 and doi:10.18653/v1/2023.emnlp-main.614 via Crossref and OpenAlex, and link each to its arXiv twin (2505.13778, 2506.04301, 2305.13707); record in `verification.md`; log each query in `lit/search-log-C12.jsonl` with notes `RP-082 verify`
- [X] T007 [US1] Recompute sha256 of each candidate's file in `docs/pdf/` and compare with `cache_sha256` (planning pre-check: 7/7 match); if a file is missing or differs, fetch `https://arxiv.org/pdf/<id>` once (>= 3 s spacing, 60 s on 429) into `docs/pdf/` and re-hash; record in `verification.md`
- [X] T008 [US1] Extract text and read each locator yourself; confirm or correct each finding (<= 2 sentences, quotes < 15 words); for Budget Boundary Effects also read the strict-versus-advisory comparison for the contrary entry; record corrections in `verification.md`
- [X] T009 [US1] Decide per candidate (link, contrary, both, redundant drop, failure drop) per research D2-D6 and record the decision in `verification.md`
- [X] T010 [US1] Merge verified support candidates into C12-R1 `links` in `docs/lab/paper/evidence/literature/C12.json`: keep all scout fields, add `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness` (`scout_directness` if changed; EMNLP 2023 expected `indirect`), `verification`, `"review_status": "awaiting re-review"`; for arXiv-read published works state in `limitations` that the arXiv text was read
- [X] T011 [US1] Merge Do NOT Think That Much (`merged_from` "scout-contra") and the Budget Boundary Effects strict-cap finding into C12-R1 `contrary` in `docs/lab/paper/evidence/literature/C12.json` with `work_key`, `title`, `locator`, `finding`, `bearing`, `revision` 3, `music_domain`, `verification`, `review_status`
- [X] T012 [US1] Append one row per candidate decision to `docs/lab/paper/evidence/literature/screening-C12.csv` (`work_key,title,year,full_text,include|exclude,reason,C12-R1`)

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows only from counted or merged links and concedes the strongest counterevidence.
**Independent test**: quickstart step 4.

- [X] T013 [US2] Rewrite C12-R1 `argument_note` in `docs/lab/paper/evidence/literature/C12.json` in at most 4 sentences per research D7 (merged items marked "pending re-review"; concession: provider max_tokens, caps rarely bind, unpredictable reasoning length, strict caps waste billed prefixes); increment `argument_note_revision`

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: every merged item has `directness` and `music_domain`; counted direct link (L1) unchanged.
**Independent test**: quickstart steps 2 and 5.

- [X] T014 [US3] Confirm that no counted link label was changed and that each merged item's `directness` follows research D2; note in `verification.md` that `no_direct_search` is not needed (L1 counted direct)

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/evidence/literature/C12.json` parses and run all quickstart checks in `specs/rp-082-c12-r1-evidence/quickstart.md`; hand the file to RP-083
- [X] T016 Record status "implemented, awaiting re-review" and counted 4 (1 direct) + merged N in `specs/rp-082-c12-r1-evidence/verification.md`; leave `checklists/evidence.md` open for the reviewer

## Dependencies

- Phase 1 → Phase 2 → US1 → US2 (note cites merged items) → US3 check → Polish.
- T005 and T006 in parallel; T007-T012 sequential (T010-T011 edit the same file).
- RP-085 reuses the Budget Boundary Effects identity and hash rows of T005/T007.

## Parallel example

- T005 and T006 (identity lookups) together; text extraction for T008 can start while T006 runs (different files).

## Implementation strategy

MVP = US1 (verified merges). Then US2 note, then US3 check, then polish. Stop and report on any identity or locator
failure instead of guessing.

## Phase 7: Convergence

- [X] T017 Lead's independent re-review of the 5 merged C12-R1 links (arxiv:2609.28585, arxiv:2502.02542, doi:10.18653/2026.findings-emnlp.363, doi:10.1109/hpca68181.2026.11408569, doi:10.18653/v1/2023.emnlp-main.614) and 2 merged contrary entries; only then may they count in `claim-evidence-matrix.csv`; status stays "implemented, awaiting re-review" per FR-010, SC-002 (partial)
- [X] T018 Reviewer to confirm the deviation from research D4: Budget Boundary Effects (arxiv:2609.38699) merged into C12-R1 `contrary` only, not `links`, because as support it fails the why test (see `verification.md`) per plan: research D4 (contradicts)
- [X] T019 Reviewer to confirm two label decisions recorded in `verification.md`: CoIn set to `indirect` (scout: direct) and Do NOT Think That Much `version` set to published ICML 2025 (scout: preprint) per FR-007 (partial)

## Phase 8: Convergence

- [X] T020 Rewrite C12-R1 `argument_note` per review-round3-C12: containment result attached only to the persistent-billable-state study (maximum 14,293x, under attack, offline replay), OverThink only 12-46x decoy blow-ups, "latency" for the HPCA heavy tail, no "pending re-review" per FR-006 (contradicts)
- [X] T021 Set `review_status` of the 5 merged C12-R1 links and 2 merged contrary entries to the round-3 verdict (independent-review-round3-C12, 2026-12-03) per FR-010 / T017 (partial)
- [X] T022 CoIn: add Fig. 1 (reasoning tokens an order of magnitude above answer tokens) to `locator`/`finding`; limit `entailment` to "billed reasoning cost is large and opaque"; keep `indirect` per FR-007 / T019 (partial)
- [X] T023 Budget Boundary Effects R1 contrary: word the unusable prefix as the paper's declared completed-only rule, add the "does not establish equal-compute superiority" caveat and advisory overshoot (cost > cap) per T018 (partial)
- [X] T024 Do NOT Think That Much contrary: `year` 2025, `venue` ICML 2025, `openalex` W4405957960 per T019 (partial)
- [X] T025 HPCA entry: say latency/GPU compute, not provider dollars; persistent-billable-state `entailment` reworded per the reviewer per FR-006 (partial)
- [X] T026 Append a round-3 section to `specs/rp-082-c12-r1-evidence/verification.md` (counted 9, 4 direct) per plan: audit trace (partial)

## Phase 9: Convergence

- [X] T027 Merge Budget Internalization (arxiv:2611.26172, Table 2 truncation 100/100/95% at 2k/4k/8k, App. Table 8 accuracy 0.00-7.78%) as a C12-R1 `contrary` entry, `merged_from` "redteam-RP-149", `revision` 3, "awaiting re-review", after own identity, sha256 and locator check per FR-002 / FR-003 / redteam-C12 R1 missed_contrary (missing)
- [X] T028 Merge Robust Length Prediction (arxiv:2604.07931, Sec 2.1-2.2, per-prompt max/median 1.98-4.03x) as a C12-R1 `contrary` entry and answer it with the worst-case preflight (manuscript Sec 3.4), which over-reserves per FR-002 / FR-003 / redteam-C12 R1 missed_contrary (missing)
- [X] T029 Label OverThink and Persistent Billable State as adversarial maxima in their entries and in the `argument_note`, and state that MidiGenesis's billed tool loop returns only its own musical-tool results per FR-006 / redteam-C12 R1 cherry_picking (contradicts)
- [X] T030 Replace "rather than left to the model or the provider" in the `argument_note` with "not left to the model; provider max_tokens bounds one call, not cumulative spend" per FR-006 / redteam-C12 R1 overstated_links[0] (contradicts)
- [X] T031 Record in the FrugalGPT link and contrary entries that its mechanism is budget-constrained routing on average cost, an alternative to hard reservation, conceded per FR-006 / redteam-C12 R1 overstated_links[1] (partial)
- [X] T032 HPCA link: `directness_note` direct for cost heterogeneity, indirect for provider spend; CoIn stays indirect (agreed) per FR-007 / redteam-C12 R1 directness_disputes (partial)
- [X] T033 Accept the base-rate comment (194 screened, 0 opposes; screening-C12.csv logs only selected works) in `redteam_response`; log RP-149 identity checks in `search-log-C12.jsonl` and screening rows for the new works per FR-005 / redteam-C12 R1 base_rate_comment (partial)
- [X] T034 Adopt the red team's proposed wording for C12-R1 `revised_text` (cap bounds spend by construction; cap below natural length gives truncated, still-billed calls; cap per model and task, truncation rate reported) with a `wording_log` entry per FR-006 / redteam-C12 R1 verdict "stands" (partial)
- [X] T035 Answer must_answer: concede that per-role caps are not set from measured output lengths and the cap-hit rate is unmeasured (P1a: Qwen reasoning 94% of output tokens); add it to `gaps` and the `argument_note` per FR-006 / redteam-C12 R1 must_answer (missing)
- [X] T036 Merge Reasoning on a Budget survey (arxiv:2507.02076, Sec 3.1 Fig. 2, DataCite identity) as a C12-R1 link and How Much is Left? (arxiv:2607.05316, abstract, probe error 0.57-0.88 of baseline, white-box only) as a C12-R1 contrary entry, both "awaiting re-review" per FR-002 / FR-003 / redteam-C12 R1 evidence (missing)
- [X] T037 Add a `redteam_response` list ({finding, response, action}) to C12-R1 covering every audit item, the verdict and must_answer; bump `argument_note_revision` to 6 per FR-006 / reconcile brief (missing)
- [X] T038 Append a red-team RP-149 section to `specs/rp-082-c12-r1-evidence/verification.md` (identity, sha256, own locator per merged work; counted/direct counts unchanged until re-review) per plan: audit trace (missing)

## Phase 10: Convergence

- [X] T039 Budget Internalization (arxiv:2611.26172): locator Sec 2.3 (Table 2) and App. D Table 8; add the same section's budget-forcing result (AIME +8.9 pp, GPQA +56.2 pp, LCB-v6 +14.5 pp at 4K, Fig. 4) to finding and bearing; mark "billed" as our inference (local models, no billing in the paper) per review-round4-C12 contrary_reviews / FR-007 (contradicts)
- [X] T040 Adopt the reviewer's C12-R1 `revised_text` ("truncated though charged up to the cap unless an answer is forced") with a `wording_log` entry per review-round4-C12 claim_wording.r1_revised_text_proposal (contradicts)
- [X] T041 Rewrite the C12-R1 `argument_note` (revision 7): forcing result, "charged up to the cap" (design fact) instead of "still billed", black-box prompt-only length predictors exist with per-prompt spread as the limit, drop "awaiting re-review" markers per review-round4-C12 argument_notes / FR-006 (contradicts)
- [X] T042 Robust Length Prediction (arxiv:2604.07931): context line to 10 frozen prompts per setting, 100 generations each, T=0.8 (App. A.4); 16 samples per prompt is the noise-ratio summary; plotted prompts from Math, Coding, LongSequence per review-round4-C12 (partial)
- [X] T043 How Much is Left? (arxiv:2607.05316): locator Sec 3, Fig. 2, App. B.1; bearing adds that black-box prompt-only predictors exist (the paper cites earlier nonlinear statistical predictors), limit is per-prompt spread per review-round4-C12 (partial)
- [X] T044 Set `review_status` of arxiv:2507.02076 to "reviewed: supports, counted (independent-review-round4-C12, 2026-12-03)" and of the three R1 red-team contrary entries to the round-4 verdict, keeping `source_url`, `access`, `cache_sha256` per review-round4-C12 links / FR-010 (partial)
- [X] T045 Add `answer_type` (a/b/c/d) to every C12-R1 `redteam_response` item and correct the Budget Internalization and How Much is Left answers per reconcile brief answer codes / review-round4-C12 redteam_response_review (missing)
- [X] T046 Add a one-line `no_direct_search` field to C12-R1 per review-round4-C12 no_direct_search_review (missing)
- [X] T047 Append a corrected search-log line for 2607.05316 (Sec 3, Fig. 2, App. B.1 read; the earlier "Sec 4" line misstated it) without rewriting history per FR-005 / review-round4-C12 (partial)
- [X] T048 Run the never-break-counting check (every C12-R1 link has non-empty `source_url`, `access` == "full_text", `cache_sha256`) per reconcile brief (missing)
- [X] T049 Append a round-4 section to `specs/rp-082-c12-r1-evidence/verification.md` (counted 10, 5 direct) per plan: audit trace (missing)

## Phase 11: Convergence

- [X] T050 Replace C12-R1 `revised_text` with review-round5-C12 claim_wording r1_revised_text_issue wording ("leaves calls cut off and charged up to the cap, without an answer unless one is forced at the cap"), logged in `wording_log` per FR-006 (contradicts)
- [X] T051 Budget Internalization (arxiv:2611.26172) entailment: forcing recovers only part of the loss (AIME 4K +8.9 pp from 1.11%, far below 78.33% at 64K; GPQA 4K +56.2 pp); optionally note prompt-stated budgets are largely ignored (App. B) per review-round5-C12 contrary_reviews (contradicts)
- [X] T052 2607.05316 entailment: "cites earlier scheduling work that predicted length with nonlinear methods"; attribute prompt-only predictors to Robust Length Prediction (2604.07931 Sec 3.2) with its per-prompt spread as the limit; argument_note revision 8 with the reviewer's "white-box probes (How Much is Left?) and prompt-only predictors (Robust Length Prediction, Sec 3.2)" wording per review-round5-C12 (contradicts)
- [X] T053 Add a redteam_response item (c) for red-team evidence doi:10.18653/v1/2025.findings-acl.1274 (Han et al., TALE): already a counted link, used as the red team reads it per review-round5-C12 redteam_response_review (missing)
- [X] T054 Update the stale "awaiting re-review" action strings on C12-R1 items 0, 9, 10 to "reviewed round 4" per review-round5-C12 (partial)
- [X] T055 Name the red-team trail file search-log-redteam-C12.jsonl in C12-R1 `no_direct_search` per review-round5-C12 no_direct_search_review (partial)
- [X] T056 Append a round-5 section to `specs/rp-082-c12-r1-evidence/verification.md` (counted 10, direct 5) per plan: audit trace (missing)

## Phase 12: Convergence

- [X] T057 Correct C12-R1 redteam_response items 0 ("recovers much of the loss") and 10 ("cites black-box prompt-only predictors") to the round-5 readings (forcing recovers only part; "nonlinear methods", prompt-only predictors in Robust Length Prediction Sec 3.2) per review-round5-C12 contrary_reviews (contradicts)

## Phase 13: Convergence

- [X] T058 Budget Internalization (arxiv:2611.26172) entailment: replace "+8.9 pp from 1.11%" with the matched-cap pair (about a 4.2k total cap: AIME 0.56% to 9.44% against 78.33% at 64K; GPQA 4.04% to 60.27% against 78.28% at 64K; App. Table 7), "little on AIME and most on GPQA", verbatim per review-round6-C12 W1 / FR-007 (contradicts)
- [X] T059 C12-R1 `argument_note` (revision 9): "recovers little on AIME (+8.9 pp at 4K, far below the 64K accuracy) and most on GPQA (+56.2 pp, 60% against 78% at 64K; Budget Internalization)" verbatim per review-round6-C12 W1b / FR-006 (contradicts)
- [X] T060 C12-R1 redteam_response[0] response: "0.56% to 9.44% at a 4,216-token total cap ... 60.27% against 78.28% at 64K; round-6 correction" verbatim, with a wording_log entry for every changed field per review-round6-C12 W1c (contradicts)
- [X] T061 Append a round-6 section to `specs/rp-082-c12-r1-evidence/verification.md` (App. Table 7 read, sha256, counts 10/5 unchanged, never-break-counting check) per plan: audit trace (missing)
