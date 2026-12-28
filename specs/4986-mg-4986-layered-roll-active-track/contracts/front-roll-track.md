# Contract: the active track of the roll in front

1. `StudioShell::frontRollTrack()` returns the active track of the shown roll tab; for another tab, of the roll tab shown
   last; 0 when that roll has no active track.
2. `MainWindow::activeTrackInFront()` returns the shell's answer, or the single-track roll's track without a shell.
3. Record arm, Regenerate selection, Mark hook, the extension command, Private parts and Merge take their track from (2) at
   the moment they start, and only from there.
4. With the single-track tab in front, results are byte for byte those of today (status texts, proposals, dialogs).
5. No new text is shown.
