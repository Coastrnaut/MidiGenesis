# Quickstart

Build `mg_studio_tests` and the fake Claude Code program with the Ninja preset, then run offscreen:

```text
ctest --preset agent-ninja-release -R "safe_questions|settings_window|connect_claude_dialog"
```

Expected: all pass, 0 requests at a real provider.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1 | Enter reaches the preset OK of Compose again | `enterInAFieldOfCompose` |
| US1.2 | Send is preset in the window before a Claude Code send | `enterInTheSendWindow` |
| US2.1 | the AI page's buttons answer to Enter; Enter in a field presses the preset button (one fault each) | `test_settings_window` `enterPressesNoButton` |
| US2.2 | the buttons of the Extensions window answer to Enter | `enterInTheExtensionsWindow` |
| US2.3 | "Remove previewed permanently" is preset | `enterInTheStorageWindow` |
| US2.4 | "Remove" is preset in the keys list | `enterInTheKeysWindow` |
| US3.1 | a window without a row | `everyDialogHasARow` |
| US3.2 | "Hand off" is preset in the handoff to another provider | `everyDialogHasARow` |
