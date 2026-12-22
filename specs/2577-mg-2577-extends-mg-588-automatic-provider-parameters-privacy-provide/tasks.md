---
description: "Tasks for MG-2577: context fit, limit authority, effort on the wire"
---

# Tasks: MG-2577

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provider-limits.md, quickstart.md
**Tests**: requested by the acceptance (backlog.r8_304.ac01, backlog.r8_304.ac02, test_provider_wire_effort).

## Phase 1: Setup

- [X] T001 Write specs/2577-mg-2577-extends-mg-588-automatic-provider-parameters-privacy-provide/RESUME.md

## Phase 2: Foundational

- [X] T002 Declare `kPlannedRequestInputTokens = 2000`, `ContextFitState {Fits, TooSmall, Unknown}`, `contextFitStateName`, `ContextFit {state, context, plannedInput, outputLimit, message}`, `contextFit(p, plannedInput)`, `LimitAuthority {Provider, YourSetting, Unknown}`, `LimitView {key, label, authority, value, assumption}`, `limitsView(p)` in include/midigenesis/ai/model_parameters.h

## Phase 3: User Story 1 - too-small local context warned (P1)

- [X] T003 [US1] Implement contextFit in src/ai/provider/model_parameters.cpp: "`unknown` when context is 0; `too_small` when planned input + output limit > context; else `fits`"; message exactly the Clarifications text with thousands separators
- [X] T004 [US1] In src/gui/provider_parameters_panel.h/.cpp add `setPlannedInputTokens(std::int64_t)` and show the too-small message in the message line after refresh() and after apply() (on its own line after "Applied."); value rows unchanged
- [X] T005 [US1] Write tests/core_standalone/provider_limits_check.cpp mode `ac01`: local 4,096-token context -> too_small with the exact message; 32,768 -> fits; 0 -> unknown; exactly equal -> fits; planted always-fits function rejected by the same assertions
- [X] T006 [US1] Add slot `warnsWhenLocalContextTooSmall` to tests/gui/test_provider_parameters_panel.cpp (local 4,096 context: message holds "too small"; 32,768: it does not)
- [X] T007 [US1] Register backlog.r8_304.ac01 in tests/privacy_provider.cmake

## Phase 4: User Story 2 - limits authoritative or unknown (P2)

- [X] T008 [US2] Implement limitsView in src/ai/provider/model_parameters.cpp: authority provider for models_api/local_server, your_setting for override, unknown for capability_table/default or value 0; assumption "working assumption N tokens (<source label>)" or "none"
- [X] T009 [US2] Add mode `ac02` to tests/core_standalone/provider_limits_check.cpp: planted list (retired newest Opus, active older Opus with limits, active Opus without limits) through selectNewestOpus -> metadataFromListedModel -> deriveParameters -> limitsView; retired skipped; provider values for the one with limits; unknown and a named assumption for the one without; a context override shows as your_setting
- [X] T010 [US2] Register backlog.r8_304.ac02 in tests/privacy_provider.cmake

## Phase 5: User Story 3 - effort on the wire (P2)

- [X] T011 [US3] Write tests/qt/test_provider_wire_effort.cpp: ProviderParameterStore over a temporary settings file; no-effort model -> loadProviderSettings().claudeEffort empty and buildMessagesBody has no output_config.effort; explicit "high" override on an effort model -> body effort "high"; unsupported explicit effort refused, settings unchanged; keys contain "fake"; mock only

## Phase 6: Polish

- [X] T012 Dropped-list rows for backlog.r8_304.ac01/ac02 in tests/governance/gate_core_step/core-step-dropped-tests.tsv; interface index and test-honesty checks
- [X] T013 Build mg_core_tests and mg_qt_tests, run the quickstart tests plus test_provider_parameters, model_parameters and the GUI suite slot; plant the always-fits fault once; delete RESUME.md

## Dependencies

T002 -> T003/T008 -> T004..T007, T009..T010 -> T011 -> T012 -> T013. T011 is independent of T003..T010 (different files).

## Implementation strategy

MVP: US1 (T002-T007). US2 and US3 follow; US3 only adds a test.
