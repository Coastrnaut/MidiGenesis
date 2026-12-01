# Contract: workspace switcher (MG-393)

| Input | Command | Result |
|---|---|---|
| Click tab i | `actionWorkspace<Name>` (source button) | page i shown, tab i selected, menu entry checked, status "Workspace: <Name> (i of 5)" |
| Ctrl+1..Ctrl+5 | same (source shortcut) | same |
| View > Workspaces > <Name> | same (source menu) | same |
| Same workspace again | same | no notification, no settings write |

Invariants after any switch: song text, revision token, shared selection serial, transport object, play state and
position (non-decreasing while playing) unchanged; every workspace page has read the current revision.
Startup: `shell/workspace` restored before any save; unknown -> Compose + "The saved workspace was not recognised;
showing Compose." Settings never enter the song.
