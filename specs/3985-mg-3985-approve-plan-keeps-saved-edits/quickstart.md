# Quickstart: MG-3985

Targets: `mg_core_tests`, `mg_studio_tests`.

```text
ctest --preset agent-ninja-release -R "^(orch\.plan_ai_source|gui\.ai_song_flow_saved_edit|test_ai_song_flow.*|test_plan_value_choice|test_plan_editor_panel|test_composer_journey|test_mg4169_long_plan_history|core\.plan_editing)$"
```

Expected: all pass; the provider is scripted and no network request is made.

By hand: Compose with AI, ask for a plan, change a section to 12 bars in the Plan editor, Save, read the line, close and open the
song, choose Compose with AI, read the line again, approve.

## Planted faults

The patches lie outside the repository. Each puts one fault back and turns the named test case red.

| Patch | Fault | Case |
|---|---|---|
| p1 | a stored plan in the editor gives the AI's draft | `savedEditIsUsed` |
| p2 | the stored plan is read instead of the form | `changeAfterSaveIsUsed` |
| p3 | any editor content is used | `anotherPlanStops` |
| p4 | always the AI's draft | `unsavedAndUntouched` |
| p5 | the review step fills the editor every time | `composeAgainKeepsTheEditor` |
| p6 | the id isn't stored | `savedEditSurvivesARestart`, `orch.plan_ai_source` |
| p7 | Edit plan rebuilds the plan from the card | `editPlanOpensTheAiDraft` |
| p8 | a rejected plan is used | `unusableSavedPlanStops` |
| p9 | instead of the stop the AI's draft is used | `anotherPlanStops`, `unreadableSavedPlanStops` |
