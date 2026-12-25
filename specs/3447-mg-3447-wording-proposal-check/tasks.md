# Tasks: Check of research wording proposals

**Input**: Design documents from `specs/3447-mg-3447-wording-proposal-check/`
**Prerequisites**: MG-3444 task T001 (subcommand and shared header); plan.md, spec.md, research.md, contracts/proposals-part.md, quickstart.md
**Tests**: planted cases first (constitution Principle V).

## Phase 1: User Story 1 - A proposal is checked before it is applied (P1)

**Goal**: old texts of a named review file are looked up. **Independent Test**: `governance.research_records_selftest`.

- [X] T001 [US1] In the self-test of `tools/repo_check/checks/research_proposals.cpp`, plant a claim record, an argument node and review files, and compare the full message of each case: old text found in a claim record (with a quote character and a line break in the text) and in an argument node passes; old text absent fails; absent with the new text present fails with the added words; old text found twice gives the note; an entry that only adds text passes and is counted; the target comes from `argument-nodes/C01.md Warrant`, from `lit/C01.json gaps`, from `reasons[C01-R1].argument_note` and, for `gaps`, from the review file's name; a named file without proposals gives exit 2.
- [X] T002 [US1] Implement finding of proposals, choice of the target file and the text lookup in `tools/repo_check/checks/research_proposals.cpp` (plan design 1-3); add the part and `--proposal` to `tools/repo_check/checks/research_records.cpp`.

## Phase 2: User Story 2 - Malformed proposals do not enter the repository (P2)

**Goal**: the form check runs on each gate. **Independent Test**: `governance.research_proposals`.

- [X] T003 [US2] Plant one bad entry per form rule (no place, empty new text, empty old text, same old and new text, place and file name without a claim id, target file that does not exist) and a review file that is not JSON (exit 2); implement the form check over all `review*.json` files in name order in `tools/repo_check/checks/research_proposals.cpp`.

## Phase 3: Registration and evidence

- [X] T004 Register `governance.research_proposals` in `tests/repo_check/batches/research-records.cmake` and add its rows in `tests/repo_check/parity/research-records.json`, `tests/governance/dispositions.json` and `tests/test-audit.tsv`.
- [ ] T005 Run quickstart.md steps 1-3 and `^(governance|docs)\.` in the slot; check with `git status` that no research file changed. (run deferred to the final test run.)

## Phase 4: Fixes of the second reading (2026-12-12)

- [X] T006 [US2] In `tools/repo_check/checks/research_proposals.cpp`, refuse unknown fields of a proposal, an unlisted folder and review files without any proposal (FR-001, FR-002, FR-004); plant `repalce`, `wiht`, an addition without a place and two review files without a proposal. (Written and compiled, not run.)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T005. MVP: T001 and T002.

## Phase 5: Convergence

- [ ] T007 Record one run of the form check on a research/paper checkout (command, revision, result), or a CI step that runs it, per FR-004 and SC-001 (partial)

## Gate 4c review (2026-12-25)

- T005 and T007 open: governance.research_proposals is not registered in this tree (no match under tests/ or cmake/) and no governance.research_* test is in gate 4c test-product.log, so neither the quickstart run nor a recorded form-check run is shown.
