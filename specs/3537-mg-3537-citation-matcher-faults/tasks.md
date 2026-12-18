# Tasks: Citation matcher faults are fixed (MG-3537)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Scratch**: `<scratch>/rpw` is the detached research/paper 306462d32 worktree; `<scratch>/pre3537/` holds the old tools.

## Phase 1: Setup

- [X] T001 Confirm `<scratch>/rpw` contains 10779d87b, 8f50caf6a and 9aa264845, and save `8f50caf6a^` reread_audit.py, `10779d87b^` oa.py and `9aa264845^` integrate.py to `<scratch>/pre3537/` (quickstart.md step 2)

## Phase 3: User Story 1 - matcher hits (P1)

- [X] T002 [US1] Run `python -I docs/lab/paper/tools/reread_audit.py selftest` in `<scratch>/rpw` (9 planted cases pass) and the scratch runner's old-matcher lines (the 4 fault cases wrong on `match_lines`) per data-model.md findings 1-2

## Phase 4: User Story 4 - counting does not move (P1)

- [X] T003 [US4] `cmp` `evidence-register.json` and `claim-evidence-matrix.csv` from the `9aa264845^` and the new generator, and `reread_audit.py counts` plus plain `cites C01`..`C20` from the old and new matcher (quickstart.md step 4)

## Phase 5: User Story 2 - register fields (P2)

- [X] T004 [US2] Plant a null `music_domain` in a scratch copy of `evidence/literature/C01.json`; run the old and new generator and record exit codes; restore the tree
- [X] T005 [US2] On the unmodified inputs, count the arXiv-copy and shared-author entries in the new `validation-report.md` and confirm the old report has neither section; run `python -I docs/lab/paper/tools/test_integrate_redteam.py`

## Phase 6: User Story 3 - search client (P2)

- [X] T006 [US3] Run `python -I docs/lab/paper/tools/oa.py selftest` (new: all pass, key never printed or logged) and the scratch runner's old-client calls (5 fault cases fail, 2 unchanged cases pass) per data-model.md finding 8

## Phase 7: Polish

- [X] T007 Confirm `git status --short` in `<scratch>/rpw` is empty and record every result, with the four items left with research, in specs/3537-mg-3537-citation-matcher-faults/quickstart.md "## Result"

## Dependencies

T001 first; T002-T006 independent of each other (each restores the scratch tree); T007 last.

## Implementation strategy

US1 (the matcher) is the MVP and US4 guards AC-2; US2 and US3 cover the other RP-735 fixes. No engineering source changes.
