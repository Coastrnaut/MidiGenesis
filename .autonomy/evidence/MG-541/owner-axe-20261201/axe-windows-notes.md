# MG-540 / MG-541 automated accessibility scan (Axe.Windows CLI): evidence notes

Run on 2026-12-01 by the owner-validation automation agent on the developer host (Windows 11 Pro 10.0.26300) inside
a Remote Desktop session. The studio ran on the real windows platform plugin (not offscreen), Release build at commit
5a4e4701.

## Owner approval (verbatim, given in chat on 2026-12-01)

- Downloads approved: "Axe.Windows CLI" (approved together with "MusicXML 4.0 XSDs" and "loopMIDI"; REAPER was declined).

## Tool

| Item | Value |
|---|---|
| URL | https://github.com/microsoft/axe-windows/releases/download/v2.4.2/AxeWindowsCLI-2.4.2.zip |
| Version | Axe.Windows CLI 2.4.2 (latest release, 2024-11-01) |
| Size / SHA-256 | 34751526 bytes / aeca43f41c89b3ffb1db84011539e609ecd7cb3badd6e78fada2ada327d10a64 |
| Rules list | axe-windows-rules-2.4.2.md, 31107 bytes, SHA-256 85b7d7b02de0b6f200e745c51b98c360e34ee6112b6675a44553b3b42af33daf |
| Signature | AxeWindowsCLI.exe Authenticode valid, signer Microsoft Corporation |

The ZIP was extracted into its own empty folder outside the repository and was not committed. The scans used
`AxeWindowsCLI.exe --processid <pid> --alwayssavetestfile --verbosity verbose`, about 10 s after start, with
the window as it opens (no project, no interaction). The app settings key (HKCU\Software\MidiGenesis) was exported
before the scans and restored afterwards.

## Results (raw console output: axe-default-shell-console.txt, axe-classic-shell-console.txt)

| Shell | Errors | Rule | Elements |
|---|---|---|---|
| Studio 2.0 (default) | 5 | "An element of the given ControlType must not support the Invoke pattern" | the 5 workspace tabs (Compose, Edit, Arrange, Analyze, History), TabItem |
| Classic (`--shell=classic`) | 35 | same Invoke rule | 23 dock tabs (TabItem) |
| | | "An on-screen element must not have a null BoundingRectangle property" | 12 unnamed Pane children, one per table (Track controls, Chord editor, Metrics, Candidates, Model manifest entries, Strategies, Candidate A/B comparison, Proposed changes, Role findings, Track mixer strips, Jobs, Library results) |

No other rule failed: names, name lengths, keyboard focusability, control-type and structure rules, and the
other rules in the 2.4.2 list found nothing. The .a11ytest result files were kept locally and not committed,
because they contain screenshots. Their SHA-256: default e15cfa68cb6ce6a69119d1d1b9a6dbc2d4f25fe7772586272001f336e3bd062a,
classic 4197ffe11d1d77035aa600a7646fb7a8ca040b134c9e52a40245bb85a421547f.

## Analysis (not fixed; the cause is in Qt's UI Automation bridge, not in app code)

- TabItem + Invoke (40 findings, both shells): Qt's Windows UIA provider (qwindows.dll) adds the Invoke pattern to
  every QTabBar page tab because the tab has a "press" action, on top of SelectionItem. The app has no code that
  adds the pattern. Removing it would mean replacing Qt's accessible tab interface; this was not done. Effect: a
  screen reader may announce tabs as invokable as well as selectable. Selecting a tab still works.
- Null BoundingRectangle (12 findings, classic shell): checked with System.Windows.Automation on a fresh classic
  window. The flagged element is the first child of each QTableView, before the column headers: Qt's table
  corner cell. These tables hide their vertical header, so the corner cell has an empty rectangle, but Qt still
  exposes it as on-screen. It has no content and cannot receive focus.
- Neither finding is a missing name, an unreachable control or a keyboard trap. They are recorded as framework-level
  findings for the owner's FastPass review and are not claimed as passes.

## Not covered (still owner-pending)

- This is automated rule scanning only. The Narrator listening journeys NR1-NR5, high contrast HC1-HC3
  (docs/round3/evaluation/accessibility-review.md), the keyboard-only pass and the Accessibility Insights FastPass
  tab-stop step (docs/round3/ux/accessibility-gate.md) were not performed. No speech output was heard or judged.
- Only the initial windows of each shell were scanned: not dialogs, not other workspaces' content, not a loaded song.
