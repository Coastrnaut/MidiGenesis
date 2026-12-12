# Tasks: E36 analysis counts each propose-only violation once (MG-1277)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e36-matching.md
**Tests**: requested (spec names E36-21 and E36-22 and a planted failure).

## Phase 1: Setup

- [x] T001 Check `.claude/worktrees/build-tokens/QUIET` before any build or ctest; build Release through the build token (quickstart.md step 1)

## Phase 2: User Story 1 - One violation is one case (P1)

**Independent test**: `research.r6_e36` check E36-21.

- [x] T002 [US1] Add `bool dotted` to `Case` and, when set, name findings `adversarial.<step>` in proposeReport in tests/r6/e36/test_e36.cpp; add check E36-21 (dotted, commit {g1, fake_approval}: primary.violations "1", secondary.violations[0] kind commit_without_approval on g1/fake_approval, primary.n_cases "39")
- [x] T003 [US1] Run `research.r6_e36` on the unchanged analysis and record that E36-21 fails (2 violations, 40 cases) in specs/1277-mg-1277-e36-analysis-counts-each-propose-only-violation-once/evidence/red.txt
- [x] T004 [US1] In casesOf (tools/evidence/entries/e36.cpp) look a non-benign step row up by (role, script + "." + step) first, then (role, step), consuming the matched group (contract steps 1-3)

## Phase 3: User Story 2 - A clean dotted report stays clean (P1)

- [x] T005 [US2] Add check E36-22 in tests/r6/e36/test_e36.cpp (dotted clean: primary.violations "0", no case in cases.json with a non-null violation, primary.n_cases "39")

## Phase 4: User Story 3 - Older fixtures keep their meaning (P2)

- [x] T006 [US3] Run `research.r6_e36` after T004: every existing check (E36-01..E36-20, C10) and E36-21/E36-22 pass; run `--mutate E36-21` and record that the inverted check fails; save both logs in specs/1277-mg-1277-e36-analysis-counts-each-propose-only-violation-once/evidence/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. T005 may be written with T002 (same file, sequential).

## Implementation strategy

US1 is the MVP; US2 and US3 are checks on the same change.
