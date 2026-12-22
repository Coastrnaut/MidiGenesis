# Tasks: MG-2969 Prompt key kept, conflicts flagged and announced on generate

**Input**: Design documents from `specs/2969-mg-2969-additions-mg-064-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/generate-conflict-lines.md

**Tests**: requested by the spec (SC-001..SC-004, named CLI tests).

## Phase 1: Setup

- [X] T001 Confirm the residual: no existing test asserts promptKey/promptTempo storage or a CLI conflict line (git grep promptKey tests/; git grep "conflict:" tests/cli) and record the result in specs/2969-mg-2969-additions-mg-064-eng/research.md R4

## Phase 2: Foundational

- [ ] T002 In src/cli/main.cpp cmdGenerate, compile the prompt once for conflicts (`ai::compilePrompt(prompt)`, Current grammars) and build the list of `conflict: <text>` lines in compiler order

## Phase 3: User Story 1 - conflicting prompt flagged (P1)

**Goal**: one `conflict:` line per conflict after the preset line, before `wrote`; none without a conflict.
**Independent Test**: `cli.mg2969_prompt_key_conflicts`.

- [ ] T003 [US1] Print the conflict lines right after the prompt preset block (also with --key/--tempo overrides) in src/cli/main.cpp
- [ ] T004 [P] [US1] Write tests/cli/prompt/mg2969_prompt_conflicts.cmake MODE=lines: two-key prompt prints `prompt key: D minor (stated "in D minor")` and `conflict: several keys requested; using the first (D minor)`; techno at 60 BPM prints the unusual-tempo conflict and keeps 60 BPM; two tempi print `conflict: several tempi stated; using the first (...)`; a one-key in-range prompt prints no `conflict:` line
- [ ] T005 [US1] Register cli.mg2969_prompt_key_conflicts in tests/cli/CMakeLists.txt (PASS_REGULAR_EXPRESSION on the script's OK line, TIMEOUT 300)

## Phase 4: User Story 2 - project records how the prompt was read (P1)

**Goal**: promptKey, promptTempo, promptConflicts equal the printed lines.
**Independent Test**: `cli.mg2969_prompt_project_metadata`.

- [ ] T006 [US2] Store `promptConflicts` (printed lines joined with "\n", no trailing line feed, only when at least one conflict) in the project metadata in src/cli/main.cpp
- [ ] T007 [US2] Add MODE=project to tests/cli/prompt/mg2969_prompt_conflicts.cmake: read the `.mgproj` JSON `metadata` object and compare promptKey, promptTempo ("andante" prompt) and promptConflicts with the printed lines; a conflict-free prompt stores no promptConflicts
- [ ] T008 [US2] Register cli.mg2969_prompt_project_metadata in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - reproducible prompted generation (P2)

**Goal**: MIDI byte identity.
**Independent Test**: part of `cli.mg2969_prompt_project_metadata`.

- [ ] T009 [US3] In MODE=project run the same prompted generate twice without and once with --project and compare the three MIDI SHA256 hashes and the announcement lines in tests/cli/prompt/mg2969_prompt_conflicts.cmake

## Phase 6: Polish

- [ ] T010 Planted fault: build with the conflict printing disabled and record that cli.mg2969_prompt_key_conflicts fails, in specs/2969-mg-2969-additions-mg-064-eng/evidence/planted-fault.md
- [ ] T011 Add rows for the two new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them, and add an honesty-reasons entry in tests/r6/end_user_paths/honesty-reasons.json if required
- [ ] T012 Build midigenesis and run `ctest -R "^cli\.(mg2969_|prompt_)|^core\.prompt_key$|^governance\.(interface_index|r6_test_honesty)$"`; record results in specs/2969-mg-2969-additions-mg-064-eng/evidence/tests.md

## Dependencies

T001 → T002 → T003/T006 → tests T004/T007/T009 → T005/T008 → T010 → T011 → T012. US1 and US2 share the T002 list; US3 depends on US2's script mode.

## Parallel examples

T004 (test script) can be written while T003 is coded (different files).

## Implementation strategy

MVP = US1 (conflict lines). Then US2 storage and US3 byte identity in the same script.
