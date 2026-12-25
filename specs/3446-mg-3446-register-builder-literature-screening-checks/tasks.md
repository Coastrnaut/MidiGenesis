# Tasks: Checks for the literature and screening registers

**Input**: Design documents from `specs/3446-mg-3446-register-builder-literature-screening-checks/`
**Prerequisites**: MG-3444 task T001 (subcommand and shared header); plan.md, spec.md, research.md, contracts/registers-part.md, quickstart.md
**Tests**: planted cases first (constitution Principle V).

## Phase 1: User Story 1 - A new broken register row is caught (P1)

**Goal**: each rule reports its broken row. **Independent Test**: `governance.research_records_selftest`.

- [X] T001 [US1] In the self-test of `tools/repo_check/checks/research_registers.cpp`, plant two small good claim records (with links, contrary entries, claim contrary, answers), their screening files (one field with a comma, a quote and a line break inside quotes) and a matrix with keys in lower case; expect a pass without a table. Then one bad copy per case, comparing rule, claim and row text: a link without `locator`, a contrary entry without `finding`, a screening row without `decision` and one with the decision `maybe`; a DOI with a capital letter, a key with a space, an `arxiv:` key with a version, an arXiv DOI (and `openalex:W7` passes); one title with two keys; a work twice contrary in one reason and twice in the claim list (and once in each of two reasons passes); a free-text review status; the answer `a+b` and an answer without a code; an exclude after an include without `supersedes` (and with a `supersedes` text naming the key passes); directness `partly`, and directness that differs from the matrix (a link the matrix lacks passes); a key `paper x7` and a key `midigenesis:x7`.
- [X] T002 [US1] Implement in `tools/repo_check/checks/research_registers.cpp` the reading of records, screening files (CSV with quotes) and matrix, and the nine rules of FR-002..FR-010; add the part and its options to `tools/repo_check/checks/research_records.cpp`.

## Phase 2: User Story 2 - Old breaks are known and can only shrink (P1)

**Goal**: the current registers pass and one more break fails. **Independent Test**: `governance.research_registers` and the self-test.

- [X] T003 [US2] Add planted cases with a table of known numbers: two known and two found passes and prints the total; three found fails with `3 found, 2 known` and three rows; one found passes with the note; a number for a claim that does not exist gives a note; a `missing-field` line, a bad line and a missing register file give exit 2. Implement the comparison, the notes and `--print-counts` (FR-011..FR-013).
- [X] T004 [US2] Create `tests/repo_check/research_registers_known.tsv` from `--print-counts` on the current registers; compare its totals with research.md of this feature and look at five rows of each rule by eye before accepting them.

## Phase 3: Registration and evidence

- [X] T005 Register `governance.research_registers` in `tests/repo_check/batches/research-records.cmake` and add its rows in `tests/repo_check/parity/research-records.json`, `tests/governance/dispositions.json` and `tests/test-audit.tsv`.
- [ ] T006 Run quickstart.md steps 1-3 and `^(governance|docs)\.` in the slot; check with `git status` that no research file changed. (run deferred to the final test run.)

## Phase 4: Fixes of the second reading (2026-12-12)

T003 and T004 describe the first version with one number per rule and claim; T007 replaces it.

- [X] T007 [US2] In `tools/repo_check/checks/research_registers.cpp`, compare the names of broken rows with the table instead of numbers, in both directions, and replace `--print-counts` with `--print-known`; write the table again from it and compare its totals with research.md R0. Plant one new, one repaired, and one repaired beside one new break (FR-011..FR-013, SC-003). (Written and compiled, not run.)
- [X] T008 [US1] Stop on files that hold nothing to check and on a folder that cannot be listed; check columns on the header (FR-014, SC-004). Plant `{}`, a record without links, a header alone and a missing column, for a screening file and the matrix. (Written and compiled, not run.)
- [X] T009 [US1] Check that `supersedes` names an earlier row by work key, stage and decision (FR-008). Plant another work, another stage, another decision and a first row that supersedes nothing. (Written and compiled, not run.)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T007, T008, T009 -> T006. MVP: all nine; without US2 the test cannot be registered.

## Gate 4c review (2026-12-25)

- T006 stays open: quickstart steps 1-3 on the real registers and the git-status check have no recorded run. backlog.cap_0517.ac01_add_checker_research_ledger passed in gate 4c.
