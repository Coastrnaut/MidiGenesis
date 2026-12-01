# Contract: auxiliary windows (MG-405)

| Command | Menu | Result |
|---|---|---|
| `actionOpenEditorWindow` | View > Undocked views > Editor window | opens an editor window (slot 1 or 2); `shell.aux.limit` with a status message when two are open |
| `actionOpenAnalysisWindow` | View > Undocked views > Analysis window | same for analysis |

Window object names: `auxEditorWindow`, `auxAnalysisWindow` (the slot number is in the window title). Menu: View > Undocked views (`menuUndockedViews`) > Editor window, Analysis window.
Invariant: closing a window calls nothing on the transport, the jobs or the document.
