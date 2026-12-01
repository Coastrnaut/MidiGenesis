# Contract: focus traversal (GUI layer)

- `FocusNavigator::regions()`: ordered visible regions (see data-model.md). The default layout is `dockTracks, timeline, pianoRoll, dockChords, dockLibrary, dockJobs`.
- `focusNextPrev(next)`: moves to the neighbour in `tabSequence()` and wraps around. It returns false, leaving Qt's own behaviour in charge, when the focus widget is not in the sequence, for example inside a floating dock.
- `focusRegion(delta)`: focuses the first target of the region `delta` steps away from the current one. With no current region, it focuses the first region. It wraps around and returns false when there are no regions.
- `normalizeTabKeys(root)`: sets every QPlainTextEdit and QTextEdit to Tab-moves-focus, and turns off Tab key navigation in every QAbstractItemView. It is idempotent.
- Window commands: `actionNextPanel` (F6) and `actionPreviousPanel` (Shift+F6) in View, both in the MG-527 action map.
- Canvases: `TimelineWidget` and `PianoRollWidget` draw a 2 px `QPalette::Highlight` outline while `hasFocus()`.
