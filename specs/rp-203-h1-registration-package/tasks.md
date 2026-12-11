# Tasks: RP-203 H1 registration package (draft only)

**Input**: specs/rp-203-h1-registration-package/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Deliverables**: `package-frontsheet.md` (F), `registration-notes.md` (N) in this spec folder
**Tests**: none as code; quickstart.md checks

## Phase 1: Setup

- [X] T001 Create F with header (date, outcome-blind statement, sources with commits, "0 registration and 0 USD under RP-203", verdict key) in specs/rp-203-h1-registration-package/package-frontsheet.md

## Phase 2: Foundational

- [X] T002 Extract registration v3 (0f22c0c34), b141 (57c7d1783) and b136 (6ea69dd64) to the scratchpad with `git show`; read the research ledger states of RP-190, RP-196..RP-202 and MG-1096's evidence on origin/round8/integ, read-only

## Phase 3: User Story 1 - front sheet (P1)

**Independent test**: quickstart steps 2, 4, 5

- [X] T003 [US1] Write the H1 citation line (exact §23a log-line form, hash slot "<AT LOCK>", BLOCKED) in F
- [X] T004 [US1] Write the predecessor table (B1, B2, F0 exit, MG-1096, ST, RP-196, RP-190, RP-197..RP-202): state, source, record that will hold the PASS, actor, in F
- [X] T005 [US1] Write the L2/L3/L6 verbatim check against v3 (RP-190 SC-004 rule) with difference count, and the owner-line count (1 authority line blank, 0 other blanks) in F

## Phase 4: User Story 2 - gap closure (P1)

**Independent test**: quickstart step 3

- [X] T006 [US2] Write the b141 §14 closure table (items 1-5 and each "not placed" item) with status and v3 / v6.6 cite in F

## Phase 5: User Story 3 - registration notes (P2)

- [X] T007 [US3] Write N: v3 lines that repeat RP-190 DN-1..DN-5 values, plus any other needed v3 change found in T005-T006, each with change, reason and what it waits on, in specs/rp-203-h1-registration-package/registration-notes.md

## Phase 6: Polish

- [X] T008 Write the verdict summary at the top of F and run quickstart steps 1-6
- [ ] T009 BLOCKED (RP-190 lock + non-writer review + RP-196..RP-202 + MG-1096): assemble the final package text (next registration version with N applied) and cite the H1 sha256
- [ ] T010 BLOCKED (owner, CR-31): owner authority line for registration, dated 400 cap, keys and publication
- [ ] T011 BLOCKED (research lead): commit F and N

## Dependencies

T001-T002 first; T003-T006 in order (one file); T007 after T005-T006; T008 last; T009-T011 wait on others.

## Implementation strategy

MVP = US1 (front sheet); then US2, US3.

## Phase 7: Convergence

- [ ] T012 BLOCKED (next committed registration version after the non-writer review): re-run front sheet §3 (literals, RN-3) and §4 (gap closure incl. glossary, RN-4) on that version's blob and update the verdicts per FR-003 / FR-006 (partial)
