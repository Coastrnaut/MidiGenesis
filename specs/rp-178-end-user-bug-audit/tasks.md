# Tasks: End-user bug and usability audit (RP-178)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/finding-format.md, quickstart.md
B = `docs/lab/eng-support/bug-audit/`. Tests: none requested (doc-only); format checks in T020.

## Phase 1: Setup

- [X] T001 Copy the Release programs to out/rp178/bin/ and confirm they start with Qt on PATH (quickstart step 1)
- [X] T002 Write the common auditor brief in B/BRIEF.md (environment, rules, finding format from contracts/finding-format.md, dedup sources from research.md)

## Phase 2: Foundational

- [X] T003 Record build commit 04c1082c and the current origin/main commit in B/BRIEF.md header

## Phase 3: User Story 1 - find end-user bugs (P1)

Independent test: every finding in an area file has the 8 fields and a run or trace reproduction.

- [X] T004 [P] [US1] Area 1 audit (first run, start screen, provider setup, consent, offline fallback) in B/area-1-first-run.md
- [X] T005 [P] [US1] Area 2 audit (workspace editing, locks, undo/redo, save/reopen, archive, crash recovery) in B/area-2-workspace.md
- [X] T006 [P] [US1] Area 3 audit (MIDI import/export, render, file formats) in B/area-3-midi-render.md
- [X] T007 [P] [US1] Area 4 audit (MGL parse, compile, lint, diagnostics, guide) in B/area-4-mgl.md
- [X] T008 [P] [US1] Area 5 audit (orchestration, roles, budget, cancellation, errors; mock providers only) in B/area-5-orchestration.md
- [X] T009 [P] [US1] Area 6 audit (studio CLI, workspace CLI, MCP servers: help, exit codes, errors; include lead "studio --help opens a window") in B/area-6-cli-mcp.md
- [X] T010 [P] [US1] Area 8 audit (user docs and in-app help versus behaviour) in B/area-8-docs.md
- [X] T011 [US1] Lead re-runs every [blocker]/[major] reproduction and records confirmed/downgraded/withdrawn with reason in B/verification.md (FR-006)
- [X] T012 [US1] Lead dedups all findings against docs/lab/engineering/rounds/round6/round6-plan.md, docs/lab/engineering/rounds/round7/backlog.md and the four chores; merges cross-area duplicates in B/verification.md (FR-005)

## Phase 4: User Story 2 - coverage map (P1)

Independent test: every flow row has a coverage value; every `none` row has a proposed test.

- [X] T013 [P] [US2] Area 7 coverage map across all flows (tests named by CTest/test-case name) in B/area-7-coverage.md
- [X] T014 [US2] Lead adds flows listed in areas 1-6 and 8 that area 7 missed, in B/verification.md coverage addendum

## Phase 5: User Story 3 - handoff (P2)

Independent test: every verified, non-duplicate finding appears in the handoff table with a placement.

- [X] T015 [US3] Send verified findings to the engineering session grouped by placement (chore now / new Round 6 id / Round 7 backlog) with evidence, fix and acceptance test
- [ ] T016 [US3] Record the send date and engineering's reply per finding in B/summary.md handoff table

## Phase 6: Polish & close

- [X] T017 Write B/summary.md (counts by severity x area, coverage totals, leads, handoff) (FR-008)
- [X] T018 Write specs/rp-178-end-user-bug-audit/status.md
- [X] T019 Mark RP-178 done in docs/lab/paper/ledger.json
- [X] T020 Run quickstart checks 2-7 (finding-field check, verification, coverage, scope diff, checklists) and the quality gate scan
- [X] T021 Commit with explicit paths and push research/paper

## Dependencies

T001-T003 → T004-T010, T013 (parallel) → T011, T012, T014 → T015 → T016, T017 → T018-T021.

## Parallel execution

T004-T010 and T013: eight agents at once, each writing only its own area file (FR-011).

## Strategy

MVP = US1 (verified findings). US2 runs alongside; US3 follows verification.

## Phase 7: Convergence

- [X] T022 Correct the program build label in the 8 area file headers (programs report source 46d75dd-dirty; 04c1082c was main at build time) per SC-001 (partial)
