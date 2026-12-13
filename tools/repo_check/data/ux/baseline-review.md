# MG-302 Baseline UX review: workflows, duplicate controls and known gaps

Baseline: the studio as it stands on main after Round 2. Inventory data, generated from the live window:
[inventory.md](../../../../tests/resources/generated/engineering/rounds/round3/ux/inventory.md) and [inventory.json](inventory.json). Research: [MG-302 research page](../../../../specs/302-mg-302-baseline-ux-inventory/research.md).
Every backticked identifier below is an inventory id. CTest `ux.inventory_drift` fails if any of them stops
resolving. This is an automated structural review by the engineering agent. It is not user research, no
participant saw the UI, and no claim about usability is made.

## Screenshots (actual captures)

All images are **actual captures**: `QWidget::grab()` of the real studio widgets, built from this
revision. The window was shown with `WA_DontShowOnScreen`, so it never appeared on the desktop.
Platform plugin `windows`, style `windows11`. The OS colour scheme on the capture host was dark.
[manifest.json](screenshots/manifest.json) gives every file's SHA-256, size, application theme and
colour scheme. **No conceptual drawing appears in MG-302.** Wireframes from MG-311 onward will carry a
"conceptual" label.

Ten of the 17 captures left the tree on 2026-12-12 (marked "version control" below; `git show da4674fb7:docs/lab/engineering/rounds/round3/ux/screenshots/<file>`); seven stay because planned features name them.

Limitations: the `windows11` style follows the OS dark scheme even when the application "light"
palette is applied, so the light capture looks dark. Fonts and DPI are those of the capture host. The
`offscreen` platform renders no glyphs on Windows (checked: text appears as boxes), so captures from it
are not committed. Regenerate with `cmake -DMODE=screenshots -DTOOL=<mg_studio_tests> -DREPO_CHECK=<mg_repo_check> -DROOT=. -DWORK=<dir> -P tests/repo_check/r6-268/ux_inventory_driver.cmake`.

| Subject | File | App theme |
|---|---|---|
| Main window | window-light-windows.png (version control) | light |
| Main window | window-dark-windows.png (version control) | dark |
| Main window | [window-high-contrast-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/window-high-contrast-windows.png) | high contrast |
| `dock:dockTracks` | [dock-dockTracks-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockTracks-windows.png) | light |
| `dock:dockChords` | [dock-dockChords-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockChords-windows.png) | light |
| `dock:dockQuality` | dock-dockQuality-windows.png (version control) | light |
| `dock:dockVariations` | [dock-dockVariations-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockVariations-windows.png) | light |
| `dock:dockJobs` | dock-dockJobs-windows.png (version control) | light |
| `dock:dockEvaluation` | [dock-dockEvaluation-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockEvaluation-windows.png) | light |
| `dock:instrumentPreviewDock` | dock-instrumentPreviewDock-windows.png (version control) | light |
| `dock:dockModels` | [dock-dockModels-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockModels-windows.png) | light |
| `dock:dockLibrary` | dock-dockLibrary-windows.png (version control) | light |
| `dock:dockMgl` | dock-dockMgl-windows.png (version control) | light |
| `dock:dockGenerators` | dock-dockGenerators-windows.png (version control) | light |
| `dock:dockComposerSession` | [dock-dockComposerSession-windows.png](../../../../docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockComposerSession-windows.png) | light |
| `dock:dockProviderStudio` | dock-dockProviderStudio-windows.png (version control) | light |
| `dock:dockComposerWorkbench` | dock-dockComposerWorkbench-windows.png (version control) | light |

## Layout at a glance

- The centre is a vertical splitter holding `control:central/timeline` above `control:central/pianoRoll`.
- One dock sits on the left: `dock:dockTracks`.
- Two dock stacks sit on the right. `dock:dockChords` is alone. The second stack tabs seven panels together: `dock:dockModels`, `dock:dockLibrary` (front tab), `dock:dockMgl`, `dock:dockGenerators`, `dock:dockComposerSession`, `dock:dockProviderStudio` and `dock:dockComposerWorkbench`.
- One bottom stack tabs five panels: `dock:dockQuality`, `dock:dockVariations`, `dock:dockJobs` (front tab), `dock:dockEvaluation` and `dock:instrumentPreviewDock`.
- The window is constructed at 1400x900. The actual capture's layout came out 1400x1664, because the docks' minimum heights (mainly `dock:dockModels`) exceed 900 px. In that capture the central timeline and piano roll get roughly 160 px of width. This is measured from the hidden-window capture only. A desktop session with saved layouts may differ, and the owner has not checked it on screen.

## Current workflows (as wired today)

| # | Workflow | Path through the current UI | Notes |
|---|---|---|---|
| W1 | Compose a first song (offline) | `action:actionCompose` (Ctrl+G) opens `dialog:CompositionWizard`. Type a prompt in `control:CompositionWizard/wizardPrompt`, optionally press `control:CompositionWizard/QPushButton:Apply prompt`, then `control:CompositionWizard/QPushButton:OK`. A job appears in `dock:dockJobs` and the result loads into `control:central/timeline` and `control:central/pianoRoll`. | 3 primary actions when the defaults are accepted. |
| W2 | Compose with an LLM plan | Set up the provider in `dock:dockModels` (`control:dockModels/providerKind`, `control:dockModels/providerModel`, key via `control:dockModels/apiKeyField` + `control:dockModels/saveApiKey`). Then in `dialog:CompositionWizard` tick `control:CompositionWizard/planWithLocalLlm`. With Claude selected, `dialog:ConsentDialog` asks for consent. | The checkbox label says `local LLM`, yet Claude is used when Claude is the selected provider (`function:MainWindow::composeWithProvider`). |
| W3 | Edit notes and chords | Select a track in `control:dockTracks/trackPanel`, edit in `control:central/pianoRoll`, edit chords in `control:dockChords/chordEditor`. Undo and redo with `action:actionUndo` and `action:actionRedo`. | The roll shows only the active track (single layer). |
| W4 | Regenerate or vary a selection | `action:actionRegenerate` (Ctrl+R). `action:actionMakeVariations` fills `dock:dockVariations`, and `control:dockVariations/QPushButton:Use selected` applies the chosen variation. | Variations has no keyboard shortcut. |
| W5 | Strategy browser | `dock:dockGenerators`: search with `control:dockGenerators/generatorSearch`, preview with `control:dockGenerators/generatorPreview`, compare A/B with `control:dockGenerators/generatorKeepA` / `control:dockGenerators/generatorKeepB`, apply with `control:dockGenerators/generatorApply`. | Has its own Alt shortcuts (see the gaps section). |
| W6 | MGL plan editing | `dock:dockMgl`: `control:dockMgl/mglText`, then `control:dockMgl/mglCheck`, `control:dockMgl/mglPreviewButton`, `control:dockMgl/mglApply`. | Applying is one undo step. |
| W7 | Composer session (coordinator) | `dock:dockComposerSession`: `control:dockComposerSession/sessionStartBrief` or `control:dockComposerSession/sessionStartPlan`, review `control:dockComposerSession/sessionProposals`, then `control:dockComposerSession/sessionApprove` or `control:dockComposerSession/sessionReject`. Cancel with `control:dockComposerSession/sessionCancel`. | Provider use needs `control:dockComposerSession/sessionUseProvider` and consent. |
| W8 | Composer workbench (offline proposals) | `dock:dockComposerWorkbench`: `control:dockComposerWorkbench/wbPlanInput`, then `control:dockComposerWorkbench/wbLoadPlan`, `control:dockComposerWorkbench/wbGenerate`, `control:dockComposerWorkbench/wbCompare`, `control:dockComposerWorkbench/wbAuditionCandidate`, `control:dockComposerWorkbench/wbRevise`, `control:dockComposerWorkbench/wbApprove`. | Reachable from `action:actionComposerWorkbench`. |
| W9 | Provider setup and budgets | `dock:dockModels` (network mode, allowlist, keys, accounts, local servers) and `dock:dockProviderStudio` (mode, consent revoke, prices, limits, transcripts). | Two panels; see D1. |
| W10 | Audition | `action:actionPlay` (Space) and `action:actionStop` (`.`). Instrument choice is in `dock:instrumentPreviewDock` (`control:instrumentPreviewDock/previewPlay`). | Playback has no position or loop controls. |
| W11 | Save, open, export | `action:actionSave`, `action:actionOpen`, `action:actionExportBundle`, `action:actionExportProductionMidi`. Each opens `dialog:QFileDialog:Save project`, `dialog:QFileDialog:Open project`, `dialog:QFileDialog:Export production bundle into` or `dialog:QFileDialog:Export production MIDI into`. | There is no Save As, no plain MIDI export and no MIDI import in the menus. |
| W12 | Library | `dock:dockLibrary`: search with `control:dockLibrary/QLineEdit:Search library`, then `control:dockLibrary/libraryOpen`. Deleting asks `dialog:QMessageBox:Delete composition`. | |
| W13 | Recover after a crash | At startup `dialog:QMessageBox:Recover` offers the 60-second journal (yes or no). On close, `dialog:QMessageBox:Unsaved changes` asks save, discard or cancel. | There is no recovery browser and no way to reach recovery from a menu. |
| W14 | Quality and evaluation | `dock:dockQuality` and `dock:dockEvaluation` (`control:dockEvaluation/evaluationRefresh`, `control:dockEvaluation/evaluationExportJson`). | |
| W15 | Extensions | `action:actionExtensions` opens `dialog:ExtensionsDialog` (`control:ExtensionsDialog/extensionEnable`). Then `action:actionGenerateExtension` runs it, asking `dialog:QInputDialog:Generate with extension` when more than one extension is enabled. | |
| W16 | Appearance | `action:actionThemeLight`, `action:actionThemeDark`, `action:actionThemeHighContrast`, `action:actionReducedMotion`, `action:actionSaveLayout`. | |

## Duplicate and overlapping controls

| # | Duplicate group | Controls | Consequence for Round 3 |
|---|---|---|---|
| D1 | Provider configuration in two docks | `dock:dockModels` and `dock:dockProviderStudio` share: account switch (`control:dockModels/switchAccount` and `control:dockModels/claudeAccounts` vs `control:dockProviderStudio/studioSwitchAccount` and `control:dockProviderStudio/studioAccounts`), key file (`control:dockModels/loadKeyFile` and `control:dockModels/keyFilePath` vs `control:dockProviderStudio/studioLoadKeyFile` and `control:dockProviderStudio/studioKeyFilePath`), request limits (`control:dockModels/providerMaxRequests` vs `control:dockProviderStudio/studioMaxRequests`), token limits (`control:dockModels/providerMaxTokens` vs `control:dockProviderStudio/studioMaxTokens`), and mode (`control:dockModels/networkMode` and `control:dockModels/providerKind` vs `control:dockProviderStudio/studioMode`). | One shared provider settings model and panel (MG-399, MG-482). |
| D2 | Two local-endpoint fields inside `dock:dockModels` | `control:dockModels/QLineEdit:http://127.0.0.1:1234/v1 (optional local` (the older local LLM endpoint with `control:dockModels/localLlmModel` and `control:dockModels/testLlmConnection`) vs `control:dockModels/providerEndpoint` and `control:dockModels/providerModel`. | Merge into a single provider profile (MG-483). |
| D3 | Composer session vs composer workbench | Both run a plan-to-proposals-to-approval loop. Plan start: `control:dockComposerSession/sessionStartPlan` vs `control:dockComposerWorkbench/wbLoadPlan`. Approve: `control:dockComposerSession/sessionApprove` vs `control:dockComposerWorkbench/wbApprove`. Seed: `control:dockComposerSession/sessionSeed` vs `control:dockComposerWorkbench/wbSeed`. | One composer workspace with a durable task DAG (MG-329, MG-330, MG-447..466). |
| D4 | MGL plan text in two places | `control:dockMgl/mglText` with `control:dockMgl/mglApply` vs `control:dockComposerWorkbench/wbPlanInput` with `control:dockComposerWorkbench/wbLoadPlan`. Separate seeds: `control:dockMgl/mglSeed` and `control:dockComposerWorkbench/wbSeed`. | Separate the editor draft from the stored plan (MG-328, MG-464). |
| D5 | Three ways to start a song from a brief | `dialog:CompositionWizard` (`control:CompositionWizard/QComboBox:Genre`, `control:CompositionWizard/QSpinBox:Duration (seconds)`) vs `dock:dockComposerSession` (`control:dockComposerSession/sessionGenre`, `control:dockComposerSession/sessionDuration`) vs a plan in `dock:dockMgl`. | One quick-start flow (MG-448). |
| D6 | Candidate comparison in three places | `dock:dockVariations`, the A/B keep buttons in `dock:dockGenerators` (`control:dockGenerators/generatorCompare`), and compare/audition in `dock:dockComposerWorkbench` (`control:dockComposerWorkbench/wbCompare`). | Candidate browser (MG-497..511). |
| D7 | Two stop controls | `action:actionStop` vs `control:instrumentPreviewDock/previewStop`, plus separate audition buttons in the workbench (`control:dockComposerWorkbench/wbAuditionCurrent`). | Global transport (MG-396). |
| D8 | Theme as three independent actions | `action:actionThemeLight`, `action:actionThemeDark` and `action:actionThemeHighContrast` are not checkable, so the menu does not show the current theme. | Theme tokens and settings (MG-403). |

## Known gaps

Gaps G1..G5 are computed automatically into [inventory.md](../../../../tests/resources/generated/engineering/rounds/round3/ux/inventory.md#computed-gaps), so the counts stay current.

- **G1 Hidden docks are unreachable once closed.** 12 of 14 docks have no menu action, including `dock:dockModels`, `dock:dockProviderStudio`, `dock:dockComposerSession`, `dock:dockMgl`, `dock:dockGenerators` and `dock:dockLibrary`. Only `action:actionInstrumentPreview` and `action:actionComposerWorkbench` can reopen a dock. Every dock is closable. *Resolved by MG-527:* View > Panels reopens the other 12 (for example `action:actionShowLibrary`).
- **G2 Mnemonic conflicts.** `menu:Tools` and `menu:Transport` both use Alt+T. Inside `dock:dockGenerators`, the local Alt+E export shortcut shadows the Alt+E mnemonic of `menu:Edit` while that panel has focus. The View menu actions have no mnemonics. *Resolved by MG-527:* Transport now uses Alt+N, the export shortcut is now `shortcut:dock:dockGenerators/Alt+X`, and every View command has an access key ([keyboard.md](keyboard.md)).
- **G3 Commands without shortcuts.** These include `action:actionMakeVariations`, `action:actionExportBundle`, `action:actionExportProductionMidi` and `action:actionExtensions`. No dock has a focus shortcut.
- **G4 Quit shortcut.** On this Windows host the standard Quit key resolves to the "Exit" key sequence (`action:actionQuit`), not a commonly typed chord. Users rely on Alt+F4 from the window manager. *Resolved by MG-527:* Quit is Ctrl+Q.
- **G5 Internal names.** 29 of 179 controls have no object name (for example `control:dockLibrary/QLineEdit:Search library`, `control:dockQuality/QTableWidget:Metrics`, `control:dockJobs/QTableWidget:Jobs`). Their ids depend on visible text, and automation cannot address them stably. Every inventoried control has a visible text or an accessible name.
- **G6 Single-layer piano roll.** `control:central/pianoRoll` edits one track at a time, chosen in `control:dockTracks/trackPanel`. Other tracks are not shown (autocreator section 2).
- **G7 Persistence feedback.** No header shows saved or dirty state; the only sign is the title asterisk. The recovery journal is checked only at startup (`dialog:QMessageBox:Recover`). There is no history, branch or version view.
- **G8 Progress and agents.** Status lives in `dock:dockJobs`, `control:dockComposerSession/sessionLog` and `control:dockComposerSession/sessionFindings`. No per-role progress map or provenance is shown.
- **G9 Space as Play.** `action:actionPlay` uses Space window-wide. By Qt's shortcut-override rules a focused text field consumes Space, so Space does not toggle playback while typing (rule from Qt behaviour; not exercised by a test here).
- **G10 Dense right-hand stack.** Seven tabbed docks share one area. The workbench's later tabs are hidden at start (for example `control:dockComposerWorkbench/wbApprove`), and the dock title bar does not show which tab is active.
- **G11 Modal dialog sites reachable only from panels.** For example `dialog:QFileDialog:Export evaluation`, `dialog:QFileDialog:Load key file` and `dialog:QFileDialog:SoundFont`. They have no menu equivalent.

## Owner blockers

None. The optional owner walkthrough of the real desktop window (compare it with these captures, check the
saved-layout size) is separate validation and has not been performed.
