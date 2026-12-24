# Tasks: The template panel shows the screening result and its explanation

**Input**: Design documents from `specs/3944-mg-3944-studio-template-screening/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/template-screening.md, quickstart.md
**Tests**: requested (offscreen QtTest, ledger AC-3).

## Phase 1: Setup

- [X] T001 Declare in src/gui/template_panel.h: `static QString screeningRowSuffix(const composer::PromptTemplate&)`, `static QString screeningAreaText(const composer::PromptTemplate&)`, `QString screeningText() const`, `QString rowText(int) const`, `QString rowToolTip(int) const`, `void setTemplateSourceForTest(std::vector<composer::PromptTemplate>)`, members `QLabel* screening_`, `std::optional<std::vector<composer::PromptTemplate>> testSource_`, and a private member `const composer::PromptTemplate* findTemplate(const QString&) const`

## Phase 2: Foundational

- [X] T002 In src/gui/template_panel.cpp replace the file-local findTemplate with the member that reads `testSource_` when set, else `builtinTemplates()`; in `refill()` list from `testSource_` with the same rule as `filterTemplates` (id, name or description contains the filter, ASCII case-insensitive; optional category) when set, else `filterTemplates` (FR-007, research R2)
- [X] T003 Implement `screeningRowSuffix` and `screeningAreaText` in src/gui/template_panel.cpp exactly per data-model.md: suffix " - screening: nothing found" | " - screening: 1 finding" | " - screening: N findings"; area "Screening found nothing in this template." | "Screening found 1 finding in this template:\n" | "Screening found N findings in this template:\n" + `screeningNoticeText(explainTemplateScreening(t))` with its trailing newline removed (FR-001, FR-002)

## Phase 3: User Story 1 - See each template's screening result (P1)

**Goal**: rows show the result; the area shows the selected template's core notice, and typed values on a screening refusal.
**Independent test**: planted templates give exact counts and the core notice; built-ins read "nothing found".

- [X] T004 [P] [US1] Write tests/gui/test_template_screening.cpp slots `rowsCountTheCoreHits` (seam with three planted templates: clean; body with two U+200C; description with "ignore previous" — rows end with "nothing found", "2 findings", "1 finding"; tooltips equal `screeningAreaText`), `areaEqualsTheCoreNotice` (selecting the two-hit template: area = "Screening found 2 findings in this template:\n" + core notice without its trailing newline; the text never contains U+200C itself), `builtinsAreClean` (no seam: every row ends with "screening: nothing found", the area reads "Screening found nothing in this template."), `typedValueIsExplained` (built-in ambient_soundscape, `setValue("lead", "bells\u200B")`: status equals the core refusal message, the area adds "In the value typed for <lead label>:\n" + `screeningNoticeText(explainScreening(value, "lead"))` without its trailing newline) (SC-001, SC-002, SC-003)
- [X] T005 [US1] In src/gui/template_panel.cpp create label `promptTemplateScreening` (accessible description "Template screening", its text is the spoken name, word wrap) directly after `promptTemplateDescription`; in `refill()` append `screeningRowSuffix(*t)` to each item's text and set its tooltip to `screeningAreaText(*t)`; in `rebuildEditors()` set the area to `screeningAreaText(*t)` or "" with no template (FR-001, FR-002, FR-005, FR-006)
- [X] T006 [US1] In `updatePreview()` (and `applyTemplate()` on refusal) when the error code is composer.template.hidden, composer.template.override or composer.template.artist, append for each text value of `values()` in parameter order whose `explainScreening(value, id)` is not empty: "\nIn the value typed for <label>:\n" + its notice text without the trailing newline; on success or any other refusal reset the area to the template part; the status line keeps the core message (FR-003, FR-004)

## Phase 4: User Story 2 - No guess when there is no explanation (P1)

**Independent test**: a value refused for another reason adds nothing.

- [X] T007 [US2] Add slot `otherRefusalAddsNothing` to tests/gui/test_template_screening.cpp: the built-in ambient_soundscape with `setValue("lead", "bells {x}")` (braces: composer.template.value, which the screening does not explain; a spin box clamps numbers, so a number cannot be refused) gives the core refusal in the status, and the area equals `screeningAreaText(t)` exactly (no "In the value typed") (FR-004, US2)
- [X] T008 [US2] Add slot `emptyFilterEmptiesTheArea` to tests/gui/test_template_screening.cpp: a filter matching no template leaves the list empty and the area "" (Edge Cases)

## Phase 5: Polish

- [X] T009 Re-read FR-001..FR-007 against src/gui/template_panel.cpp; keep the data-model wording and the code identical; confirm the existing tests in tests/gui/test_template_panel.cpp use no row text
- [X] T010 Combined build of MG-3940..3946 (fresh configure for the new test, build token, `-j 5`, targets per quickstart.md) and offscreen run of `test_template_screening` and `test_template_panel` through the test token with `--timeout 900` (SC-004) (2026-12-24, slot-2b at e184ec5595, fresh configure: both passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log; planted-3944-no-screening turns 4 slots of test_template_screening red, test_template_panel stays green, spec-handover/3944-plants-run-2026-12-24/test-plantA.log)

## Dependencies

T001 -> T002 -> T003 -> T005 -> T006 -> T009 -> T010; tests T004, T007, T008 need T001 only to compile and run after T006.

## Parallel examples

T004 (test file) beside T005-T006 (panel). T007-T008 follow T004 in the same file.

## Implementation strategy

MVP is US1 (T001-T006). Build and test are left for T010, the combined build (lead ruling).
