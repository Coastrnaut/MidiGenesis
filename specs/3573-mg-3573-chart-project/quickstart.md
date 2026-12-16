# Quickstart: MG-3573

1. Create a workspace (memory store in tests), `importChart(svc, "main", text, Dialect::Industrial, "claude-opus-5-5", caller)`.
2. Pick a placement id of a pattern used twice; `setPlacementOption(text, dialect, id, "up", 2)`; `commitChartEdit`.
3. Reopen (`WorkspaceService::open` on the same store); compare head text and hash; `compileChart(text)` for MIDI.
4. Undo with `restore(..., ChangeKind::Undo, ...)`; head content hash equals the import's.
5. Full test run only: `ctest -R ^core\.chart_project$`.
