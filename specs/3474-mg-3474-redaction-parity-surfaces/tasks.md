# Tasks: MG-3474 One redaction result on three surfaces

**Input**: spec.md, plan.md, data-model.md, contracts/redaction-surfaces.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/3474-mg-3474-redaction-parity-surfaces/RESUME.md

## Phase 2: Foundational

- [ ] T002 Declare redactSurfaceText, PlantedValue, SurfaceText and redactionParity in include/midigenesis/ai/redaction_surfaces.h and implement them in src/ai/consent/redaction_surfaces.cpp (redactSurfaceText == redactText byte for byte; a value survives when it appears byte for byte; result {surfaces:[{name, leaked:[kind], equals_shared}], leaking:[name], all_equal})

## Phase 3: User Story 1 - same secrets hidden on every surface (P1)

- [ ] T003 [US1] Route sanitizeRequest's system, turn, tool result and tool description text through redactSurfaceText in src/ai/consent/privacy.cpp
- [ ] T004 [US1] Route the audit transcript request and answer text through redactSurfaceText in src/ai/consent/audit.cpp
- [ ] T005 [US1] Route TranscriptStore::append's request, response and provider through redactSurfaceText in src/qt/transcripts.cpp
- [ ] T006 [US1] Test slot threeSurfacesOneResult in tests/qt/test_mg3474_redaction_parity.cpp: fake values built at run time (key-like token, e-mail, home path, computer name as personal term, a registered session secret); desktop transcript (TranscriptStore, 1-day retention, temporary folder), CLI transcript (RecordingProvider with transcripts over a scripted offline provider), consent preview (previewCompatiblePayload for 127.0.0.1, decoded user turn); 0 planted values on 3 surfaces, 3 equal to the shared result; a planted preview that skips the personal term is named

## Phase 4: User Story 2 - long input in bound (P2)

- [ ] T007 [US2] Test slot longInputBound: 1 MiB context with the planted values through redactSurfaceText and the three surfaces; time printed in every build, under 2 s asserted when NDEBUG is defined; no planted value survives

## Phase 5: User Story 3 - templates untouched, shared helpers (P2)

- [ ] T008 [US3] Test slot templatesAndHelpers: SHA-256 of scripts/experiments/critique_templates.json and tests/cli/studio/lab/fixtures/mg286-report-template.json equal before and after the other slots' work; each surface source (src/ai/consent/privacy.cpp, src/ai/consent/audit.cpp, src/qt/transcripts.cpp) calls redactSurfaceText and contains no std::regex; a refused transcript write and a refused preview approval show no planted value

## Phase 6: Polish

- [ ] T009 Register the program and backlog.mg3474.ac01..ac03 (one slot each) in tests/qt/CMakeLists.txt with MG_SOURCE_ROOT
- [ ] T010 Reconfigure, build mg_qt_tests, run the quickstart regex (with test_fault_consent_race and core.redaction_parity); delete RESUME.md

## Dependencies

T002 before T003-T008; T009 before T010. MVP: US1.
