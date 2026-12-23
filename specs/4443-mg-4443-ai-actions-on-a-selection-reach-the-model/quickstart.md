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

| Patch (`planted-4443-...`) | Fault | Test that fails |
|---|---|---|
| `window-thread` | the request is sent on the window's thread again | `actionsReachTheModel` and every other test but the two controls |
| `no-clicks` | keys and clicks are left out while the request runs | `cancelStopsTheRest` |
| `cancel-goes-on` | Stop doesn't stop the remaining alternatives | `closingTheWindowAsks` |
| `second-press` | Create candidate stays on during a request | `oneRequestPerPress` |
| `two-actions` | a second action window may send | `oneActionAsks` |
| `cancel-ends-the-others` | Cancel in the action ends the request of "Compose with AI" | `composeWithAiKeepsItsRequest` |
| `window-closes-unasked` | the action window closes without a question | `closingTheWindowAsks`, `unstoredAnswerKeepsItOpen` |
| `studio-closes-unasked` | the studio stops the action without a question | `closingTheStudioAsks`, `unstoredAnswerKeepsItOpen` |
| `studio-ignores-action` | the studio closes while an action asks | `closingTheStudioAsks`, `standInClosesWithoutQuestion`, `unstoredAnswerKeepsItOpen` |
| `closes-over-lost-answer` | the action window closes although an answer was not stored | `unstoredAnswerKeepsItOpen` |
| `studio-closes-over-lost-answer` | the studio does the same | `unstoredAnswerKeepsItOpen` |
| `stand-in-is-paid` | a stand-in counts as a paid request | `standInClosesWithoutQuestion` |

Without a planted fault: `noSendWithoutConsentOrNetwork` guards rules that this feature doesn't change (the consent question and MG-4227). The table is what the code says; it counts as proven when T018 has been run.
