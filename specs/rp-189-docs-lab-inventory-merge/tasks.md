# Tasks: docs/lab inventory and merge plan toward fewer than 40 documents (RP-189)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/inventory-tsv.md, quickstart.md
**Tests**: no automated tests requested; quickstart.md recounts are the checks. Output folder `O` =
`docs/lab/research-review-audit/rp-189/`.

## Phase 1: Setup

- [X] T001 Record the walk commit (`git rev-parse HEAD` on research/paper) and create the output folder `docs/lab/research-review-audit/rp-189/` (new files only; no existing file touched)

## Phase 2: Foundational

- [X] T002 Run the D1 listing (`git ls-files -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*'`) and keep the list in the scratchpad (not committed)
- [X] T003 Recompute the repath.cpp registration rule (research.md D2: six fixed paths, tracked `*frozen.json`, paths they name, name words) read-only and write `O/registration-paths.txt` with walk commit, count and the briefed-23 comparison note

## Phase 3: User Story 1 - one inventory (P1)

**Goal**: every in-scope file has owner, class and readers. **Independent test**: quickstart steps 1-2.

- [X] T004 [US1] Scan tracked text files (holdout excluded, `O` and the RP-233 output folder excluded) for readers per research.md D3 and assign code/doc reader counts and up to five code reader paths
- [X] T005 [US1] Assign owner and class per research.md D2/D4 and data-model.md ("non-empty exactly when class is registered, frozen or parked" for protected_reason)
- [X] T006 [US1] Write `O/inventory.tsv` per contracts/inventory-tsv.md (header with walk commit and listing command; columns `path ext owner class protected_reason code_readers doc_readers code_reader_paths target action rule`; sorted by path)

## Phase 4: User Story 2 - a target for every living file (P1)

**Goal**: every row has target and action. **Independent test**: quickstart step 4.

- [X] T007 [US2] Apply a9 §3 targets to every `docs/lab/paper/` row; flag rows a9 does not cover as `not-in-a9` with a proposed target
- [X] T008 [US2] Apply PLAN §6.2 and research.md D4 folder rules to every other row; fill the `rule` column
- [X] T009 [US2] Write `O/merge-map.md`: counts (files, `.md` pages, protected), the 19 research files, folder rules, engineering share quoted from the 2026-12-09 decision packet, a9 differences, parked records (documentation-modernization.md; steer 11.10 and DV list named), one-home rule note, plain English only

## Phase 5: User Story 3 - protected files never in a merge list (P1)

**Goal**: 0 protected files with merge or retire. **Independent test**: quickstart step 3.

- [X] T010 [US3] Check that no registered or parked row has an action other than keep-protected/keep, and that frozen rows other than a9 Q10-Q14 are keep-protected; record the result in `O/merge-map.md` §protected
- [X] T011 [US3] Record reviews.md item 22 closed (targets of novelty-matrix.md, baseline.md, exp/x8-results.md, v2/*) and item 21 carried in `O/merge-map.md`; hand the one-line reviews.md §6 status edit to RP-223 (no edit here)

## Phase 6: User Story 4 - shared walk for RP-233 (P2)

- [X] T012 [US4] Add the RP-233 hand-over note (TSV path, walk commit, class column use) to `O/merge-map.md`

## Phase 7: Polish

- [X] T013 Run quickstart.md steps 1-5 and record results in `specs/rp-189-docs-lab-inventory-merge/status.md`
- [X] T014 Hand the outputs to the research lead for commit (agent does not commit); ledger RP-189 status stays with the lead
- [ ] T015 BLOCKED (owner): owner answers a9 §5 open questions 1-7 (8th record, deviations.md appends, hash-pinned files, reproduction-rules.md, equivalence-checklist.md, generated files); the map carries a9's recommended options until then
- [ ] T016 BLOCKED (engineering): engineering's MG-1099 map supplies its own file count to confirm the < 40 total (research quotes the packet figure until then)

## Dependencies

T001 → T002 → T003 → US1 (T004-T006) → US2 (T007-T009) → US3 (T010-T011) → US4 (T012) → T013 → T014. T015/T016 wait on
others and block nothing else here.

## Parallel opportunities

T004 and T005 work on the same list but different columns (can run in one pass). T009-T012 write sections of one file
(serial).

## Implementation strategy

MVP = US1 (inventory). US2 and US3 complete the plan; US4 is a note.

## Phase 8: Convergence

- [X] T017 Set target `none` and action `retire-after-X06` for every research-owned `.py` row in `docs/lab/research-review-audit/rp-189/inventory.tsv` (52 rows with a topic target), and update the counts in `merge-map.md` per spec Edge Cases ("never a topic") (contradicts)
