# Converge: MG-4430 (a stored output limit keeps the local connection's values)

Assessed by reading the code at 9aee14c610 (2026-12-23). **Nothing is built or run yet**: "written" means that the code and its test are there
and pass the compiler's syntax check. The red run, the green run and the planted faults are T006, T018 and T019.

`settings` = `test_provider_settings` (localModelSettingsForLargeModels); the others are `backlog.mg4430.<name>`.

| Item | Code | Test | State |
|---|---|---|---|
| FR-001 stored as given | src/qt/providersettings.cpp:206 | limit_keeps_values, settings | written |
| FR-002 read as stored | src/qt/providersettings.cpp:178 | limit_keeps_values, settings | written |
| FR-003 a damaged value alone | src/qt/providersettings.cpp:137 | settings | written |
| FR-004 refused before sending | src/qt/providersettings.cpp:321, src/qt/llm.cpp (unchanged check) | settings | written |
| FR-005 the note | src/qt/providersettings.cpp:143, src/gui/panels.cpp:1127 | panel_names_both | written |
| FR-006 other fields can be saved | src/qt/ai_account.cpp:87 | other_fields_saved | written |
| FR-007 Apply lowers only with a new context length | src/qt/provider_parameters.cpp:117, :126 | apply_keeps_limit | written |
| FR-008 nothing else changes | no key, range or default differs from data-model.md | `backlog.mg_4318.*` | written |
| FR-009 public page | docs/guides/ai-composer.md:1013 | docs checks | written |
| SC-001 | as FR-001 | limit_keeps_values | open: needs a run |
| SC-002 | as FR-004 | settings | open: needs a run |
| SC-003 | as FR-005 | panel_names_both | open: needs a run |
| SC-004 | as FR-008 | `backlog.mg_4318.*` | open: needs a run |
| SC-005 | 6 planted faults, quickstart.md | each names its tests | open: needs a run |

No missing work was found besides those open tasks, so no task was added.
