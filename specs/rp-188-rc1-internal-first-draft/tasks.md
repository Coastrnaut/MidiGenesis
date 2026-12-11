# Tasks: RC1 internal first draft and review (RP-188)

**Input**: `specs/rp-188-rc1-internal-first-draft/` (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: none requested; validation is quickstart.md.
`A/` = `docs/lab/research-review-audit/agents-1210b/`.

## Phase 1: Setup

- [X] T001 Record the input commit (research/paper HEAD) and the CR/LF counts of docs/lab/paper/manuscript.md and docs/lab/paper/technical-report.md in specs/rp-188-rc1-internal-first-draft/status.md

## Phase 2: Foundational

- [X] T002 Confirm every review and fix commit in spec §Context resolves (`git cat-file -t`) and record the list in specs/rp-188-rc1-internal-first-draft/status.md

## Phase 3: User Story 1 - disposition register (P1)

**Goal**: every b139, b133 and RP-C item has a disposition with its commit. **Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Write the 17 b139 rows (F1-F17) in A/rp188-disposition-register.md from A/b142-tr-fixes-log.md, with status from "applied, applied with a change, closed by a later pass, blocked (T6), carried, not applied", current file:line and commit ca2cbeb8c
- [X] T004 [US1] Write the 15 b133 rows (J1-J7, L1-L8) in A/rp188-disposition-register.md from A/b137-consistency-fixes-log.md (4cd677201) and A/b138-open-items-log.md (75b5553dc)
- [X] T005 [US1] Write the 4 RP-C rows (R19-10, 25, 26, 27) in A/rp188-disposition-register.md with source lines from A/b29-13r3-research-response.md and A/b76/README.md
- [X] T006 [US1] Add the prior-pass totals (b115/b117, b118/b123) to A/rp188-disposition-register.md

## Phase 4: User Story 2 - non-writer re-check (P1)

**Goal**: each changed place verified with a citation. **Independent test**: quickstart step 3.

- [X] T007 [US2] Re-check the 17 b139 places in docs/lab/paper/technical-report.md (and the 2 MS places) against their cited sources; write verdicts in A/rp188-recheck.md
- [X] T008 [US2] Re-check the 15 b133 places in both paper files against their sources; write verdicts in A/rp188-recheck.md
- [X] T009 [US2] Fix any unsupported or contradicted place in docs/lab/paper/manuscript.md (CRLF) or docs/lab/paper/technical-report.md (LF), log old -> new in A/rp188-recheck.md, and write any engineering need to specs/rp-188-rc1-internal-first-draft/handoff.md (no defect found; no handoff needed)

## Phase 5: User Story 3 - outcome screen and slots (P1)

**Goal**: 0 outcome sentences, every slot a placeholder. **Independent test**: quickstart steps 4-5.

- [X] T010 [P] [US3] List every RC1 slot in both paper files (markers per research.md R3) with its text and placeholder verdict in A/rp188-recheck.md
- [X] T011 [P] [US3] Screen every line naming RC1, R-1..R-6, P1-P5, lane O or an E-number in both paper files (method research.md R4) and record the outcome count in A/rp188-recheck.md

## Phase 6: Polish

- [X] T012 Run quickstart.md steps 1-7 and record results, the line-ending counts after, and the totals in specs/rp-188-rc1-internal-first-draft/status.md
- [ ] T013 Hand the files to the research lead for commit; after the commit, replace "this feature's commit" in A/rp188-disposition-register.md with the id (blocked: lead commit)

## Dependencies

T001-T002 first; US1 (T003-T006) before US2 (T007-T009, uses the register rows); US3 (T010-T011) independent of US1/US2
but after T009 if T009 edits a paper file; T012 last; T013 after the lead's commit.

## Parallel

T010 and T011 read the same files and write different sections; run together. T003-T005 write one file: serial.

## Strategy

MVP = US1 (the register). Then US2 and US3, which together meet the ledger acceptance.
