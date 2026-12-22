# Tasks: MG-2511 Actionable explanation of a template screening hit for multilingual wording

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/screening-explanation.md

## Phase 1: Setup

- [ ] T001 Declare `ScreeningExplanation`, `explainScreening`, `explainTemplateScreening` and `screeningNoticeText` in include/midigenesis/composer/templates.h per contracts/screening-explanation.md

## Phase 2: User Story 1 - explain a refused word (P1)

**Independent test**: Persian, Hindi and Hebrew fixtures give explanations naming the character, its position and a fix; refusals unchanged.

- [ ] T002 [US1] Add the code-point name table and writing-system notes (U+200C, U+200D, U+200E, U+200F, U+061C, U+00AD, U+2060; research.md) in src/composer/templates.cpp
- [ ] T003 [US1] Implement `explainScreening` (invalid UTF-8 position 0; hidden code points in text order, 1-based code-point positions; first override phrase; artist reference; same rules as textSafetyIssues) in src/composer/templates.cpp
- [ ] T004 [US1] Implement `explainTemplateScreening` (fields in templateSafetyIssues order) and `screeningNoticeText` (8 character lines per field, then "N more invisible characters") in src/composer/templates.cpp

## Phase 3: Tests and registration

- [ ] T005 Write tests/core_standalone/r8_238_screening_explanation_check.cpp: Persian U+200C, Hindi U+200D, Hebrew U+200F fixtures; two hidden characters; phrase; artist; clean text; invalid UTF-8; 10 hidden characters; refusals identical to textSafetyIssues and 0 issues on every built-in template; the hidden character never in the notice; planted fault (generic-only explanation) rejected
- [ ] T006 Register `backlog.r8_238.ac01` in tests/privacy_provider_r7.cmake and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T007 Re-configure, build mg_core_tests through the token, run `^backlog\.r8_238\.ac01$` and the composer template tests

## Dependencies

T001 -> T002 -> T003 -> T004 (same file) -> T005 -> T006 -> T007. MVP: all of US1.
