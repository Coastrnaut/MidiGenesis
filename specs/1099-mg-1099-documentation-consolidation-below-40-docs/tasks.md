# Tasks: MG-1099 Documentation consolidation below 40 docs (zero-deletion pilot)

**Input**: Design documents from `specs/1099-mg-1099-documentation-consolidation-below-40-docs/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/counting-rule.md, quickstart.md, count-record.md

**Scope note (PM steer 2026-12-10)**: this pilot runs specify, clarify, plan, checklist, tasks and analyze only. The
tasks below are the verification and hand-off work that an implement step would run on the design artifacts; none of
them deletes, moves, renames, retires or edits any file outside this feature folder. They stay unticked until the lead
or PM authorizes an implement step. Retirement waves are not tasks of this feature (see "Deferred" at the end).

**Tests**: no code is added, so there are no test tasks; verification is the quickstart procedure (SC-001..SC-006).

**Working folder rule (FR-010)**: every task that writes working files writes them to a temporary folder outside the
repository, never to the slot's `out/` or any other repository path. No task lists or reads `out/` or the holdout.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Confirm the recorded commit is present and unchanged: `git cat-file -e 597bcf91886d61584134c2e1132257e5e3b81704` and `git rev-parse origin/round8/integ` (note whether the base has moved; a moved base means a later count is a new record, never an edit of count record 1), recording the result in specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md section 7 only if it differs
- [ ] T002 Create a temporary working folder outside the repository and save the classify block of specs/1099-mg-1099-documentation-consolidation-below-40-docs/quickstart.md step 1 there as classify.sh

## Phase 2: Foundational

- [ ] T003 Run quickstart step 1 with `LC_ALL=C` against commit 597bcf91886d61584134c2e1132257e5e3b81704 into the temporary folder (git objects only, offline, no build), per specs/1099-mg-1099-documentation-consolidation-below-40-docs/contracts/counting-rule.md version 1

**Checkpoint**: the working list exists outside the repository; nothing in the repository changed (`git status --short` empty).

## Phase 3: User Story 1 - Honest documentation count (Priority: P1)

**Goal**: the headline, union and Q7 figures are reproduced exactly.

**Independent Test**: quickstart steps 2-3 give identical TSVs; step 4 gives 2,898 and 10,638.

- [ ] T004 [US1] Run quickstart step 2 and step 3; both diffs against specs/1099-mg-1099-documentation-consolidation-below-40-docs/disposition-list.tsv and spec-folders.tsv must be empty, and both sha256 values must equal count-record.md section 7 (ca5f7451... and 06433520...) (SC-001)
- [ ] T005 [P] [US1] Recompute the headline (owner rule, `in_count` 1 outside `specs/`) = 2,898, the union = 13,536, out of count = 545 by reason (507 test inputs, 4 CI/tool data, 8 registration-named test inputs, 26 tool config) and unknown = 0, and compare with specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md sections 1-2 (FR-002, FR-008)
- [ ] T006 [P] [US1] Recompute the Q7 prose measure = 1,012 (249 protected, 164 generated) and the spec-folder totals (1,143 folders: 931 pass, 152 rp, 57 pending, 3 blocked; 10,638 files) against count-record.md section 3 (FR-003)

**Checkpoint**: User Story 1 reproduced.

## Phase 4: User Story 2 - Per-path disposition list, applied to nothing (Priority: P1)

**Goal**: the list is complete, well-formed, protection-safe and applied to nothing.

**Independent Test**: quickstart step 4 checks all print the expected values and step 5 prints 0.

- [ ] T007 [US2] Run quickstart step 4 on specs/1099-mg-1099-documentation-consolidation-below-40-docs/disposition-list.tsv: 0 duplicate paths, 0 rows missing rule/disposition/owner, 0 R99 rows, 0 protected rows (R03-R09) not "keep untouched (protected)", 0 R16 rows proposed for retire or merge (SC-002, SC-003, FR-015)
- [ ] T008 [P] [US2] Check that every disposition value is one of the closed set "keep", "keep untouched (protected)", "merge into <target>", "retire", "generated", "out of count", "unknown" (data-model.md "Disposition row") and every owner value is one of "engineering", "research", "research (proposal, research to confirm)", "PM", "owner" in disposition-list.tsv and spec-folders.tsv (FR-004, FR-014)
- [ ] T009 [P] [US2] Check that every "merge into" row names exactly one target (MG-1100 first-song guide, composer guide, reference, engineering guide, research guide, or CLAUDE.md) and that each duplicate group in count-record.md section 4 names one canonical target (FR-011, SC-006)
- [ ] T010 [US2] Run quickstart step 5: 0 files changed between 597bcf91886d61584134c2e1132257e5e3b81704 and the branch head outside specs/1099-mg-1099-documentation-consolidation-below-40-docs/ (FR-006, SC-004)
- [ ] T011 [US2] Send the research-owned rows (owner "research (proposal, research to confirm)", 295 in count) to research through the PM for reconciliation with research's lab-consolidation-map.md, consolidation-map-addendum.md and doc-cut-decision-packet.md on research/paper; record research's answer as a new count record version, never by editing record 1 (FR-014)

**Checkpoint**: User Story 2 verified; the list remains a proposal.

## Phase 5: User Story 3 - Path to the cap (Priority: P2)

**Goal**: the projection and the owner decisions are stated with numbers.

**Independent Test**: P0 and P1 recompute from the list.

- [ ] T012 [US3] Recompute projection P0 = 2,898 - 349 retire - 39 merged + 4 new MG-1100 documents = about 2,514, and P1 = P0 - 1,350 non-prose "keep" rows = about 1,164, against count-record.md section 5 (FR-009, SC-005)
- [ ] T013 [US3] Hand count-record.md section 5 (five owner decisions: protected files in the count, the paper conflict, generated files, kept prose with readers, test READMEs) to the PM as a decision request for the owner; no decision is taken by this feature

## Phase 6: Polish and cross-cutting

- [ ] T014 Run the `^(governance|docs)\.` CTest subset through the test token from the slot root (only if a build tree exists) and record the result, with known unrelated failures named, in the hand-back
- [ ] T015 Confirm `grep -c "\- \[ \]" specs/1099-mg-1099-documentation-consolidation-below-40-docs/checklists/*.md` is 0 for every checklist
- [ ] T016 Remove the temporary working folder of T002 (it is outside the repository)

## Dependencies and execution order

- T001 -> T002 -> T003 -> US1 (T004, then T005/T006 in parallel) -> US2 (T007, T008/T009 in parallel, T010, T011) -> US3 (T012, T013) -> T014-T016.
- US2 and US3 read the same TSVs as US1 but do not need US1's result; they may run after T003 in any order.
- MVP: Phase 1-3 (the reproduced count).

## Parallel examples

- After T004: T005 and T006 (different figures, same files, read-only).
- After T007: T008 and T009.

## Deferred (not tasks of this feature; each needs X06, reader migration and the owner's per-path approval)

- Reader migration for the 1,491 R16 and 25 R17b rows (MG-1018/F02, MG-1053, MG-1086, MG-1087).
- Retirement waves for "retire" rows and folding of "merge" rows into the MG-1100 documents (MG-1100 writes the targets).
- Spec folder retirement: only after X06, the Q6 amendment, reader migration and signed waves.
- A permanent C++ count check (planted 40th file, unknown class fails, R8F43 exit / R8F44) under `tools/repo_check`.
