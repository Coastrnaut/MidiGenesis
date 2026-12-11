# Tasks: Remove rounds 1 - inventory and frozen allow-list (RP-233)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/allow-list.md, quickstart.md
**Tests**: none requested; quickstart.md checks. Output folder `O` = `docs/lab/research-review-audit/rp-233/`.

## Phase 1: Setup

- [X] T001 Create `O/` and write `O/terms.txt` (27 lower-case words, one per line: round, rounds, round0..round20, r5, r6, r7, r8)

## Phase 2: Foundational

- [X] T002 Confirm RP-189 `docs/lab/research-review-audit/rp-189/inventory.tsv` exists and read its walk commit, path list and class column (no second walk)

## Phase 3: User Story 1 - every match classified (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Collect text matches with the fixed-word `git grep` of research.md D2 (holdout, rp-189 and rp-233 output folders excluded); take `docs/lab/research-review-audit/rulings-2026-12-10.md` with `-o` only (line number and word, no text; research.md D5)
- [X] T004 [US1] Collect path matches from the RP-189 path list with the same word list
- [X] T005 [US1] Classify every match by research.md D3 order ("reason empty for live; else one reason value"); gated-spec only for path rows (full path found in a tracked `specs/NNN-mg-*` file)
- [X] T006 [US1] Write `O/inventory.tsv` (header with walk commit; columns `path line kind term class reason`; sorted by path, line)

## Phase 4: User Story 2 - allow-list (P1)

**Independent test**: quickstart steps 3-4.

- [X] T007 [US2] Write `O/allow-list.tsv` per contracts/allow-list.md: folder entries where every file under a folder is kept for one reason, file entries otherwise, name entries for kept path names used in live text
- [X] T008 [US2] Check 0 live rows covered and 0 kept rows uncovered; record both numbers in `O/README.md`

## Phase 5: User Story 3 - reproducible recount (P2)

- [X] T009 [US3] Write `O/README.md`: purpose, owner words, term list explained, the one-line recount (text and path counts), the walk-commit counts, the underscore-name information count, comparison with the baseline (285 / 925 / 32,822 / 129 / 2,915) with reasons, classification order in plain English, counts by class and reason, the literature review-round file count versus the brief's 194, and the hand-over to RP-234/235/237 and engineering B25/B27

## Phase 6: Polish

- [X] T010 Run quickstart.md and record results in `specs/rp-233-remove-rounds-1-inventory/status.md`
- [X] T011 Hand outputs to the research lead for commit (agent does not commit)
- [ ] T012 BLOCKED (engineering): engineering confirms its B25/B27 check reads `allow-list.tsv` as specified (or proposes a format change)

## Dependencies

T001 → T002 → T003/T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011. T012 waits on engineering.

## Parallel opportunities

T003 and T004 are independent (text vs paths).

## Implementation strategy

MVP = US1 (classified inventory); US2 makes it usable by engineering; US3 makes it checkable by anyone.
