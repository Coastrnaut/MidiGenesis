# Tasks: RP-191 floor and funding-trigger record

**Input**: specs/rp-191-floor-funding-trigger-record/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Deliverable**: `docs/lab/research-review-audit/study400-floor-trigger-record.md` (R below)
**Tests**: none as code; quickstart.md checks, logged in status.md (FR-011)

## Phase 1: Setup

- [X] T001 Create R with header (date, author research, outcome-blind and holdout statement, sources list with commits) in docs/lab/research-review-audit/study400-floor-trigger-record.md

## Phase 2: Foundational

- [X] T002 Collect values read-only (b136 at 6ea69dd64 and its four commits; steer.md 844e3741f §5 and §8; blob ids for the six trigger files) into specs/rp-191-floor-funding-trigger-record/status.md

## Phase 3: User Story 1 - floor record (P1)

**Independent test**: quickstart step 2

- [X] T003 [US1] Quote steer 844e3741f §5 heading and item 1 verbatim (14:58 EST, "all recommended") and the b136 floor line, with both floor arithmetic statements and their conditions, in docs/lab/research-review-audit/study400-floor-trigger-record.md
- [X] T004 [US1] Write the F0b-4 receipt search, its result at writing and the committer's repeat instruction (no back-dating) in docs/lab/research-review-audit/study400-floor-trigger-record.md

## Phase 4: User Story 2 - H1 literals (P1)

**Independent test**: quickstart step 1

- [X] T005 [US2] Quote every b136 literal line verbatim (12 first-block lines, L2, L3, L6) in a table with EST time, first-appearance commit and status, the superseded 17:50 X exposure line labelled, and the 18:23 "Keep medium" confirmation, in docs/lab/research-review-audit/study400-floor-trigger-record.md

## Phase 5: User Story 3 - sealed rule and amendment 003 (P2)

**Independent test**: quickstart steps 3 and 5

- [X] T006 [US3] Write the six-row sealed-file table (path, role, owner words, sealing commit and time, blob at seal, blob at HEAD, worktree blob, sha256, commits = 1) in docs/lab/research-review-audit/study400-floor-trigger-record.md
- [X] T007 [US3] Write "Disposition of amendment 003: owner-approved" with source (d85fcbb1f, owner words, 004 correction), the stale 12-09 audit note, and research's labelled reading of T1-T6 vs decision 1, in docs/lab/research-review-audit/study400-floor-trigger-record.md

## Phase 6: Polish

- [X] T008 Run quickstart.md steps 1-5 and log results in specs/rp-191-floor-funding-trigger-record/status.md
- [X] T009 Add "Open items" (owner words or engineering output not yet present; committer's receipt re-check) to docs/lab/research-review-audit/study400-floor-trigger-record.md
- [x] T010 (BLOCKED: committer step, not this agent) Committer (research lead) repeats the receipt search just before committing and records the result in specs/rp-191-floor-funding-trigger-record/status.md

## Dependencies

T001 -> T002 -> (T003, T004, T005, T006, T007 sequential, one file) -> T008 -> T009 -> T010. US1-US3 are independent in content but share one file, so no [P].

## Strategy

MVP = US1 (B1 item 5). US2 and US3 complete the acceptance row.
