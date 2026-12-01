# Multiple windows and monitors (MG-405)

View > Undocked views opens another view of the open song in its own window, for example on a second monitor:

- **Editor window**: a layered piano roll with its keyboard. It edits the same song as the main window (every gesture
  is one undo step, with the same lock and stale-revision checks), shares the selection and the transport, and starts
  with the main roll's track layers and the current theme. Zoom and scroll are its own.
- **Analysis window**: a summary of the current revision (tracks, notes, bars) that follows every change.

At most two windows of each kind are open at a time (a third is refused with a status message). Windows close with
the main window and come back at their last place; a place on a monitor that is no longer connected is moved onto a
monitor that is (the one the window overlapped most, else the primary one), keeping its size where it fits.

Closing a window closes that view only: playback, running AI work, pending saves, the song, its revision and its undo
history stay as they were, and edits made in the window are already part of the song.

Keyboard: Alt+V, U, E (editor) and Alt+V, U, A (analysis), or the command palette; Alt+Tab moves between windows and
Alt+F4 closes one.

Evidence: CTest `core.shell_aux_windows` (window slots and limits, 10-row placement table) and `test_aux_windows`
(edit in an editor window is one undo step seen by the main window and a second editor window; analysis follows 5
revisions; 10 open/edit/close cycles during logical playback keep the transport state, a running job, the save state, revision, notes and undo; the
views are detached on close; limit message; placement restored; windows close with the main window; read-only
workspace refuses edits). Logs: `.autonomy/evidence/MG-405/`. Real multi-monitor placement is owner-pending.
