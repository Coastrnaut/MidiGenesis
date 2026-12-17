# Tasks: Song factory prompt sheet and assembly (MG-3654)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested (core.factory_prompt, cli.factory_prompt)

## Phase 1: Setup

- [ ] T001 Expose `spelledScaleOf(tonic, mode)` and `stepsPerBar(metre)` from include/midigenesis/orchestration/factory_brief.h and src/orchestration/factory_brief.cpp, with no change in behaviour

## Phase 2: Foundational

- [ ] T002 Declare PromptSheet ("id 1-64 chars [a-z0-9-]", "version ≥ 1", dialect funk|industrial, chart_version 1|2|3, placement system|user, system ≤ 24,000 bytes, template, format, example), AssembledPrompt and the API in include/midigenesis/orchestration/factory_prompt.h
- [ ] T003 Implement sheetToJson, sheetHash and sheetFromJson (`factory.sheet_schema` for a missing field, wrong type, CR or hash mismatch) and validateSheet (`factory.sheet_dialect`, `factory.sheet_slot`, `factory.sheet_too_long`) in src/orchestration/factory_prompt.cpp

## Phase 3: User Story 1 - Assemble one request (P1) MVP

**Independent test**: the golden hashes per built-in sheet for a fixed brief; determinism.

- [ ] T004 [US1] Write the six built-in sheets as product text (funk and industrial × chart 1, 2, 3; no copied text) with builtinSheets() and findSheet in src/orchestration/factory_prompt.cpp
- [ ] T005 [US1] Implement the generated parts: brief block (structured and imported briefs), lane table from chart::dialectInfo, scale, metre rule, tuning line in src/orchestration/factory_prompt.cpp
- [ ] T006 [US1] Implement assemblePrompt (slot fill, placement, refusals `factory.sheet_profile` and `factory.sheet_too_long` for empty or over-400,000-byte user text, manifest `mg.factory.prompt/1` with its sha256) in src/orchestration/factory_prompt.cpp
- [ ] T007 [US1] Write golden-hash, determinism, sheet-switch and Create-pin cases in tests/core/test_factory_prompt.cpp, registered as core.factory_prompt in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - Refusals (P1)

- [ ] T008 [US2] Add one planted sheet or brief per refusal code (dialect, slot missing and unknown, too long, schema, profile) to tests/core/test_factory_prompt.cpp

## Phase 5: User Story 3 - CLI (P2)

- [ ] T009 [US3] Add `factory sheets` and `factory prompt` (--sheet id@ver or file, --brief brief or pool with --number, --out-dir with the no-overwrite rule) to src/cli/factory_cli.cpp
- [ ] T010 [US3] Write tests/cli/factory_prompt.cmake (sheets lists 6, prompt writes 3 files whose hashes match the manifest, refuses a non-empty folder, sheet file input, a refusal code) and register cli.factory_prompt in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [ ] T011 Document `factory sheets` and `factory prompt` in docs/cli/README.md
- [ ] T012 Build and run core.factory_prompt and cli.factory_prompt plus the touched-area tests (core.factory_brief, cli.factory_pool)

## Dependencies

T001 → T002 → T003 → T004-T006 → T007/T008 → T009 → T010 → T012. T011 can be done at any time.
