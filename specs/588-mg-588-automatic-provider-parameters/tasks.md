# Tasks: MG-588 Automatic provider parameters

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/provider-parameters.md, quickstart.md
**Tests**: requested (constitution V). Red logs go in `.autonomy/evidence/MG-588/`.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-588/README.md` with the base revision.
- [X] T002 [P] Add the sources to `docs/research/sources.json` and `docs/research/source-register.md`:
  - S1032 (Claude models overview)
  - S1033 (Effort)
  - S1030 (also informs MG-588)
- [X] T003 [P] Write `docs/round4/research/mg-588-automatic-provider-parameters.md` and run `python -I scripts/research_check.py`.

## Phase 2: Foundational (core derivation)

- [X] T004 Write `include/midigenesis/ai/model_parameters.h` per the contract. Ranges come from data-model.md, for
  example "1..64,000" output and "0..10,000" requests.
- [X] T005 Write `tests/core_standalone/model_parameters_check.cpp` and register `core.model_parameters` in
  `tests/CMakeLists.txt`. Cover:
  - full metadata, table fallback (longest prefix and version boundary), unknown model, local with and without context
  - effort default, unsupported effort, and medium not offered
  - output cap rules
  - every override plus every invalid override code
  - JSON round trips and wrong types
  - budget limits and rows (9 rows, 8 editable)
- [X] T006 Build against a stub `src/ai/model_parameters.cpp` and save the red log `.autonomy/evidence/MG-588/red-core.log`.
- [X] T007 Implement `src/ai/model_parameters.cpp`.

## Phase 3: US1 - No manual entry for Claude (P1)

- [X] T008 [US1] Add a trailing `claudeEffort` field to `ProviderSettings` in `include/midigenesis/qt/providersettings.h`.
  In `src/qt/providersettings.cpp`, load and save it (`providers/claude/effort`, valid level or empty), and make
  `claudeConfigFrom` copy it into `ClaudeConfig::effort`.
- [X] T009 [P] [US1] Write `tests/qt/test_provider_parameters.cpp`. Cover:
  - `deriveAndApply` for a Claude model writes the output limit, timeout, requests per session and effort
  - a mock MG-587 connect stores the derived values with no manual entry
  - `claudeConfigFrom` carries the effort
  - the snapshot and metadata are saved
  - nothing secret is persisted
- [X] T010 [US1] Implement `include/midigenesis/qt/provider_parameters.h` and `src/qt/provider_parameters.cpp`
  (`ProviderParameterStore`).
- [X] T011 [US1] Call `ProviderParameterStore::deriveAndApply(metadataFromListedModel(model))` from
  `StudioConnectCommitPort::applyProfile` in `src/qt/claude_connect_service.cpp`, before the profile is written, so
  the profile carries the derived output limit.

## Phase 4: US2 - Visible and overridable (P1)

- [X] T012 [P] [US2] Write `tests/gui/test_provider_parameters_panel.cpp`. Cover:
  - nine rows with sources, editors for the 8 editable values, and accessible names
  - apply an override and check the source becomes "your setting"
  - an invalid override shows a message and changes nothing
  - reset
  - keyboard tab order
- [X] T013 [US2] Implement `src/gui/provider_parameters_panel.h/.cpp`.
- [X] T014 [US2] Add the "Advanced" toggle and panel to `src/gui/connect_claude_dialog.h/.cpp`. They are visible after
  a connect.
- [X] T015 [US2] Store tests in `tests/qt/test_provider_parameters.cpp`:
  - overrides re-validated for a new model (an invalid one is dropped with a notice)
  - malformed stored overrides load as none

## Phase 5: US3 - Local models through the same interface (P2)

- [X] T016 [US3] Local tests in `tests/qt/test_provider_parameters.cpp`. A 65,536-token context gives a 4,096 output
  limit, a 300 s timeout and no limit, and local settings are written (context, flags, timeout).

## Phase 6: Polish

- [X] T017 [P] Add an "Automatic parameters" section to `docs/guides/provider-operations.md`.
- [X] T018 Run the quickstart commands, save the logs, then run the arch check and the research check.
- [X] T019 Make the scoped commit for MG-588.

## Optional real validation

- MG-606 checks the derived values against a real model list. It is not run here.

## Dependencies

Phase 2 runs before everything else. T008 runs before T010 and T010 before T011. T013 runs before T014. US3 depends
only on Phase 2 and T010.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001..007 | T005/T007 |
| FR-008, FR-015 | T012-T014 |
| FR-009 | T005/T012/T015 |
| FR-010 | T009-T011/T016 |
| FR-011 | T008/T009 |
| FR-012 | T004/T016 |
| FR-013 | T015 |
| FR-014 | T005 (budgetLimitsFrom) |
| NFR-001 | T005-T006 |
| NFR-002 | all tests (mocks) |

## Phase 7: Convergence

- [X] T020 Add a connect test in `tests/qt/test_provider_parameters.cpp` where a saved override does not fit the newly connected model and the notice reaches `ConnectResult::notices` per US2/AC3 and FR-013 (partial)
