# Specification Analysis Report: MG-1444

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Constitution | MEDIUM | plan §V | Tests written, not run (owner direction) | Recorded; T008 |
| A2 | Consistency | LOW | spec FR-005, MG-1068 data-model | The frozen MG-1068 spec lists the built-in recipes; its description texts are not quoted there as frozen values (checked), so FR-005 does not contradict it | None |
| A3 | Coverage | LOW | SC-003 | "song unchanged" holds by construction (descriptions do not reach composeRecipe); the test checks `validateRecipe` is unchanged instead of composing | Accepted |

Coverage: FR-001..004 T001/T002/T004; FR-005 T003/T004 (scenario 1); FR-006 T004 (scenario 7); FR-007 T006.
Metrics: 7 FR, 3 SC, 8 tasks, coverage 100%, 0 critical, 0 high.

## Make-up analysis (2026-12-13, /speckit-analyze run through the Skill tool)

The spec, plan, tasks and contract of MG-1444 were first written directly, beside the code, not through the Spec Kit skills; the checklist, analyze and converge steps were run afterwards on 2026-12-13 at the lead's request.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| M1 | Coverage | LOW | amendment 001 (empty recipe description) | No test plants an empty description; the outcome (no_difference) follows from FR-002 since no token can occur | Converge adds a test task |
| M2 | Coverage | LOW | amendment 001 (FR-003a) | No test plants a preset with an empty description; no built-in preset has one | Converge adds a test task |
| M3 | Consistency | LOW | amendment 001 scenario 5 vs test part 7 | Scenario 5 is covered by part 7 (validateRecipe codes unchanged for a copied and a silent description) | Accepted, no change |
| M4 | Consistency | LOW | contract vs FR-004 | The contract adds "at most one finding per code, copies first"; FR-004 says only catalogue order; they do not conflict | Accepted, no change |

Constitution: no conflict (principle V deviation recorded by owner direction, as A1). Coverage after the amendment: 7 FR + FR-003a, 3 SC, 8 tasks; every requirement has a task; 0 critical, 0 high, 0 ambiguity, 0 duplication.

Converge (2026-12-13): code matches FR-001..007 and amendment 001; one test task appended (T009, empty description).
FR-003a (empty preset description) is not testable from the check's interface, which looks presets up in the built-in
table where none is empty; it holds by the `!presetText.empty()` guard in `checkRecipeDescription` and is left without
a task.

## Coverage by MUST half (lead rule 2026-12-13 02:17)

Test: `core.recipes.differs_from_preset_stated` (tests/core_standalone/recipe_description_check.cpp), parts named.
Written and compiled, not run.

| Requirement | Half | Test |
|---|---|---|
| FR-001 differences from recipe and preset | role added | part 8 |
| | role dropped | part 5 |
| | role changed: strategy | part 8 |
| | role changed: instrument | part 8 |
| | tempo range | part 1 (`diffs.back()` is `100-120 bpm`), part 4 |
| FR-002 a description names a difference | named: role (whole word), strategy, tempo range -> no finding | parts 5, 8 (strategy token), 4 |
| | not named -> `recipe.description_no_difference` | parts 3, 3b, 5 ("padding") |
| FR-003 copy of the preset text | contained -> `recipe.description_copies_preset` | part 2 |
| | not contained -> no copy finding | part 3 |
| FR-003a empty preset description never "copied" | | missing (no built-in preset has an empty description and the check reads presets from the built-in table; held by the `!presetText.empty()` guard) |
| FR-004 catalogue check | every recipe, catalogue order | part 9 |
| | field path with the recipe id | part 6 |
| FR-005 built-ins | every built-in passes | part 1 |
| | ids, versions and other fields unchanged | part 10 (ids and versions); roles and ranges: by construction (only two description strings changed) |
| FR-006 not part of validateRecipe | validateRecipe unchanged | part 7 |
| | user documents keep validating | part 7 (same codes as the built-in) |
| FR-007 | deterministic | part 11 |
| | offline, Qt-free core | the core build (`macos-appleclang-core`) and `governance.qt_free_core` |

Parts 8-11 were added on 2026-12-13 for this table.
