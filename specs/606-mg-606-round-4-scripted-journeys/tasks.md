# Tasks: MG-606 Round 4 scripted journeys

**Input**: Design documents from `specs/606-mg-606-round-4-scripted-journeys/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/round4-journeys.md, quickstart.md

Tests are part of the feature (the journeys are the tests); test-first: the red phase is recorded before journeys exist.

## Phase 1: Setup

- [X] T001 Record the red phase in .autonomy/evidence/MG-606/red-phase.log: the harness refuses `--journeys r4_start_offline` as unknown (exit 2) and `scripts/round4_journeys_report.py` does not exist yet / the record is missing

## Phase 2: Foundational (harness)

- [X] T002 Add `keepCredentials` (default false) to `Journey` and a keeping mode to the counting credential store (counts reads and writes, stores when keeping) in tests/tools/task_harness/harness.h and tests/tools/task_harness/harness.cpp
- [X] T003 Treat a modal dialog already handled in the current run as known when it returns to the front (no error, no count) in tests/tools/task_harness/harness.cpp `pollModal`
- [X] T004 Declare `registerRound4Journeys` in tests/tools/task_harness/harness.h, call it from tests/tools/task_harness/main.cpp, add tests/tools/task_harness/journeys_round4.cpp to the `task_success_harness` sources in tests/usability.cmake (with `tests/support` include for the loopback mock server)

## Phase 3: User Story 1 - Start screen (P1)

**Independent test**: `--journeys r4_start_offline --runs 1 --counts-only` completes; acceptance `nothing_contacted` met.

- [X] T005 [US1] Implement `r4_start_offline` (Legacy launch, a counted launch step using the shell's launch rule, Compose offline click, oracles: composing state, offline mode, announcement, focus in the description, 0 loopback connections / 0 model-list calls / 0 chains) in tests/tools/task_harness/journeys_round4.cpp

## Phase 4: User Story 2 - Connections (P1)

**Independent test**: each journey completes in a counts-only run with its acceptance met.

- [X] T006 [US2] Per-run mock context (MOCK model list port, MOCK loopback servers on random ports, chain observer) reset in each run's setup and kept alive until the next run in tests/tools/task_harness/journeys_round4.cpp
- [X] T007 [US2] Implement `r4_claude_connect` (File > Start screen..., Compose with AI, Connect Claude dialog: click key field, type the fake key, click Connect; oracles: Connected, newest MOCK Opus, key only in the run store and not in settings, consent recorded, model list asked once) in tests/tools/task_harness/journeys_round4.cpp
- [X] T008 [US2] Implement `r4_local_detect` (local model offer, Use local model; oracles: local target not remote, derived context 66048, only the MOCK port contacted with one GET, Claude never asked) in tests/tools/task_harness/journeys_round4.cpp
- [X] T009 [US2] Implement `r4_fallback` (failing MOCK model list; oracles: Fallback mode, exactly one announcement `connection_failed` shown in words, focus on Compose offline, Continue offline reaches Offline, model list asked once, nothing stored) in tests/tools/task_harness/journeys_round4.cpp

## Phase 5: User Story 3 - AI song and tool loop (P1)

**Independent test**: each journey completes in a counts-only run; main unchanged before approval.

- [X] T010 [US3] Untimed connection helper (start-screen flow with mocks, as in T007/T008) for the song journeys in tests/tools/task_harness/journeys_round4.cpp
- [X] T011 [US3] Implement `r4_ai_song` (local MOCK without tool use: type a brief, Ask AI for a plan, Approve plan and generate, wait for Approve step, approve one staged change in the Session tab; oracles: plan request only to the MOCK port, mock provenance, main unchanged until approval, one new committed version after) in tests/tools/task_harness/journeys_round4.cpp
- [X] T012 [US3] Implement `r4_tool_loop` (scripted tool-capable MOCK Claude adapter at the factory seam: plan, then per role one tool call then an end turn; oracles: tools switch checked by default with cost note, at least one request offered tools, at least one follow-up request carried tool results, run log says "tool loop offered" and "protocol test", proposals staged and main unchanged) in tests/tools/task_harness/journeys_round4.cpp

## Phase 6: User Story 4 - Navigation (P2)

- [X] T013 [P] [US4] Implement `r4_tabs` (Ctrl+Tab to Panels, open a panel from the tree by keyboard, Ctrl+Tab back; oracles: song, revision, transport unchanged; panel opened with its help header) in tests/tools/task_harness/journeys_round4.cpp
- [X] T014 [P] [US4] Implement `r4_review` (Ctrl+4 Review default section, Ctrl+5 History, Ctrl+4 back to Approvals; oracles: sections reached, song and revision unchanged) in tests/tools/task_harness/journeys_round4.cpp

## Phase 7: Record, summary and polish

- [X] T015 Extend the smoke REQUIRE list with the eight r4 ids and add CTest `usability.round4_journeys_record` (`--record --require ... --require-acceptance ...`) in tests/usability.cmake
- [X] T016 Write scripts/round4_journeys_report.py (render/check/self-test per contracts/round4-journeys.md) and tests registration `docs.round4_scripted_journeys` and `docs.round4_scripted_journeys_negative` in tests/CMakeLists.txt (beside docs.panel_reference; self-test is the script's --self-test)
- [X] T017 Build Release, run the timed Release record (3 runs) into .autonomy/evidence/MG-606/round4-journeys.json with the source revision, render docs/round4/scripted-journeys.md
- [X] T018 Run the targeted CTest set, related suites (usability, journey, shell, composer, gui AI connection) and `^(governance|docs)\.`; core-release build; save logs in .autonomy/evidence/MG-606/

## Dependencies

T001 -> T002..T004 -> US1..US4 (independent of each other) -> T015..T018.

## Implementation strategy

MVP: US1 with the foundational harness changes; then US2, US3 (needs the T010 helper), US4; record last.

## Phase 8: Convergence

- [X] T019 Run the core-release build and core tests, the related Release suites and `^(governance|docs)\.` after merging main; save the logs in .autonomy/evidence/MG-606/ per T018 (partial)
- [X] T020 Print yes/no instead of a bare number in the r4_ai_song acceptance evidence in tests/tools/task_harness/journeys_round4.cpp per FR-002 / US3 AC1 (partial)
