# Tasks: MG-449 Prompt templates

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/templates.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-449-prompt-templates.md (S802, S803 new; S439, S441, S800 reused), register the sources in docs/research/sources.json and docs/research/source-register.md and the review inventory; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.composer_templates` (`composer_templates_check: OK`) in tests/composer.cmake; mark `test_template_panel` RUN_SERIAL

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/composer/templates.h per contracts/templates.md and data-model.md ("id [a-z0-9_]{1,48}", "name 1..64 bytes", "description 1..300 bytes", "body 1..2000 bytes", "<= 8 parameters", "choices 1..12, each 1..48 bytes", "text max_length 1..80"); stub src/composer/templates.cpp
- [X] T004 Write tests/core_standalone/composer_templates_check.cpp: schema refusal table; hidden-character table (U+0007, U+0085, U+00AD, U+200B, U+200E, U+202E, U+2066, U+2060, U+FEFF, U+E0041, U+E000) in body, name, description, choice; override phrases (each listed phrase, mixed case); artist phrases ("in the style of", "sounds like") in body and choices; every built-in template parses, passes the scan, renders with defaults to a brief passing validateBrief, preview == brief.prompt, no '{' in output, skeleton oracle (output with each value occurrence removed equals the body with placeholders removed), deterministic; render refusals (number out of range / not a number, choice not listed, text over max length, text with braces, control character, hidden character, artist phrase, override phrase); catalogue: ids unique, >= 8, both categories, genre fields known presets; filterTemplates by category and case-insensitive text
- [X] T005 [P] Write tests/gui/test_template_panel.cpp: names; list count equals the catalogue; category and text filter; editors per parameter kind; preview equals renderTemplate; apply fills the BriefPanel brief exactly and marks the attached workspace draft dirty; transport counters unchanged; non-empty brief needs confirmation (declined keeps it)
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-449/red-phase.log

## Phase 3: User Story 1 - start from a template (P1)

- [X] T007 [US1] Implement parseTemplate, builtinTemplates (ten original templates as JSON text), filterTemplates, defaultValues, renderTemplate in src/composer/templates.cpp
- [X] T008 [US1] Implement src/gui/template_panel.{h,cpp} (list, category combo, filter, generated editors, preview, Use template with confirmation)

## Phase 4: User Story 2 - nothing hidden, no imitation (P1)

- [X] T009 [US2] Implement textSafetyIssues/templateSafetyIssues (hidden code points, override phrases, artist detector) and apply them in parseTemplate and renderTemplate

## Phase 5: User Story 3 - tested schema (P2)

- [X] T010 [US3] Placeholder declaration/use checks, default range checks, duplicate ids, rendered-length check

## Phase 6: Polish

- [X] T011 Release build, targeted ctest (core.composer_*, test_*panel, test_quick_start_wizard, governance., docs., research., ux.), core-only build and ctest; logs in .autonomy/evidence/MG-449/; UX inventory regeneration if required
- [X] T012 Write .autonomy/evidence/MG-449/README.md

## Dependencies

T001-T002 -> T003 -> T004/T005 -> T006 -> T007-T010 -> T011-T012.

## Optional real validation

None (templates are never sent anywhere by this feature).

## Phase 7: Convergence

- [X] T013 Assert keyboard focus on every template panel control including the generated parameter editors in tests/gui/test_template_panel.cpp per FR-007 (partial)
