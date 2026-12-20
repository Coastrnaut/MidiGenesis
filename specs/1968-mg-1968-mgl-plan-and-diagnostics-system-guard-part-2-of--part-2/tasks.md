# Tasks: Check a song against the brief form (MG-1968)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/brief-form.md](contracts/brief-form.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [ ] T001 Confirm the private key and metre readers in src/analysis/adherence/adherence_util.h and the Composition time map API in include/midigenesis/core/time.h

## Phase 2: Foundational

- [ ] T002 Declare BriefForm ("sectionsMin, sectionsMax >= 0, min <= max; lengthSeconds > 0; lengthToleranceSeconds >= 0, default 10% of lengthSeconds"), BriefFormField, BriefFormVerdict, briefFormFromJson, checkBriefForm and briefFormVerdictJson in include/midigenesis/analysis/brief_adherence.h

## Phase 3: User Story 1 - The song has the form the brief asked for (P1)

**Independent test**: `ai.brief_form_check`

- [ ] T003 [US1] Implement briefFormFromJson (errors brief_form.schema, .field, .type, .value, .empty) in src/analysis/adherence/brief_form.cpp
- [ ] T004 [US1] Implement checkBriefForm (key with minor=aeolian and major=ionian, tempo in microseconds per quarter, every metre, section count, length through the tempo map) and the verdict JSON in src/analysis/adherence/brief_form.cpp
- [ ] T005 [US1] Write tests/mgl/brief_form_check.cpp (matching song passes; one-field mismatches fail only that field; a later metre change fails; unstated fields never fail; refused brief forms) and register ai.brief_form_check in tests/mgl/CMakeLists.txt

## Phase 4: Polish

- [ ] T006 Build mg_core_tests and run ai.brief_form_check

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006.
