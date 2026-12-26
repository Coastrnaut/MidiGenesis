# Quickstart

Build `mg_studio_tests` and the fake Claude Code program with the Ninja preset, then run offscreen:

```text
ctest --preset agent-ninja-release -R "safe_questions|private_routes|keys_panel|settings_window|connect_claude_dialog"
```

Expected: all pass, 0 requests at a real provider.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1 | the question about an imported song presets Yes (three places) | `importedSong*` |
| US1.2 | the offer returns Yes for any answer | `claudeAfterLocalFailure` |
| US1.3 | each paid consent box presets Allow | `apiConsent`, `cliConsent` |
| US1.4 | a wiring ignores the dialog's answer | `consentDialogOf*` |
| US1.5 | "Answer lost" presets the resend | `answerLost` |
| US1.6 | the repair question presets Yes | `repairRequest` |
| US1.7 | the rerun question presets Yes | `rerunCell` |
| US1.8 | Approve becomes the default button | `factoryAskWindow` |
| US1.9 | the resume choice counts any answer as Resume | `resumeChoice` |
| US1.10 | the offer presets the model | `localModelOffer` |
| US1.11 | "Create candidate" is preset again | `enterInAFieldOfAnAiAction` |
| US1.12 | "Send" or "Send once" answers to Enter again (one fault each) | `enterInTheNewSongWindow` |
| US1.13 | Enter reaches the preset OK of Compose again | `enterInAFieldOfCompose` |
| US1.14 | Send is preset in the window before a Claude Code send | `enterInTheSendWindow` |
| US1.15 | the AI page's buttons answer to Enter; Enter in a field presses the preset button (one fault each) | `test_settings_window` `enterPressesNoButton` |
| US1.16 | the buttons of the Extensions window answer to Enter | `enterInTheExtensionsWindow` |
| US2.1 to US2.4 | each preset removed | `removeCandidates`, `eraseRequest`, `removeKey`, `closeDuringRun` |
| US2.5 | key repeat on in the approval inbox (reject, approve) | `heldRejectKey` |
| FR-004 | key repeat on in the candidate decisions | `heldKeepKeyOfACandidate` |
| FR-001 | the Escape answer is the other one, in the boxes about a paid answer, a second send, a role's consent and the end of a run | `answerThatWouldBeLost`, `deleteTheReply`, `sendAgain`, `consentOfARole`, `cancelRun` |
| US3.1 to US3.3 | a box without a row; a changed preset; a row without a box | `listMatchesSource` |
| FR-016 | a dialog without a row | `everyDialogHasARow` |
| US3.4 | the count looks for records that nobody writes, as before | `test_private_routes` |
