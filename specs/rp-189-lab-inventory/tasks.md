# Tasks: docs/lab dispositions and the first main cleanup batch

**Input**: design documents in `specs/rp-189-lab-inventory/`
**Tests**: no test code; the checks in quickstart.md are run by hand (doc-only, no builds).

## Phase 1: Setup

- [X] T001 Read the eight items in docs/lab/paper/ledger.json and the RP-323 and RP-757 cards in docs/lab/idea-inventory/owner-packet/decide.md; note their acceptance lines in specs/rp-189-lab-inventory/status.md

## Phase 2: Foundational

- [X] T002 List research-owned paths of origin/main and research/paper (holdout filtered, docs/lab/engineering excluded) and count readers per path in the session scratch folder (not committed)
- [X] T003 Compute the registration list from tools/ledger/repath.cpp and the tracked frozen.json files outside tests, and the last commit date of each path

## Phase 3: User Story 1 - one disposition per file (P1)

**Independent test**: quickstart steps 1-3.

- [X] T004 [US1] Write docs/lab/idea-inventory/lab-dispositions.tsv with the header `path	on_main	size	last_commit	code_readers	doc_readers	readers	disposition	reason	main_action`, one row per path, sorted by path, LF line ends (contracts/dispositions-tsv.md)
- [X] T005 [US1] Check every protected or code-read row has main_action `keep` and every row not on main has `none (not on main)`

## Phase 4: User Story 2 - summary (P1)

**Independent test**: quickstart step 4.

- [X] T006 [US2] Write docs/lab/idea-inventory/lab-dispositions.md: counts by disposition and main action, MB per area, merge groups, living documents after merges (fewer than 40), retired-study index (RP-302), owner questions

## Phase 5: User Story 3 - batch 1 (P2)

**Independent test**: quickstart step 5.

- [X] T007 [US3] Create worktree .claude/worktrees/clb1 on new local branch research/clean-research-b1 from origin/main
- [X] T008 [US3] Select eligible top-level files of docs/lab/research-review-audit/ (main_action delete-from-main, no code reader, no reader outside the editable set, not a record), at most 200
- [X] T009 [US3] Delete them with `git rm` and re-point every mention in the editable readers to `research/paper:<path>`; commit locally with the area name, file count and MB
- [X] T010 [US3] Scan the batch branch for any remaining plain mention or Markdown link to a deleted path; record the result in specs/rp-189-lab-inventory/status.md

## Phase 6: Polish

- [X] T011 Write specs/rp-189-lab-inventory/status.md with a proposed status and reason for each of the eight items
- [X] T012 Commit research/clean-b; do not push either branch

## Dependencies

T001-T003 before US1; US2 needs US1; US3 needs US1 (eligibility comes from the table). T006 and T007-T010 can run in
parallel once T004 is done.

## Implementation strategy

US1 first (the table is the deliverable Codex reads), then US2, then the batch.

## Phase 7: Convergence

- [X] T013 Name the commits 6ffe60140 and 130dbf97c in quickstart step 1, since origin/main has moved, per SC-001 (partial)
