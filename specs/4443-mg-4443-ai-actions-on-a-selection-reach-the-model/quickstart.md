# Quickstart: Regenerate, Vary and Revise reach the connected model

Build and run (from a developer environment, see CLAUDE.md):

```text
cmake --preset windows-msvc-ninja
cmake --build --preset agent-ninja-release --target mg_studio_tests
ctest --preset agent-ninja-release -R "^backlog\.(mg4443|mg4048|mg4131|mg4165|mg4281|mg4400|mg4399)\."
```

The first test, `actionsReachTheModel`, must be red on the code before the repair, and its two controls green.

By hand: start the studio, connect a local model, mark some notes, open the context menu, choose **AI Vary**, set Route to the connected model and Alternatives to 3, and press Create candidate. The window
counts the alternatives and the time. Press Cancel request during the second: one answer waits in Approvals.

## Planted faults

Each is a patch file outside the repository (`spec-handover/planted-4443-*.patch`), never a switch in the code.

| Fault | Test that fails |
|---|---|
| the request is sent on the window's thread again | `actionsReachTheModel` and every other test but the two controls |
| keys and clicks are left out while the request runs | `cancelStopsTheRest` |
| Cancel doesn't stop the remaining alternatives | `cancelStopsTheRest` |
| Create candidate stays on during a request | `oneRequestPerPress` |
| a second action window may send | `oneActionAsks` |
| the action window closes without a question | `closingTheWindowAsks` |
| the studio closes without a question | `closingTheStudioAsks` |
| Stop closes the window although an answer was not stored | `unstoredAnswerKeepsItOpen` |
| Cancel in the action ends the request of "Compose with AI" | `composeWithAiKeepsItsRequest` |
