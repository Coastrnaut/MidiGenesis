# Tasks: Evidence C12-R2 (RP-083)

**Input**: Design documents from `specs/rp-083-c12-r2-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-082 has finished its edit of
`docs/lab/paper/evidence/literature/C12.json` (serial order R1 → R2 → R3 → R4).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-083-c12-r2-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups only) in
`%USERPROFILE%/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
audit trace in `specs/rp-083-c12-r2-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up the three C12 lit files to `sk-c12/backup-rp083/` and record their sha256
- [X] T002 Re-read the C12-R2 object in `docs/lab/paper/evidence/literature/C12.json` and list existing `work_key`s in `sk-c12/rp083-existing.txt`
- [X] T003 Create `specs/rp-083-c12-r2-evidence/verification.md` with the audit-trace table header

## Phase 2: Foundational

- [X] T004 Load the 3 candidates from `docs/lab/paper/evidence/literature/candidates/scout-sys/C12-R2.json`; skip duplicates and log skips in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: 3 of 3 candidates merged or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [US1] Verify identity of arxiv:2609.18112, arxiv:2611.23558 and arxiv:2603.00356 via OpenAlex (bearer header, never printed); record in `verification.md`; log queries in `lit/search-log-C12.jsonl` with notes `RP-083 verify`
- [X] T006 [US1] Recompute sha256 of each file in `docs/pdf/` against `cache_sha256` (planning pre-check: 3/3 match); re-fetch once from arXiv if needed; record in `verification.md`
- [X] T007 [US1] Read each locator yourself; confirm or correct each finding naming its setting (real system, simulator, trace replay, testbed) and separating measured results from motivation (research D3, spec FR-011); record corrections in `verification.md`
- [X] T008 [US1] Merge verified candidates into C12-R2 `links` in `docs/lab/paper/evidence/literature/C12.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness`, `verification`, `"review_status": "awaiting re-review"`; state in `limitations` that latency, not spend shares, was measured where applicable (research D4)
- [X] T009 [US1] Add any verified contrary finding (for example request-count limits ignoring per-request cost) to C12-R2 `contrary` in `docs/lab/paper/evidence/literature/C12.json`
- [X] T010 [US1] Append one row per decision to `docs/lab/paper/evidence/literature/screening-C12.csv` with `claim_reason` C12-R2

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows from counted or merged links and concedes benign-user throttling.
**Independent test**: quickstart step 4.

- [X] T011 [US2] Rewrite C12-R2 `argument_note` in `docs/lab/paper/evidence/literature/C12.json` in at most 4 sentences per research D7; increment `argument_note_revision`

## Phase 5: User Story 3 - Directness and closure stated (P2)

**Goal**: honest counts and a direct link or a `no_direct_search` string.
**Independent test**: quickstart steps 1 and 5.

- [X] T012 [US3] If no merged item verified as direct, run >= 6 queries over OpenAlex and Crossref per research D6, log them in `lit/search-log-C12.jsonl` with notes `RP-083 no-direct`, and add a one-line `no_direct_search` to C12-R2 in `docs/lab/paper/evidence/literature/C12.json`; otherwise record "direct pending re-review" in `verification.md`
- [X] T013 [US3] Record counted 2 + merged N, and that closure (3 counted) waits for the lead's re-review, in `specs/rp-083-c12-r2-evidence/verification.md`

## Phase 6: Polish

- [X] T014 Validate `docs/lab/paper/evidence/literature/C12.json` parses and run all quickstart checks in `specs/rp-083-c12-r2-evidence/quickstart.md`; hand the file to RP-084
- [X] T015 Record status "implemented, awaiting re-review" in `verification.md`; leave `checklists/evidence.md` open for the reviewer

## Dependencies

- RP-082 done → Phase 1 → Phase 2 → US1 → US2 → US3 → Polish. T008-T009 and T012 edit the same file: sequential.

## Parallel example

- Text extraction for the 3 PDFs (T007) can run while T005 identity lookups finish (different files).

## Implementation strategy

MVP = US1. Then the note, then the honest closure statement. Stop and report on any identity or locator failure.

## Phase 7: Convergence

- [X] T016 Lead's independent re-review of the 3 merged C12-R2 links (arxiv:2609.18112, arxiv:2611.23558, arxiv:2603.00356) and 2 merged contrary entries; C12-R2 stays at counted 2 until at least one passes, so the 3-link acceptance is not yet met per FR-001, FR-010, SC-002 (partial)
- [X] T017 Lead's re-review of FairServe (arxiv:2411.15997) wording after 560379dd, so the already-merged direct LLM-serving link can count per FR-001 (partial)

## Phase 8: Convergence

- [X] T018 Rewrite C12-R2 `argument_note` per review-round3-C12: concede that throughput-fair shares (VTC, DLPM) left 28-32x TTFT spikes (Token Latency Fairness), FairServe in a trace-replay evaluation, Duru as slowdown-driven admission, latency not spend, transfer to per-role spend argued not measured, no "pending re-review" per FR-006 (missing)
- [X] T019 Add a Token Latency Fairness contrary entry (Sec 1, Table 1) to C12-R2 per FR-006 (missing)
- [X] T020 FairServe (arxiv:2411.15997): replace "simulator" with "trace-replay evaluation" in its link entry, set it to counted (round-3 verdict), `lead_fix` recorded per T017 (partial)
- [X] T021 Merge the two FairServe C12-R2 contrary entries into one per T016 (partial)
- [X] T022 Set `review_status` of the 3 merged links and 2 merged contrary entries to the round-3 verdict; Cunningham `entailment` limited to "per-tenant entitlements protected guaranteed tenants during overload"; Duru `entailment` worded as admission limits per FR-010 (partial)
- [X] T023 Append a round-3 section to `specs/rp-083-c12-r2-evidence/verification.md` (counted 6, 4 direct) per plan: audit trace (partial)

## Phase 9: Convergence

- [X] T024 Merge TAB (arxiv:2604.05164, abstract: adaptive per-turn budgets save up to 35% tokens / 30% latency over static, up to 20% / 15% on agentic workflows) as a C12-R2 `contrary` entry, `merged_from` "redteam-RP-149", `revision` 3, "awaiting re-review", after own identity, sha256 and locator check per FR-002 / FR-003 / FR-011 / redteam-C12 R2 missed_contrary (missing)
- [X] T025 Narrow C12-R2 `revised_text` to the red team's proposed wording (insulation by construction; evidence is LLM-serving latency/throughput, not spend; static shares can starve the needy role; not shown better than adaptive allocation) with a `wording_log` entry per FR-006 / redteam-C12 R2 verdict "narrow" and cherry_picking (contradicts)
- [X] T026 Token Management (arxiv:2603.00356): record in the link and contrary entries, from own reading (Sec 5, Fig. 6 text), that protection of guaranteed tenants was bought by rejecting 47% of spot requests during overload, and concede it in the `argument_note` per FR-006 / redteam-C12 R2 overstated_links (contradicts)
- [X] T027 Add `directness_note` "direct mechanism, indirect outcome (serving latency/throughput, not spend)" to the LLM-serving C12-R2 links per FR-007 / redteam-C12 R2 directness_disputes (partial)
- [X] T028 Answer must_answer from code facts: per-role budgets are fixed counts (`roleProviderBudget`, `src/orchestration/role_configuration.cpp`); an exhausted role's call is refused before dispatch ("call budget exhausted", `role.cpp`), later roles are skipped and the session ends BudgetExhausted (`coordinator.cpp`); parallel calls draw on a shared token budget with reservations (`parallel_roles.cpp`); no multi-call plan is checked up front and no comparison with adaptive allocation exists; record in `argument_note`, `gaps` per FR-006 / redteam-C12 R2 must_answer (missing)
- [X] T029 Accept the base-rate comment (evidence type, not balance, is the problem); log RP-149 identity/full-text checks in `search-log-C12.jsonl` and a screening row for TAB per FR-005 / redteam-C12 R2 base_rate_comment (partial)
- [X] T030 Add a `redteam_response` list to C12-R2 covering every audit item, verdict and must_answer; rewrite `argument_note` (<= 4 sentences, revision 6) per FR-006 / reconcile brief (missing)
- [X] T031 Append a red-team RP-149 section to `specs/rp-083-c12-r2-evidence/verification.md` per plan: audit trace (missing)

## Phase 10: Convergence

- [X] T032 TAB (arxiv:2604.05164): finding and entailment say the up-to 35%/30% (20%/15%) savings are against static and off-the-shelf LLM-judge budget baselines together; add the best-static comparisons (BFCL 28.8% at 3.4k vs 27.4% at 4.3k tokens; Tau-Bench 29.2% at 11.3k vs 28.0%); TAB allocates within a global per-problem cap, so it argues against fixed per-step splits, not against caps; learned (GRPO) policy per review-round4-C12 contrary_reviews (contradicts)
- [X] T033 Rewrite the C12-R2 `argument_note` (revision 7) TAB concession accordingly and drop the "awaiting re-review" marker per review-round4-C12 argument_notes / FR-006 (contradicts)
- [X] T034 Correct the TAB `redteam_response` item and add `answer_type` to every C12-R2 item per reconcile brief answer codes / review-round4-C12 redteam_response_review (missing)
- [X] T035 Set the TAB contrary `review_status` to the round-4 verdict after the fix per review-round4-C12 (partial)
- [X] T036 Add a one-line `no_direct_search` field to C12-R2 (direct for mechanism only; none for spend between roles) per review-round4-C12 no_direct_search_review / FR-008 (missing)
- [X] T037 Append a round-4 section to `specs/rp-083-c12-r2-evidence/verification.md` (counted 6, 4 direct mechanism-only) per plan: audit trace (missing)

## Phase 11: Convergence

- [X] T038 Update the stale "awaiting re-review" action string on C12-R2 redteam_response item 0 per review-round5-C12 redteam_response_review (partial)
- [X] T039 Name the red-team trail file search-log-redteam-C12.jsonl in C12-R2 `no_direct_search` per review-round5-C12 no_direct_search_review (partial)
- [X] T040 TAB (arxiv:2604.05164): note that on Terminal-Bench TAB is 0.1 pp below the best static split, so "maintained accuracy" means about equal, per review-round5-C12 contrary_reviews (partial)
- [X] T041 Append a round-5 section to `specs/rp-083-c12-r2-evidence/verification.md` (counted 6, direct 4 mechanism only) per plan: audit trace (missing)
