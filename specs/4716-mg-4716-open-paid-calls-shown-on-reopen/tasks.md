# Tasks: Open paid Claude API calls are shown when the studio reopens (MG-4716)

**Input**: `specs/4716-mg-4716-open-paid-calls-shown-on-reopen/` (spec.md, plan.md, research.md, data-model.md,
contracts/reopen-notice-and-journals.md, quickstart.md)

**Tests**: requested (test-first, planted records, mock provider only, offscreen studio).

## Phase 1: Setup

- [ ] T001 Bind MG-4716 to this folder with `mg_ledger bind` (lead or the implementing agent; not done at spec time) and merge current main into the group branch; check MG-4666 / MG-4667 branches for the same files (ai_connection.cpp, mainwindow.cpp) and note any divergence

## Phase 2: Foundational

- [ ] T002 Add `worstMicros` ("from worst_micros, 0 when missing") and `mock` to `OpenCall` in include/midigenesis/ai/api_verb_route.h:80-87 and fill them in `openCalls`, src/ai/api_verb_route.cpp:117-138
- [ ] T003 Add `openCallsOf(folder, projectId)` returning the calls of one project and the count of unreadable lines (contract) in src/ai/api_verb_route.cpp and its header
- [ ] T004 Move the claude-api folder rule (src/gui/ai_connection.cpp:1241-1242) into one function `verbApiFolder()` used by the route and the notice

## Phase 3: User Story 1 - An unanswered paid request is shown when the song reopens (P1) MVP

- [ ] T005 [P] [US1] Test first in tests/ai/budget/api_verb_route_check.cpp: `openCallsOf` with open lines for two projects, a closed pair, a torn last line and a missing folder (no folder created)
- [ ] T006 [US1] Test first in tests/gui/test_api_verb_route.cpp (offscreen): plant `claude-api/projects/<key>/calls.jsonl` with one open line for the song's project and one for another project; open the song in the studio; expect one message box with the contract text naming only the song's call; scripted provider 0 requests; SHA-256 of calls.jsonl and of every journal unchanged; a second opening shows the box again; a read-only opening shows it and writes nothing
- [ ] T007 [US1] Show the notice in the studio's song-open path after the song is open (src/gui/mainwindow.cpp, at the point after src/gui/document.cpp:1625-1634 has run), using `openCallsOf(verbApiFolder(), songId)`, at most 20 lines then "and N more"; text exactly as contracts/reopen-notice-and-journals.md (owner wording OD-2)
- [ ] T008 [US1] Expose the open-call count through a getter for MG-4666's status indicator (no dependency on MG-4666)

## Phase 4: User Story 2 - Records of different routes are never read as one set (P2)

- [ ] T009 [P] [US2] Test first: a studio CLI test with an API record placed in provider/claude-cli/calls.jsonl; `studio proof-d record` fails `gen.arms_mixed` naming both arms; a one-arm file gives today's output
- [ ] T010 [US2] Call `checkArmsNotPooled(calls)` in src/cli/studio/studio_proof_d.cpp right after the read at :80 and before the schema check at :110
- [ ] T011 [US2] Re-run the reader search of research.md R2 at the merge revision; update the table

## Phase 5: User Story 3 - Each project has its own budget journal; the old one is kept (P2)

- [ ] T012 [P] [US3] Test first in tests/ai/budget/api_verb_route_check.cpp: planted shared journal with one settled and one held reservation; a mock send for project A books in `projects/<A>/budget-journal.jsonl`; shared file hash unchanged; two projects each hold only their own reservation; a request that only the held shared amount pushes over the cap is refused before the open line with 0 provider requests; a late close of a shared-journal call settles it in the shared journal
- [ ] T013 [US3] In src/ai/api_verb_route.cpp `send` (:326-340): book in `projectDir(projectId) / "budget-journal.jsonl"`; under `claude-api/limit.lock`, sum settled + held + reserved of the shared journal and every other project journal and pass `cap - others` (clamped at 0) as `potCapMicros`; write `journal: "project"` on the open line (data-model.md)
- [ ] T014 [US3] Settle a call in the journal named by its open line (absent = shared) in the close path (:471 area)

## Phase 6: Polish and cross-cutting

- [ ] T015 Review every item of checklists/requirements.md and checklists/money.md against spec, plan and contract; tick only items met, fix the rest; report 100% ticked before /speckit-analyze is re-run
- [ ] T016 Tell the lead the MG-4303 finding (earlier-sends list omits API route calls, src/workspace/private_present.cpp:155-180) and the open owner decisions OD-1, OD-2
- [ ] T017 Targeted tests (cycle-time rule 2) through the build and test tokens, per quickstart.md, plus the studio and CLI suites (src/gui and src/cli changed) and `ctest --preset agent-ninja-product` (tests/ changed)
- [ ] T018 Write converge.md (/speckit-converge) and commit

## Dependencies

- T001 → T002-T004 → US1 (T005-T008); US2 (T009-T011) needs only T001; US3 (T012-T014) needs T002
- T015-T018 last

## Parallel examples

- After Phase 2: T005, T009 and T012 (different test files) together.

## Implementation strategy

MVP = US1 (the person sees possible charges). US3 next (money records per project, limit unchanged), US2 last.
