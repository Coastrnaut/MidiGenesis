# Tasks: Evidence C12-R4 (RP-085)

**Input**: Design documents from `specs/rp-085-c12-r4-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-084 has finished its edit of
`docs/lab/paper/lit/C12.json` (serial order R1 → R2 → R3 → R4; RP-085 is last).

All paths are relative to `C:/GIT/MidiGenesis`. Shell commands set `SPECIFY_FEATURE_DIRECTORY=specs/rp-085-c12-r4-evidence`
and `SPECIFY_FEATURE_NO_PERSIST=1`; Python runs with `-I`; scratch (backups only) in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c12/`;
audit trace in `specs/rp-085-c12-r4-evidence/verification.md`.

## Phase 1: Setup

- [X] T001 Back up the three C12 lit files to `sk-c12/backup-rp085/` and record their sha256
- [X] T002 Re-read the C12-R4 object in `docs/lab/paper/lit/C12.json` and list existing `work_key`s in `sk-c12/rp085-existing.txt`
- [X] T003 Create `specs/rp-085-c12-r4-evidence/verification.md` with the audit-trace table header

## Phase 2: Foundational

- [X] T004 Load the 4 candidates from `docs/lab/paper/lit/candidates/scout-sys/C12-R4.json`; skip duplicates and log skips in `lit/screening-C12.csv`

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: 4 of 4 candidates merged or dropped with a logged reason.
**Independent test**: quickstart steps 2, 3, 6.

- [X] T005 [US1] Verify identity of arxiv:2606.09863 and arxiv:2610.25768 via OpenAlex and doi:10.1007/978-3-032-37682-4_29 via Crossref and OpenAlex (twin arXiv 2603.03116, different title); reuse RP-082's identity and hash rows for arxiv:2609.38699 (cite `specs/rp-082-c12-r1-evidence/verification.md`); record in `verification.md`; log queries with notes `RP-085 verify`
- [X] T006 [US1] Recompute sha256 of each file in `docs/pdf/` against `cache_sha256` (planning pre-check: 4/4 match); re-fetch once if needed; record in `verification.md`
- [X] T007 [US1] Read each locator yourself (for Budget Boundary Effects, re-read Abstract and Sec 1 for the reporting recommendation); confirm or correct each finding; record corrections in `verification.md`
- [X] T008 [US1] Merge verified candidates into C12-R4 `links` in `docs/lab/paper/lit/C12.json` with all scout fields, `"revision": 3`, `"merged_from": "scout-sys"`, `"music_domain": false`, verified `directness`, `verification`, `"review_status": "awaiting re-review"`; `limitations` states the transfer limit for false-success studies (agent self-report and benchmark grading, not a caller stop-reason field) and, for Illusion of Success, that the arXiv v1 text under its earlier title was read
- [X] T009 [US1] Append one row per decision to `docs/lab/paper/lit/screening-C12.csv` with `claim_reason` C12-R4

## Phase 4: User Story 2 - Argument note (P1)

**Goal**: note follows from counted or merged links and concedes the contract-algorithm alternative.
**Independent test**: quickstart step 4.

- [X] T010 [US2] Rewrite C12-R4 `argument_note` in `docs/lab/paper/lit/C12.json` in at most 4 sentences per research D5 (Dean and Boddy background only); increment `argument_note_revision`

## Phase 5: User Story 3 - Directness recorded (P2)

**Goal**: each merged item has `directness` and `music_domain`; counted direct links unchanged (2).
**Independent test**: quickstart steps 2 and 5.

- [X] T011 [US3] Confirm no counted label changed and record counted 4 (2 direct) + merged N in `verification.md`

## Phase 6: Polish

- [X] T012 Validate `docs/lab/paper/lit/C12.json` parses and run all quickstart checks in `specs/rp-085-c12-r4-evidence/quickstart.md`; hand off to RP-129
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
