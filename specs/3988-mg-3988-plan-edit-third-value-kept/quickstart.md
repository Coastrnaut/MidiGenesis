# Quickstart: MG-3988

Targets: `mg_core_tests`, `mg_studio_tests`, and the target of `core.studio_song_accept_plan_value`.

```text
ctest --preset agent-ninja-release -R "^(orch\.plan_third_value|gui\.plan_edit_third_value|test_plan_edit_third_value|test_plan_value_choice|test_plan_reopen_parity|test_ai_song_flow.*|core\.studio_song_accept_plan_value)$"
```

Expected: all pass; the provider is scripted and no network request is made.

By hand: brief 120 BPM, a plan with 100. Type 110 in the Plan editor, read the line, approve; the song has 110. Type 100: the box is ticked.

## Planted faults

The patches lie outside the repository. Each puts one fault back and turns the named test case red.

| Patch | Fault | Case |
|---|---|---|
| p1 | each differing field is set back to the brief's value | `typedValueIsUsed` |
| p2 | the box decides a third value | `typedValueIsUsed`, `orch.plan_third_value` |
| p3 | the line and the status say "brief's" for a typed value | `typedValueIsUsed`, `lineNamesEachValue` |
| p4 | the key is left out of the rule | `typedValueIsUsed`, `unreadableKeyStops`, `orch.plan_third_value` |
| p5 | keys are compared as text | `keysAreComparedAsKeys`, `orch.plan_third_value` |
| p6 | typing doesn't move the box | `boxFollowsTyping` |
| p7 | filling by the program moves the box | `fillingMovesNoBox` |
| p8 | a saved plan that is shown again leaves the box off | `savedPlanValueSurvivesARestart` |
| p9 | the key's box has the metre's name | `keysAreComparedAsKeys` |
