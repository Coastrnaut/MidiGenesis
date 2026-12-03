# Tasks: Evidence C12-R2 (RP-083)

**Input**: Design documents from `specs/rp-083-c12-r2-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-082 has finished its edit of
`docs/lab/paper/lit/C12.json` (serial order R1 → R2 → R3 → R4).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-083-c12-r2-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups only) in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
audit trace in `specs/rp-083-c12-r2-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up the three C12 lit files to `sk-c12/backup-rp083/` and record their sha256
- [X] T002 Re-read the C12-R2 object in `docs/lab/paper/lit/C12.json` and list existing `work_key`s in `sk-c12/rp083-existing.txt`
- [X] T003 Create `specs/rp-083-c12-r2-evidence/verification.md` with the audit-trace table header

## Phase 2: Foundational

- [X] T004 Load the 3 candidates from `docs/lab/paper/lit/candidates/scout-sys/C12-R2.json`; skip duplicates and log skips in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: 3 of 3 candidates merged or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [US1] Verify identity of arxiv:2609.18112, arxiv:2611.23558 and arxiv:2603.00356 via OpenAlex (bearer header, never printed); record in `verification.md`; log queries in `lit/search-log-C12.jsonl` with notes `RP-083 verify`
- [X] T006 [US1] Recompute sha256 of each file in `docs/pdf/` against `cache_sha256` (planning pre-check: 3/3 match); re-fetch once from arXiv if needed; record in `verification.md`
- [X] T007 [US1] Read each locator yourself; confirm or correct each finding naming its setting (real system, simulator, trace replay, testbed) and separating measured results from motivation (research D3, spec FR-011); record corrections in `verification.md`
- [X] T008 [US1] Merge verified candidates into C12-R2 `links` in `docs/lab/paper/lit/C12.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness`, `verification`, `"review_status": "awaiting re-review"`; state in `limitations` that latency, not spend shares, was measured where applicable (research D4)
- [X] T009 [US1] Add any verified contrary finding (for example request-count limits ignoring per-request cost) to C12-R2 `contrary` in `docs/lab/paper/lit/C12.json`
- [X] T010 [US1] Append one row per decision to `docs/lab/paper/lit/screening-C12.csv` with `claim_reason` C12-R2

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows from counted or merged links and concedes benign-user throttling.
**Independent test**: quickstart step 4.

- [X] T011 [US2] Rewrite C12-R2 `argument_note` in `docs/lab/paper/lit/C12.json` in at most 4 sentences per research D7; increment `argument_note_revision`

## Phase 5: User Story 3 - Directness and closure stated (P2)

**Goal**: honest counts and a direct link or a `no_direct_search` string.
**Independent test**: quickstart steps 1 and 5.

- [X] T012 [US3] If no merged item verified as direct, run >= 6 queries over OpenAlex and Crossref per research D6, log them in `lit/search-log-C12.jsonl` with notes `RP-083 no-direct`, and add a one-line `no_direct_search` to C12-R2 in `docs/lab/paper/lit/C12.json`; otherwise record "direct pending re-review" in `verification.md`
- [X] T013 [US3] Record counted 2 + merged N, and that closure (3 counted) waits for the lead's re-review, in `specs/rp-083-c12-r2-evidence/verification.md`

## Phase 6: Polish

- [X] T014 Validate `docs/lab/paper/lit/C12.json` parses and run all quickstart checks in `specs/rp-083-c12-r2-evidence/quickstart.md`; hand the file to RP-084
- [X] T015 Record status "implemented, awaiting re-review" in `verification.md`; leave `checklists/evidence.md` open for the reviewer

## Dependencies

- RP-082 done → Phase 1 → Phase 2 → US1 → US2 → US3 → Polish. T008-T009 and T012 edit the same file: sequential.

## Parallel example

- Text extraction for the 3 PDFs (T007) can run while T005 identity lookups finish (different files).

## Implementation strategy

MVP = US1. Then the note, then the honest closure statement. Stop and report on any identity or locator failure.

## Phase 7: Convergence

- [X] T016 Lead's independent re-review of the 3 merged C12-R2 links (arxiv:2609.18112, arxiv:2611.23558, arxiv:2603.00356) and 2 merged contrary entries; C12-R2 stays at counted 2 until at least one passes, so the 3-link acceptance is not yet met per FR-001, FR-010, SC-002 (partial)
- [X] T017 Lead's re-review of FairServe (arxiv:2411.15997) wording after f274dff4, so the already-merged direct LLM-serving link can count per FR-001 (partial)

## Phase 8: Convergence

- [X] T018 Rewrite C12-R2 `argument_note` per review-round3-C12: concede that throughput-fair shares (VTC, DLPM) left 28-32x TTFT spikes (Token Latency Fairness), FairServe in a trace-replay evaluation, Duru as slowdown-driven admission, latency not spend, transfer to per-role spend argued not measured, no "pending re-review" per FR-006 (missing)
- [X] T019 Add a Token Latency Fairness contrary entry (Sec 1, Table 1) to C12-R2 per FR-006 (missing)
- [X] T020 FairServe (arxiv:2411.15997): replace "simulator" with "trace-replay evaluation" in its link entry, set it to counted (round-3 verdict), `lead_fix` recorded per T017 (partial)
- [X] T021 Merge the two FairServe C12-R2 contrary entries into one per T016 (partial)
- [X] T022 Set `review_status` of the 3 merged links and 2 merged contrary entries to the round-3 verdict; Cunningham `entailment` limited to "per-tenant entitlements protected guaranteed tenants during overload"; Duru `entailment` worded as admission limits per FR-010 (partial)
- [X] T023 Append a round-3 section to `specs/rp-083-c12-r2-evidence/verification.md` (counted 6, 4 direct) per plan: audit trace (partial)
