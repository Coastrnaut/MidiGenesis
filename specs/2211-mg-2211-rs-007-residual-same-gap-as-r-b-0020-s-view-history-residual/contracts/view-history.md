# Contract: view history (MG-2211)

| Command | Menu | Key | Status line |
|---|---|---|---|
| `actionViewBack` | View > Go > Previous view | Alt+Left | "Previous view." or "There is no earlier view." |
| `actionViewForward` | View > Go > Next view | Alt+Right | "Next view." or "There is no later view." |

Restored: active track (when it still exists), horizontal zoom, row height, scroll position. Not touched: song,
selection, playback, undo, workspace page, panels, track visibility. Emptied when a song is loaded or a project opened.

The two commands belong to the Professional level, like Follow playhead and the panel commands of the View menu.
