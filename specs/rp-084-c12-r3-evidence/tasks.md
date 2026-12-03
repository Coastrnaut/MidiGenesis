# Tasks: Evidence C12-R3 (RP-084)

**Input**: Design documents from `specs/rp-084-c12-r3-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-083 has finished its edit of
`docs/lab/paper/lit/C12.json` (serial order R1 → R2 → R3 → R4).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-084-c12-r3-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups only) in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
audit trace in `specs/rp-084-c12-r3-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up the three C12 lit files to `sk-c12/backup-rp084/` and record their sha256
- [X] T002 Re-read the C12-R3 object in `docs/lab/paper/lit/C12.json` and list existing `work_key`s in `sk-c12/rp084-existing.txt`
- [X] T003 Create `specs/rp-084-c12-r3-evidence/verification.md` with the audit-trace table header

## Phase 2: Foundational

- [X] T004 Load the 6 candidates from `docs/lab/paper/lit/candidates/scout-sys/C12-R3.json`; skip duplicates and log skips in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: 6 of 6 candidates merged or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [P] [US1] Verify identity of arxiv:2609.29095, arxiv:2610.15884, arxiv:2608.02645 and arxiv:2504.08865 via OpenAlex (bearer header, never printed); record in `verification.md`; log queries with notes `RP-084 verify`
- [X] T006 [P] [US1] Verify doi:10.1145/3676151.3719372 via Crossref and OpenAlex (twin arXiv 2501.12469) and the OSDI 2022 paper via an OpenAlex title search plus the USENIX open-access proceedings page; record in `verification.md`
- [X] T007 [US1] Recompute sha256 of each file in `docs/pdf/` against `cache_sha256` (planning pre-check: 6/6 match); re-fetch once if needed; record in `verification.md`
- [X] T008 [US1] Read each locator yourself; confirm or correct each finding; for Exactly-Once and Verified Tool Calls also extract the idempotency-key / verify-before-retry result for the contrary entry; record corrections in `verification.md`
- [X] T009 [US1] Decide per candidate per research D2-D4: direct only for duplicate/resend behaviour with an LLM in the loop; ICPE outage study `indirect` (scout label in `scout_directness`) or screened out if it fails the why test; incident study's back-off finding to `contrary` only; record in `verification.md`
- [X] T010 [US1] Merge supporting candidates into C12-R3 `links` in `docs/lab/paper/lit/C12.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness`, `verification`, `"review_status": "awaiting re-review"`
- [X] T011 [US1] Add contrary entries (idempotency keys, verify-before-retry, back-off retry) to C12-R3 `contrary` in `docs/lab/paper/lit/C12.json` with `bearing`, `revision` 3, `merged_from`, `music_domain`, `review_status`
- [X] T012 [US1] Append one row per decision to `docs/lab/paper/lit/screening-C12.csv` with `claim_reason` C12-R3

## Phase 4: User Story 2 - Argument note answers idempotent retry (P1)

**Goal**: note entails record-before-dispatch and no automatic resend, and answers the idempotent-retry alternative.
**Independent test**: quickstart step 4.

- [X] T013 [US2] Rewrite C12-R3 `argument_note` in `docs/lab/paper/lit/C12.json` in at most 4 sentences per research D6; increment `argument_note_revision`

## Phase 5: User Story 3 - Directness stated (P2)

**Goal**: a verified direct link (pending re-review) or a `no_direct_search` string.
**Independent test**: quickstart steps 1 and 5.

- [X] T014 [US3] If no candidate verified as direct, run >= 6 queries over OpenAlex and Crossref per research D5, log with notes `RP-084 no-direct`, and add a one-line `no_direct_search` to C12-R3 in `docs/lab/paper/lit/C12.json`; otherwise record "direct pending re-review" and counted 4 (0 direct) + merged N in `verification.md`

## Phase 6: Polish

- [X] T015 Validate `docs/lab/paper/lit/C12.json` parses and run all quickstart checks in `specs/rp-084-c12-r3-evidence/quickstart.md`; hand the file to RP-085
- [X] T016 Record status "implemented, awaiting re-review" in `verification.md`; leave `checklists/evidence.md` open for the reviewer

## Dependencies

- RP-083 done → Phase 1 → Phase 2 → US1 → US2 → US3 → Polish. T005 and T006 in parallel; T010, T011, T013, T014 edit the same file: sequential.

## Parallel example

- T005 (OpenAlex) and T006 (Crossref, USENIX page) together.

## Implementation strategy

MVP = US1. Then the note, then the directness statement. Stop and report on any identity or locator failure.

## Phase 7: Convergence

- [ ] T017 Lead aligns the `directness` of counted link arxiv:2611.23307 in `docs/lab/paper/lit/C12.json` with the round-2 review label (`indirect`) per FR-007 (contradicts)
- [ ] T018 Independent re-review of the 4 merged links and 3 merged contrary entries of C12-R3; count those that pass per FR-001 / FR-010 (partial)
- [ ] T019 Reviewer confirms the ICPE exclusion (scout label direct) and weighs Exactly-Once as non-independent of Li 2026 (same single author) per FR-007 (partial)
