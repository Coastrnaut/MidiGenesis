# Research: MG-1522

## R1 Tab walk
- Decision: show the dialog (offscreen), give focus to the first check box, then send Tab with QTest::keyClick to the
  focused widget up to 40 times, recording each focus widget's object name until focus comes back to the start.
  Focusable controls are the dialog's descendants whose focus policy includes Tab focus and that are visible and
  enabled: 7 check boxes, folder, Browse, name, plan list, loss list, Export, Close = 14.
- Rationale: it is the person's route; QWidget::focusNextChild is what Tab does.
- Alternative: reading the tab-order chain with nextInFocusChain (does not prove key handling); rejected.

## R2 Completing the export with keys
- Decision: focus the folder field, select all (Ctrl+A), type the folder with QTest::keyClicks, then Alt+E (the
  "&Export" mnemonic). The confirmation is not shown (empty folder). Check `<folder>/<name>/<name>.mid` exists and
  the status starts "Exported ".
- Note: the name field is filled from the song title by prepare().

## R3 Naming scan
- Decision: `namingDefects(dialog)` after show(); expect an empty list. Contrast 1: clear `exportExcludeMuted`'s text
  and accessible name; the scan must report a defect whose path names `exportExcludeMuted`. Contrast 2: set
  `exportBrowse` to Qt::NoFocus; the Tab walk must miss `exportBrowse` and the test's reachability check must name it.
