# Contract: responsive layout (MG-402)

## Commands (shared dispatcher, View > Panel areas)

| Command | Label | Key | Result |
|---|---|---|---|
| `actionFoldLeft` | Fold left panels | Ctrl+F7 | fold the left area (user); again: unfold it with the same panels |
| `actionFoldRight` | Fold right panels | Ctrl+F8 | same for the right area |
| `actionFoldBottom` | Fold bottom panels | Ctrl+F9 | same for the bottom area |
| `actionFocusEditor` | Focus on editor | Ctrl+F11 | fold all three when any is unfolded; otherwise unfold all user folds |

Checked state follows the fold state. None changes the song, transport or a panel's content.

## Critical controls at 1280x720 (`mg::shell::criticalControls`)

Header (every workspace): `headerSong`, `headerRevision`, `headerSaveState` (MG-397 project header), `workspaceTabs`,
`levelToggle`, `transportToStart`, `transportPlay`, `transportStop`, `transportLoop`, `transportSeek`,
`transportPosition`. The MG-401 command palette has no header control (Ctrl+K and Tools menu only). Secondary header
text (`headerSong`, `headerBranch`, `headerRevision`, `headerDrafts`, `headerProviders`, `transportTempo`,
`transportKey`, `transportMeter`, `transportState`) may elide; the position and the save state never elide. Pages: Compose: the brief field and the create button of
`composePage`; Edit: `editViews`, the layered roll; Arrange: the arrangement timeline; Analyze:
`analyzeShowQuality`, `analyzeShowEvaluation`; History: `historyUndo`, `historyRedo`, `historyList`.

A critical control passes when it is visible, its rectangle lies inside the window, and the MG-534 clip scan reports
nothing for it.

## Settings (view preferences)

`shell/fold/<workspace>/<level>` (fold text, data model), `shell/editSplitter/<level>` (splitter state).
