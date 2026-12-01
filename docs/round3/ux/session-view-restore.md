# Session view restore (MG-404)

The Studio 2.0 shell remembers how you left each song and shows it that way when the song is opened again:

| Kept | Notes |
|---|---|
| Workspace and level | Overrides the per-user last workspace (MG-393) for this song |
| Piano-roll time zoom, row height and scroll | Scroll clamped to the roll's bounds in a window of another size |
| Hidden tracks and the active track | Tracks that no longer exist are dropped; a view never hides every track |
| Context inspector open or closed | |

Where it is kept:

- **Song workspace**: in the workspace's view preferences, one entry per branch (`branch:<id>`, key `shell.view`).
  Saving the view writes that entry only: no version, no history entry, no change to the save state. A window that
  opened the song read-only (another window holds it) restores the view but never writes it.
- **.mgproj file**: in your per-user settings, under a key made from a hash of the file's path (the path itself is not
  stored). Another file keeps its own view; an untitled song keeps none.

The view is saved about one second after the last change and when the window closes. A saved view that cannot be read
(damaged, too large or from a newer version) is ignored with a status message and the current view stays.

Evidence: CTest `core.shell_view_session` (view text round trip of 200 views, 13 damaged texts refused, reconcile,
per-branch view preferences, 50 saves without a revision, event or head change, read-only refusal) and
`test_session_view_restore` (on-disk workspace reopen, head sequence and history length unchanged, file projects,
damaged view, read-only second window, missing tracks). Logs: `.autonomy/evidence/MG-404/`.
