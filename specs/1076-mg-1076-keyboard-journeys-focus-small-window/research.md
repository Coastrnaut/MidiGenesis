# Research: Keyboard journeys, focus, small window and large font (MG-1076)

## R1 State-dependent critical controls
- **Decision**: keep `criticalControls(w)` for controls visible in every state (adds `developImport`,
  `developAccompany` for Compose) and add `stateCriticalControls(Workspace)` returning {control, state} pairs:
  (`simpleExportMidi`, "song_created"), (`developAccept`, "proposal_pending"), (`developLockHook`, "idea_imported").
- **Rationale**: the MG-402 test requires every `criticalControls` entry to be visible in a fresh window; Export MIDI
  and Accept are hidden until their state exists, so they need their own table checked after the state is reached.
  This refines spec FR-005 (checked in the checklist review).
- **Alternatives**: making the buttons always visible but disabled (contradicts MG-1074's "visible iff available").

## R2 Focus recovery mechanism
- **Decision**: `FocusRecovery` (QObject) installed by `StudioShell` on the window: listens to
  `QApplication::focusChanged` and to Hide/EnabledChange events of the current focus widget (event filter moved with
  focus). When the window is the active window, no modal dialog is open, and the focus widget becomes null, hidden or
  disabled, it posts (queued) a recovery: the current page's visible enabled default button, else the next visible
  enabled control after the lost one in `FocusNavigator::tabSequence()` restricted to the page, else the page's centre
  editor. Workspace switch: the shell focuses the page's first Tab control after the switch. Fold: the shell's fold
  command moves focus to the centre editor when the focus widget is inside the folded area. Dialog close: Qt returns
  focus to the previous widget; the guard only repairs when that widget is gone.
- **Rationale**: one place for the rule; queued so state changes finish first.

## R3 Text size in layout cells
- **Decision**: set the MG-535 preference (QSettings `ui/textScale` = 100/150/200) before building each window (as
  `test_text_scale` does), then resize to 1280 x 720 and wait for `StudioShell::fitPending()` to clear.
- **Rationale**: same mechanism a person uses; no new code path.

## R4 Clip and scroll check
- **Decision**: reuse the MG-402 test's checks (visible, inside the window rect, MG-534 clip scan); a control inside a
  QScrollArea passes if `ensureWidgetVisible` after focus leaves it fully inside the viewport.

## R5 Report
- **Decision**: `midigenesis.access_report/1` (contracts/access-report.md) written by the test at `MG_ACCESS_REPORT`;
  includes `font` {family, point_size} per text size, `out_of_scope`: ["windows smaller than 1280x720"],
  `assistive_technology` and `manual_review` "not evaluated".
