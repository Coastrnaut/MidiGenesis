# Tasks: The run record names the local model instance that received the brief (MG-2579)

**Input**: Design documents from `specs/2579-mg-2579-extends-mg-589-local-model-auto-detect-privacy-provider-cons/`
**Tests**: requested by the spec (FR-006: `backlog.r8_306.ac01`, `backlog.r8_306.ac02`).

## Phase 1: Setup

- [X] T001 Confirm the existing routed-record readers (tests/core_standalone/provider_routing_check.cpp, tests/unit/test_role_routing.cpp) check keys by presence or value, not by the whole JSON text, so a new key changes no golden

## Phase 2: Foundational

- [X] T002 Add `std::string origin;` (the profile's canonical origin; "" when no profile was found or the route is offline) to `DispatchRecord` in include/midigenesis/orchestration/routing.h

## Phase 3: User Story 1 - The record names the instance (P1)

- [X] T003 [US1] In `RoutedDispatcher::dispatch` (src/orchestration/routing.cpp) set `rec.origin = profile->origin` right after the profile is found, and write `j["origin"]` in `dispatchRecordToJson` after `profileId`
- [X] T004 [US1] Write tests/ai/privacy/mg2579_run_record_check.cpp mode `instance`: profiles at http://127.0.0.1:1234/v1 and http://127.0.0.1:1235/v1 with instance id "qwen/qwen3.8-27b:2", scripted providers, one routed request each; an oracle requires origin "http://127.0.0.1:<port>" and requestedModel = instance id in the record and in its JSON, origin with no path, "@", "?" or "sk-"; the two records differ in origin; offline route and missing profile give ""; planted: the JSON with the `origin` key removed must fail the oracle; prints "mg2579_run_record_check instance: OK"
- [X] T005 [US1] Register `backlog.r8_306.ac01` (mg_core_tests mg2579_run_record_check instance) in tests/privacy_provider_r7.cmake

## Phase 4: User Story 2 - Returned model id kept as reported (P1)

- [X] T006 [US2] Add mode `returned` to the same file: an answer reporting "qwen/qwen3.8-27b" gives responseModel "qwen/qwen3.8-27b" with requestedModel "qwen/qwen3.8-27b:2"; an answer naming none gives ""; planted: a record whose responseModel is copied from requestedModel must fail; prints "mg2579_run_record_check returned: OK"
- [X] T007 [US2] Register `backlog.r8_306.ac02` (mg_core_tests mg2579_run_record_check returned) in tests/privacy_provider_r7.cmake

## Phase 5: Polish

- [X] T008 Add rows for `backlog.r8_306.ac01` and `backlog.r8_306.ac02` to tests/governance/gate_core_step/core-step-dropped-tests.tsv in sorted position
- [X] T009 Build mg_core_tests and run `^(backlog\.r8_306\.ac0[12]|core\.provider_routing)$`; record results here (and cite the Qt detection test for ledger AC-2 as already passing on main)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.

## Implementation Strategy

MVP is US1 (T001-T005); US2 is a second mode of the same program.

## Results

- T001: only tests/unit/test_role_routing.cpp (substring checks) and the new check read the record; no golden holds it.
- T009: `backlog.r8_306.ac01`, `backlog.r8_306.ac02`, `core.provider_routing`, `core.privacy_summary`: 4/4 pass; both
  planted faults caught. Ledger AC-2 rests on the passed MG-589 detection tests (tests/qt/test_local_detect.cpp).
