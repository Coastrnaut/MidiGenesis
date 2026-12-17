# Tasks: Song factory twists (MG-3667)

**Input**: spec.md, plan.md, data-model.md, contracts/cli.md
**Tests**: requested (core.factory_twists, cli.factory_twists)

## Phase 1: Setup

- [X] T001 Add `Variant`, `VariantRule` and the `variants`/`assign` fields to `PromptSheet`, and declare `chooseVariant`, in include/midigenesis/orchestration/factory_prompt.h

## Phase 2: Foundational

- [X] T002 Write `variants` and `assign` in sheetToJson only when variants exist, and read them in sheetFromJson, in src/orchestration/factory_prompt.cpp

## Phase 3: User Story 1 - mod rule (P1)

- [X] T003 [US1] Implement chooseVariant (mod: `map[number % divisor]`; number 0 refused with factory.sheet_variant) and fill `<<TWIST>>` in assemblePrompt in src/orchestration/factory_prompt.cpp
- [X] T004 [US1] Add manifest `variant` {id, sha256, rule "mod D"|"seeded"} before the manifest hash in src/orchestration/factory_prompt.cpp
- [X] T005 [US1] Write tests/core/test_factory_twists.cpp (core.factory_twists): 8 briefs numbered 1-8, mod-4 map [none, a, b, c], 6 twists + 2 none, byte-stable, golden hashes; built-in sheets unchanged; register in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - seeded rule (P2)

- [X] T006 [US2] Implement the seeded draw (splitmix64 seeded with brief.seed ^ first 16 hex of the sheet hash; below(count + none_weight)) and its determinism and spread cases in src/orchestration/factory_prompt.cpp and tests/core/test_factory_twists.cpp

## Phase 5: User Story 3 - refusals (P1)

- [X] T007 [US3] Add the factory.sheet_variant rules (ids "1-32 of a-z 0-9 -", unique, not none; text "1-4000 bytes, no CR"; divisor 1-64; map length D; unknown map id; none_weight 0-64; TWIST exactly once in the template iff variants; never in system text) and factory.sheet_slot for `<<` in a variant text, to validateSheet, with one test case each

## Phase 6: CLI and polish

- [X] T008 Check that `factory prompt` passes a twisted sheet file through and prints and writes the manifest with `variant` (src/cli/factory_cli.cpp needs no change beyond MG-3654)
- [X] T009 Write tests/cli/factory_twists.cmake (cli.factory_twists) with a synthetic sheet file and pool; register in tests/cli/CMakeLists.txt
- [X] T010 Document twists in docs/cli/README.md
- [X] T011 Build; run core.factory_twists, cli.factory_twists, core.factory_prompt, cli.factory_prompt

## Dependencies

T001 → T002 → T003 → T004 → T005; T006 and T007 after T002; T008 → T009; T011 last.

## Phase 7: Convergence

- [X] T012 Refuse a carriage return in a variant text with factory.sheet_variant (not factory.sheet_schema) in src/orchestration/factory_prompt.cpp per FR-007 (contradicts)
- [X] T013 Add refusal cases for a CR in a variant text, an over-4000-byte text and none_weight outside 0-64 to tests/core/test_factory_twists.cpp per FR-001/FR-002 (partial)
