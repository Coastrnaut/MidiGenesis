# Tasks: Mock dispatch results emit payload and transport categories (MG-1281)

**Input**: spec.md, plan.md, data-model.md, contracts/dispatch-categories.md
**Tests**: required (ledger AC-1..AC-3); written first and run red before the code.

## Phase 1: Tests first

- [x] T001 [US1] [US2] [US3] Add mode `categories` to `tests/cli/studio/provider/studio_provider_check.cpp`: (a) mock `provider send` with a prompt carrying a marker: the four keys present, payload_categories = [system (the system text), user_text (the prompt)], declared [system, user_text], counters 0 with transport_source; (b) consent refusal and `--dry-run`: the keys present with payload_categories []; (c) planted request with an undeclared assistant turn and a declared-but-absent tool_results: payloadCategories / categoryReport report both; (d) offline send after the mock send in the same project: no consent scope, no attempt, provider_calls 0, counters 0, budget attempt count unchanged
- [x] T002 Register `core.r6_studio_mock_categories` in `tests/cli/studio/provider/provider.cmake`
- [x] T003 Planted failures inside the test instead of a separate red build: each of the four keys is removed from the real result and the presence check must reject it; the planted undeclared and absent categories must be reported (lead decision: the product change and the helpers it needs compile together)

## Phase 2: Product change

- [x] T004 [US2] Export `payloadCategories(const ai::StructuredRequest&)` and `categoryReport(Json& manifest)` in `src/cli/studio/studio_provider.h` and implement them in `src/cli/studio/studio_provider.cpp` per contracts/dispatch-categories.md step 4 ("Empty texts add no entry")
- [x] T005 [US1] In `src/cli/studio/studio_provider.cpp`: declared-categories parameter of `dispatchProvider` (default system, user_text); mock/replay manifests carry the keys from `baseManifest`; offline manifests carry the counters; a receive recorder around the provider at send sets payload_categories from the received request
- [x] T006 [US1] Declare system, user_text, assistant_text for the song flow in `src/cli/studio/studio_song.cpp`

## Phase 3: Verify

- [x] T007 Check QUIET; build; run `core.r6_studio_mock_categories`, `^core\.r6_studio_`, `cli.r6_studio_provider`, `research.r6_e14`, `research.r6_e15` through the test pool; save `evidence/green.txt`

## Dependencies

T001-T003 with T004-T006 in one build; T007 last. MVP: US1.
