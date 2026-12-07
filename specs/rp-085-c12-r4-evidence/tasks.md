# Tasks: Evidence C12-R4 (RP-085)

**Input**: Design documents from `specs/rp-085-c12-r4-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-084 has finished its edit of
`docs/lab/paper/evidence/literature/C12.json` (serial order R1 → R2 → R3 → R4; RP-085 is last).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-085-c12-r4-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups only) in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
audit trace in `specs/rp-085-c12-r4-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up the three C12 lit files to `sk-c12/backup-rp085/` and record their sha256
- [X] T002 Re-read the C12-R4 object in `docs/lab/paper/evidence/literature/C12.json` and list existing `work_key`s in `sk-c12/rp085-existing.txt`
- [X] T003 Create `specs/rp-085-c12-r4-evidence/verification.md` with the audit-trace table header

## Phase 2: Foundational

- [X] T004 Load the 4 candidates from `docs/lab/paper/evidence/literature/candidates/scout-sys/C12-R4.json`; skip duplicates and log skips in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: 4 of 4 candidates merged or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [US1] Verify identity of arxiv:2606.09863 and arxiv:2610.25768 via OpenAlex and doi:10.1007/978-3-032-37682-4_29 via Crossref and OpenAlex (twin arXiv 2603.03116, different title); reuse RP-082's identity and hash rows for arxiv:2609.38699 (cite `specs/rp-082-c12-r1-evidence/verification.md`); record in `verification.md`; log queries with notes `RP-085 verify`
- [X] T006 [US1] Recompute sha256 of each file in `docs/pdf/` against `cache_sha256` (planning pre-check: 4/4 match); re-fetch once if needed; record in `verification.md`
- [X] T007 [US1] Read each locator yourself (for Budget Boundary Effects, re-read Abstract and Sec 1 for the reporting recommendation); confirm or correct each finding; record corrections in `verification.md`
- [X] T008 [US1] Merge verified candidates into C12-R4 `links` in `docs/lab/paper/evidence/literature/C12.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness`, `verification`, `"review_status": "awaiting re-review"`; `limitations` states the transfer limit for false-success studies (agent self-report and benchmark grading, not a caller stop-reason field) and, for Illusion of Success, that the arXiv v1 text under its earlier title was read
- [X] T009 [US1] Append one row per decision to `docs/lab/paper/evidence/literature/screening-C12.csv` with `claim_reason` C12-R4

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows from counted or merged links and concedes the contract-algorithm alternative.
**Independent test**: quickstart step 4.

- [X] T010 [US2] Rewrite C12-R4 `argument_note` in `docs/lab/paper/evidence/literature/C12.json` in at most 4 sentences per research D5 (Dean and Boddy background only); increment `argument_note_revision`

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: each merged item has `directness` and `music_domain`; counted direct links unchanged (2).
**Independent test**: quickstart steps 2 and 5.

- [X] T011 [US3] Confirm no counted label changed and record counted 4 (2 direct) + merged N in `verification.md`

## Phase 6: Polish

- [X] T012 Validate `docs/lab/paper/evidence/literature/C12.json` parses and run all quickstart checks in `specs/rp-085-c12-r4-evidence/quickstart.md`; hand off to RP-129
- [X] T013 Record status "implemented, awaiting re-review" in `verification.md`; leave `checklists/evidence.md` open for the reviewer

## Dependencies

- RP-084 done → Phase 1 → Phase 2 → US1 → US2 → US3 → Polish. T008 and T010 edit the same file: sequential.

## Parallel example

- Text extraction for T007 while T005 identity lookups finish (different files).

## Implementation strategy

MVP = US1. Then the note, then the directness check. Stop and report on any identity or locator failure.

## Phase 7: Convergence

- [X] T014 Independent re-review of the 4 merged links and 1 merged contrary entry of C12-R4; count those that pass per FR-001 / FR-009 (partial)
- [X] T015 Reviewer confirms Budget Boundary Effects as a C12-R4 link while it stays a C12-R1 contrary entry (RP-082 deviation) per FR-007 (partial)

## Phase 8: Convergence

- [X] T016 Rewrite C12-R4 `argument_note` per review-round3-C12: drop the Illusion of Success 27-78%; give 44-52% (tau2) and 75.8% (AppWorld) separately; put the transfer limit in the entailment (stop reasons expose cap, timeout and error terminations; false successes end normally and would carry a "completed" stop reason, so completion must be checked against state); "the authors recommend" for Budget Boundary Effects; no "pending re-review" per FR-006 (contradicts)
- [X] T017 Set `review_status`: False Success, Truncated Reasoning, Budget Boundary Effects counted; Illusion of Success partial, not counted (policy violations, not termination); contrary reviewed per FR-009 / T014 (partial)
- [X] T018 Budget Boundary Effects R4 entry: word the unusable prefix as the paper's declared completed-only rule, note eligibility by finish_reason=stop, "the authors recommend" for evaluation curves per T015 (partial)
- [X] T019 False Success: add the ICML 2026 FAGEN workshop venue, limit `entailment` to "misreported termination is common", add the one-domain caveat to its contrary entry per FR-002 (partial)
- [X] T020 Adopt the reviewer's optional C12-R4 `revised_text` ("unrecognised or misreported termination") and log it in `wording_log` per FR-007 (partial)
- [X] T021 Append a round-3 section to `specs/rp-085-c12-r4-evidence/verification.md` (counted 7, 5 direct) per plan: audit trace (partial)

## Phase 9: Convergence

- [X] T022 Merge ECT (arxiv:2608.23623, abstract and Sec 1: 252/288 unsafe completions under the termination critic vs 0/288 with evidence-carrying termination; 40/66 premature terminations for the controller) as a C12-R4 `contrary` entry, `merged_from` "redteam-RP-149", `revision` 3, "awaiting re-review", after own identity, sha256 and locator check per FR-002 / FR-003 / redteam-C12 R4 missed_contrary (missing)
- [X] T023 Merge Groot and Valdenegro-Toro (doi:10.18653/v1/2024.trustnlp-1.13; NCE positive for all models) and Chhikara (arxiv:2502.11028; GPT-4o 35% accuracy, ECE 0.45 on SimpleQA) as indirect C12-R4 `contrary` entries per FR-002 / FR-003 / FR-007 / redteam-C12 R4 missed_contrary (missing)
- [X] T024 Make the False Success contrary entry (arxiv:2606.09863) state its bearing against stop reasons (a falsely successful run ends with a normal stop reason) and answer the 2-vs-9 imbalance (contrary list now 5) per FR-006 / redteam-C12 R4 cherry_picking (partial)
- [X] T025 Concede: narrow C12-R4 `revised_text` to the red team's proposed wording (stop reasons expose cap, timeout, cancellation and error only; normal-but-incomplete runs need a state check) with a `wording_log` entry per FR-006 / redteam-C12 R4 verdict "concede" and overstated_links (contradicts)
- [X] T026 Add `directness_note` to Zilberstein and Dean and Boddy: home field, indirect, and they assume measurable quality of partial results, which LLM music output lacks per FR-007 / redteam-C12 R4 directness_disputes (partial)
- [X] T027 Answer must_answer from code facts: a plan reply ending at max_tokens, pause or context limit is marked incomplete (`llm_song_plan.cpp`); a normally ended reply is checked only structurally (MGL validates, lint, at least one SECTION) and then proposed for the person's approval; no check compares delivered sections with the requested form; record in `argument_note` and `gaps` per FR-006 / redteam-C12 R4 must_answer (missing)
- [X] T028 Accept the base-rate comment (19 supports, 20 opposes; only ECT tests termination signals) and log RP-149 identity/full-text checks in `search-log-C12.jsonl` with screening rows per FR-005 / redteam-C12 R4 base_rate_comment (partial)
- [X] T029 Add a `redteam_response` list to C12-R4 covering every audit item, verdict and must_answer; rewrite `argument_note` (<= 4 sentences, revision 6) per FR-006 / reconcile brief (missing)
- [X] T030 Append a red-team RP-149 section to `specs/rp-085-c12-r4-evidence/verification.md` per plan: audit trace (missing)

## Phase 10: Convergence

- [X] T031 ECT (arxiv:2608.23623): finding states 252/288 is over a designed grid of injected termination faults, where completion, self-check, heuristic and critic-core signals each allowed 252/288 and the full-trace LLM critic 56/288; it shows normal stop signals cannot see such faults, not how common they are per review-round4-C12 contrary_reviews (contradicts)
- [X] T032 Rewrite the C12-R4 `argument_note` (revision 7): move ECT out of "the commonest incompleteness ends normally" into "normal stop signals cannot see such faults"; describe Groot as overconfident on math for all but GPT-4 and underconfident on sentiment; drop "awaiting re-review" per review-round4-C12 argument_notes / FR-006 (contradicts)
- [X] T033 Chhikara (arxiv:2502.11028): locator Sec 4.1 "Quantifying Baseline Calibration of LLMs", Table 2; add TriviaQA GPT-4o 90% accuracy, ECE about 0.07 (overconfidence concentrated on hard questions) per review-round4-C12 (partial)
- [X] T034 Add to `gaps`: whether people notice or act on a reported stop reason is untested (no human study) per review-round4-C12 redteam_response_review (missing)
- [X] T035 Append a corrected search-log line for 2502.11028 (Sec 4.1, Table 2; earlier line said Sec 5) without rewriting history per FR-005 (partial)
- [X] T036 Set round-4 `review_status` on the three R4 red-team contrary entries; add `answer_type` to every C12-R4 `redteam_response` item; add a reply for the red team's "users notice" remark per reconcile brief answer codes (missing)
- [X] T037 Add a one-line `no_direct_search` field to C12-R4 per review-round4-C12 no_direct_search_review (missing)
- [X] T038 Append a round-4 section to `specs/rp-085-c12-r4-evidence/verification.md` (counted 7, 5 direct) per plan: audit trace (missing)

## Phase 11: Convergence

- [X] T039 Replace C12-R4 `no_direct_search` with the reviewer's text (9 preregistered R4 queries, 168 screened, search-log-redteam-C12.jsonl; alert-fatigue and automation-bias works oppose indirectly but were screened, not read) per review-round5-C12 no_direct_search_review (partial)
- [X] T040 Extend the `gaps` clause on stop reasons to name the indirect alert-fatigue/automation-bias opposition (screened, not read), with a wording_log entry, per review-round5-C12 (partial)
- [X] T041 Add a redteam_response item (c) for red-team evidence doi:10.52202/085713-4082 (Cemri et al., MAST, mixed): already a counted link, red-team figures premature termination 6.2% and missing verification 8.2%; cite the 12.4% not-recognising-completion share in the argument_note's "frequent" (revision 8) per review-round5-C12 redteam_response_review (missing)
- [X] T042 Set `verdict_proposed` to "partial" on link doi:10.1007/978-3-032-37682-4_29 (The Illusion of Success) per review-round5-C12 verdict_proposed_audit (contradicts)
- [X] T043 Append a round-5 section to `specs/rp-085-c12-r4-evidence/verification.md` (counted 7, direct 5) per plan: audit trace (missing)

## Phase 12: Convergence

- [X] T044 C12-R4 `argument_note` (revision 9): split the chained clauses with semicolons ("of annotated multi-agent failures; AgentBench finds such endings frequent; and False Success finds") with a wording_log entry per review-round6-C12 W4 / argument_notes C12-R4 (partial)
- [X] T045 Record the round-6 Cemri re-verification (supports/indirect, 12.4% and 6.2% verified) and Illusion of Success partial in a round-6 section of `specs/rp-085-c12-r4-evidence/verification.md` (counts 7/5 unchanged) per plan: audit trace (missing)
