# Tasks: FS-B fullsong study inputs (MG-1133)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/fullsong-study-cli.md
**Tests**: requested (tests first; mock adapters only; MG-1127 golden must still match)

## Phase 1: Setup

- [ ] T001 Write planted briefs `prompt-only.json`, `a-minor-96.json`, `ladder-160x7.json`, `ladder-3x64.json`, `ladder-4tracks.json`, `escape.json` and a README with their sha256 in tests/fixtures/mg1133/
- [ ] T002 Register `fsb_inputs` QTest program and CTest names `fullsong.fsb_brief`, `fullsong.fsb_tool_turns`, `fullsong.fsb_form`, `fullsong.fsb_matched_prompts` (RUN_SERIAL, TIMEOUT 300, offscreen) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 Add `briefFile`, `briefSha256`, `briefId`, `seed`, `toolTurns` (1..32, default 8) to `FullsongOptions` with the all-or-none rule (exit 2) and `--tool-turns` refused without `--variant tool_use` (exit 2); drop `tool-turns` from the "needs gen-t" list of `genSettingsFrom` and feed the GEN `turnBound` from the same value; add `brief-file`, `brief-sha256`, `brief-id`, `seed` to the fullsong option row in tests/tools/real_validation.cpp

## Phase 3: User Story 1 - brief file and seed (P1)

- [ ] T004 [US1] Write slot `brief` (refusal table exit 4/2 with nothing written and spy 0; two briefs differ; same brief+seed twice equal; system text names key/tempo and the prompt; result records) in tests/qt/fs/fsb_inputs.cpp
- [ ] T005 [US1] Implement `loadStudyBrief` ("schema" must be `mg.fullsong.brief/1`; "prompt" required 1..4000 bytes; genre profile id that is also a preset; tempo 40..200; key `NOTE[:scale]`; form; roles 1..16 known names, no repeats; title 1..120 bytes; duration_seconds 2..1200 default 300; any other key exit 4) building the request from `referenceStudyRequest()` in tests/tools/real_validation.cpp
- [ ] T006 [US1] Use the brief request for the workflow (`o.request`), the harness reference and windows (run path and dry run), copy `brief.json` to `--out` before the store opens, in tests/tools/real_validation.cpp
- [ ] T007 [US1] Implement `studyWindowSystemText` (preset, key, tempo, meter, tracks, section, bars, ticks, `Brief: <prompt>`) and pass it to `WindowContextProvider` in study mode only, in tests/tools/real_validation.cpp
- [ ] T008 [US1] Record `brief` {id, sha256, brief_hash, path} and `seed` in result.json and the dry run in tests/tools/real_validation.cpp

## Phase 4: User Story 2 - tool-turn bound (P1)

- [ ] T009 [US2] Write slot `toolTurns` (window_loop with bound 2 sends 2 per attempt; dry run W(2) < W(4); refusals) in tests/qt/fs/fsb_inputs.cpp
- [ ] T010 [US2] Set `o.toolLoop.maxIterations` from `toolTurns` on every tool_use run, use it as the dry run's `iteration_bound`, record `tool_turns` in tests/tools/real_validation.cpp

## Phase 5: User Story 4 - matched prompts (P1)

- [ ] T011 [US4] Write slot `matchedPrompts` (P vs T first requests equal after removing tools and the T-only sentence; planted one-character change breaks it; aisong dry-run brief_hash equal; prompt bytes in every request) in tests/qt/fs/fsb_inputs.cpp
- [ ] T012 [US4] Add the two frozen sentences and the study branch of `fullsongSystemSuffix`; record `instruction_shared` and `instruction_tools_only` in tests/tools/real_validation.cpp

## Phase 6: User Story 3 - form (P2)

- [ ] T013 [US3] Write slot `form` (three ladder briefs offline: tracks, bars, sections, 0 notes outside a window) in tests/qt/fs/fsb_inputs.cpp
- [ ] T014 [US3] Record `form` {tracks, bars, sections, windows} and `final_turn_without_tools` false in tests/tools/real_validation.cpp

## Phase 7: Polish

- [ ] T015 Run `fullsong.fsb_`, `fullsong.fsa_` (golden), `^gen\.`, `test_real_validation`, `^(governance|docs)\.`, `^cli\.` through the test pool; fill quickstart Results in specs/1133-mg-1133-fullsong-study-inputs/quickstart.md
- [ ] T016 Update the fullsong usage comment at the top of tests/tools/real_validation.cpp

## Dependencies

T001-T003 before all stories; US1 before US4 (study mode); US2 and US3 independent after T003/T006.
Parallel: T004, T009, T011, T013 are slots in one file, written together; implementation tasks share real_validation.cpp (sequential).

## Strategy

MVP = US1 + US2; then US4, US3; commit after each phase.
