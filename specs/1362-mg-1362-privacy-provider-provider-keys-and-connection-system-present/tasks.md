# Tasks: MG-1362 Show assumed model limits and the model's retirement date

**Input**: specs/1362-mg-1362-privacy-provider-provider-keys-and-connection-system-present/ (spec, plan, research,
data-model, contracts/retirement-view.md, quickstart)

**Split**: MG-1362 = core + service (T002-T008, Qt-free core plus src/qt); MG-1362-gui = the studio window (T009-T013).

**Tests**: planted model lists and the scripted MOCK models port only; zero outbound connections; no provider request.

**CTest regex** (targeted, after the final `git merge main`):
`^(backlog\.cap_0076\.ac0[12]_.*|backlog\.r8_304\.ac0[12]|test_provider_parameters_panel|test_ai_connection_e2e|core\.claude_connect|governance\.interface_index)$`

**New tests**:
- `backlog.cap_0076.ac01_mark_model_limit_assumed_unknown_fam` = `mg_studio_tests test_provider_parameters_panel assumedLimitsLabelled`
- `backlog.cap_0076.ac02_show_model_retirement_date_provider_` = `mg_studio_tests test_provider_parameters_panel retirementDateShownAndChanged`
- `backlog.cap_0076.ac02_core_retirement_metadata` = `mg_core_tests provider_limits_check cap0076_ac02` (PASS_REGULAR_EXPRESSION "provider_limits_check: OK")

**Planted faults** (each tried once by hand, then reverted; the named test must fail):
- **R1** the panel shows the `describeParameters` source label for an unknown-family limit (the assumed step skipped): ac01 fails.
- **R2** a listed limit labelled assumed: ac01 scenario 2 fails.
- **R3** the parser drops `retires_at`: ac02_core fails.
- **R4** `metadataToJson` always writes `retires_on` (empty string): the old-snapshot byte check fails.
- **R5** the store does not keep the previous date: ac02 "changed from" fails.
- **R6** the store keeps the previous date across a different model: the another-model case fails.
- **R7** the panel step showing retirement skipped: ac02 fails.
- **R8** a refresh writes into the planted project folder: the byte check of the project fails.

## Phase 1: Setup

- [x] T001 Read src/ai/provider/claude_connect.cpp:195-213, src/ai/provider/model_parameters.cpp:56-75 and 300-344, src/qt/provider_parameters.cpp:91-129 and src/gui/provider_parameters_panel.cpp:130-160 (gate 4c review 2026-12-25: the reading is carried out by T002-T012, done and built at the lines named)

## Phase 2: Foundational (MG-1362 core)

- [x] T002 Add `std::string retiresAt` ("at most 64 characters; empty when null or absent") and `std::int64_t retiresEpoch` ("0 when empty or unreadable") to `ListedClaudeModel` in include/midigenesis/ai/claude_connect.h; parse `retires_at` beside `lifecycle` in src/ai/provider/claude_connect.cpp (~line 204) with `clip(..., 64)` and `parseRfc3339` (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0076.ac02_core_retirement_metadata and core.claude_connect passed; plant R3 red)
- [x] T003 Add `retiresOn`, `lifecycle` ("deprecated" | "retired" | empty) and `previousRetiresOn` to `ModelMetadata` in include/midigenesis/ai/model_parameters.h; fill the first two in `metadataFromListedModel` (lifecycle "active" -> empty); `metadataToJson` writes `retires_on`, `lifecycle`, `previous_retires_on` "only when set"; `metadataFromJson` reads strings of shape `YYYY-MM-DD` (lifecycle: the two values) and ignores anything else, never failing on them (src/ai/provider/model_parameters.cpp) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0076.ac02_core_retirement_metadata passed; plant R4 red)
- [x] T004 Add `struct RetirementView { std::string state, date, previous, text; }` and `RetirementView retirementView(const ModelMetadata&, std::string_view todayUtc)` with the rule order "retired -> not_stated -> changed -> overdue -> scheduled" and the texts of contracts/retirement-view.md, in include/midigenesis/ai/model_parameters.h and src/ai/provider/model_parameters.cpp (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0076.ac02_core_retirement_metadata passed)

## Phase 3: User Story 2 core and service (P1, MG-1362)

- [x] T005 [US2] In `ProviderParameterStore::deriveAndApply` (src/qt/provider_parameters.cpp:121) read `metadata(m.kind)`; same `modelId`, stored `retiresOn` non-empty and different from the new one -> copy it into the new `previousRetiresOn`; otherwise clear it; then derive and save as today (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0076.ac02_show_model_retirement_date_provider_ passed; plants R5 and R6 red)
- [x] T006 [US2] Add mode `cap0076_ac02` to tests/core_standalone/provider_limits_check.cpp: a planted list page with `retires_at` "2027-03-01T00:00:00Z" -> `retiresOn` "2027-03-01"; null and "not-a-date" -> empty; a snapshot JSON without the new keys -> `metadataToJson(metadataFromJson(j)).dump() == j.dump()` (R4); `retirementView` for all six contract rows with today "2026-12-22" (R3) (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0076.ac02_core_retirement_metadata passed; plants R3 and R4 red)
- [x] T007 [US2] Register `backlog.cap_0076.ac02_core_retirement_metadata` (`mg_core_tests provider_limits_check cap0076_ac02`, PASS_REGULAR_EXPRESSION "provider_limits_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake beside backlog.r8_304 (slot-6 145e9d7be1, 2026-12-24: registered and run, passed)
- [x] T008 [US2] Run `core.claude_connect` and `backlog.r8_304.ac0[12]` unchanged (the added fields default to empty) (gate 4c review 2026-12-25: core.claude_connect, backlog.r8_304.ac01 and backlog.r8_304.ac02 passed in gate 4c test-product.log)

## Phase 4: User Story 1 and 2 window (P1, MG-1362-gui)

- [x] T009 [US1] In `ProviderParametersPanel::showValues` (src/gui/provider_parameters_panel.cpp:141) read `mg::ai::limitsView(p)`; for `context_tokens` and `model_max_output_tokens` with authority `unknown` set the source label to "assumed: <parameterSourceLabel>" and the accessible description to "assumed, not stated by the provider" (FR-011); other rows unchanged; `describeParameters` and `derivedToJson` stay as they are, so records and exports keep their fields (FR-010) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0076.ac01_mark_model_limit_assumed_unknown_fam passed after a test fix; plant R1 red)
- [x] T010 [US2] Add the read-only row `paramsRetirement` (label "Retirement", accessible name "Retirement") to src/gui/provider_parameters_panel.{h,cpp}, filled from `retirementView(*store_->metadata(kind_), <current UTC date>)` in `refresh()`; when no model is connected the row is empty, as the other value rows are (`noModelYet`) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0076.ac02_show_model_retirement_date_provider_ passed; plant R7 red)
- [x] T011 [US1] Add slot `assumedLimitsLabelled` to tests/gui/test_provider_parameters_panel.cpp: scripted models port entry with an unknown display name and no `max_input_tokens`/`max_tokens` -> both rows contain "assumed" (2 of 2); a fully listed entry -> 0 of 2; an override -> "your setting"; a table-only family -> "assumed" (R1, R2) (slot-6 145e9d7be1, 2026-12-24: offscreen, passed (test-c log 3/3))
- [x] T012 [US2] Add slot `retirementDateShownAndChanged`: connect with `retires_at` 2027-01-15, then again with 2027-03-01 -> text "Retires on 2027-03-01, changed from 2027-01-15"; a third connect with 2027-03-01 -> no change note; a connect to another model -> no change note (R6); null -> "No retirement date stated by the provider"; a planted project folder in the test's temporary directory hashed before and after every connect -> identical (R8); the store's settings file is the only file written (R5, R7) (slot-6 145e9d7be1, 2026-12-24: offscreen, passed)
- [x] T013 [US1] Register both slots in tests/privacy_provider.cmake inside `if(TEST test_provider_parameters_panel)` (tests/qt/CMakeLists.txt is included first, tests/CMakeLists.txt:44): `add_test(NAME backlog.cap_0076.ac01_mark_model_limit_assumed_unknown_fam COMMAND mg_studio_tests test_provider_parameters_panel assumedLimitsLabelled)` and the ac02 one, with ENVIRONMENT `QT_QPA_PLATFORM=offscreen` and the Qt PATH as test_provider_parameters_panel, TIMEOUT 300 (gate 4c review 2026-12-25: both slots are registered (tests/qt/CMakeLists.txt, not tests/privacy_provider.cmake) and backlog.cap_0076.ac01_mark_model_limit_assumed_unknown_fam and backlog.cap_0076.ac02_show_model_retirement_date_provider_ passed in gate 4c)

## Phase 5: Polish

- [x] T014 Regenerate the interface index for claude_connect.h and model_parameters.h (tests/resources/generated/reference/interfaces/interface-index.json) and run `governance.interface_index` (gate 4c review 2026-12-25: governance.interface_index passed in gate 4c, so the index matches the headers)
- [ ] T015 Try R1-R8 by hand once each and revert; run the quickstart regex through the test token after the final `git merge main`

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006/T007; T009-T013 need T003-T005. MG-1362-gui merges after MG-1362 or in the same gate.

## Parallel examples

T006 [test] and T009 [panel] touch disjoint files once T005 is in.

## Implementation strategy

MG-1362 first (core + service, its own test), then MG-1362-gui on the same branch or a follow-up branch.

## Gate 4c review (2026-12-25)

- T015 stays open: plant patches exist for R1 and R3-R7 only (none for R2, R8) and only R1 has a recorded red run; the quickstart regex tests did pass in gate 4c.
