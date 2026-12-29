# Quickstart: MG-3987

Targets: `mg_core_tests`, `mg_studio_tests`.

```text
ctest --preset agent-ninja-release -R "^(ai\.plan_edit_field_table|gui\.plan_edit_unused_fields|test_plan_edit_unused_fields|gui\.plan_edit_third_value|gui\.ai_song_flow_saved_edit|test_ai_song_flow.*|test_plan_editor_panel)$"
```

Expected: all pass; the provider is scripted and no network request is made.

By hand: in the review step type "piano, bass, strings" into Instruments. The page names Instruments before the press; put the old text back and the sentence is gone.

## Planted faults

The patches lie outside the repository. Each puts one fault back and turns the named test case red.

| Patch | Fault | Case |
|---|---|---|
| p1 | no sentence (as before this feature) | `eachFieldIsNamed` |
| p2 | instruments left out of the list | `eachFieldIsNamed`, `ai.plan_edit_field_table` |
| p3 | Work to plan left out of the list | `eachFieldIsNamed`, `ai.plan_edit_field_table` |
| p4 | the sentence is always shown | `untouchedAndActingFieldsAreQuiet` |
| p5 | compared with the stored proposal | `untouchedAndActingFieldsAreQuiet` |
| p6 | compared with the form as it was saved | `sameAfterSaveAndRestart` |
| p7 | a new stored field in neither list | `ai.plan_edit_field_table` |
| p8 | a listed field acts on the song | `ai.plan_edit_field_table` |
