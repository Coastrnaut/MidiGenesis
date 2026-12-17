# Tasks: Song factory rebuild and run decisions (MG-3672)

**Input**: spec.md, plan.md, data-model.md, contracts/cli.md
**Tests**: requested (core.factory_rebuild, cli.factory_rebuild)

## Phase 1: Setup

- [ ] T001 Declare RebuildInput, rebuildMidi, appendDecision, checkDecisions and kDecisionsFile in include/midigenesis/orchestration/factory_record.h

## Phase 2: Foundational

- [ ] T002 Generalise the MG-3659 chain reader to any event file and anchor in src/orchestration/factory_record.cpp (song log behaviour unchanged)

## Phase 3: User Story 1 - rebuild (P1)

- [ ] T003 [US1] Implement rebuildMidi in src/orchestration/factory_rebuild.cpp: builder = chart::kTimingRules, record preconditions, compileChart, atomic write only when changed, `rebuild` event {builder, chart_sha256, dialect, changed, warnings}
- [ ] T004 [US1] Write tests/core/test_factory_rebuild.cpp (core.factory_rebuild): stale MIDI rebuilt and record clean; unchanged rebuild; register in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - refusals (P1)

- [ ] T005 [US2] Add refusal cases (unknown builder, unrecorded MIDI change, broken chain, unreadable chart, empty reason) with byte-identical files to tests/core/test_factory_rebuild.cpp

## Phase 5: User Story 3 - decisions (P2)

- [ ] T006 [US3] Implement appendDecision and checkDecisions (anchor sha256("mg.factory.decisions/1"), kind decision, data {rule, value, ref?}, secrets refused) in src/orchestration/factory_record.cpp, with core cases

## Phase 6: CLI and polish

- [ ] T007 Add `factory rebuild` and `factory decision add|check|show` to src/cli/factory_cli.cpp
- [ ] T008 Write tests/cli/factory_rebuild.cmake (cli.factory_rebuild) and register it in tests/cli/CMakeLists.txt
- [ ] T009 Document rebuild and decisions in docs/cli/README.md
- [ ] T010 Build; run core.factory_rebuild, cli.factory_rebuild, core.factory_record, cli.factory_record

## Dependencies

T001 → T002 → T003 → T004/T005; T006 after T002; T007 → T008; T010 last.
