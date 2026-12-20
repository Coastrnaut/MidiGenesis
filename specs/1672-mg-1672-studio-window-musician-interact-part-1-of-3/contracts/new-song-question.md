# Contract: File > New on unsaved changes

`void MainWindow::setNewSongDecider(std::function<int()> f)`: replaces the question (0 Save, 1 Discard, 2 Cancel; other
values = Cancel). Asked only when the song has unsaved changes and is not in a song workspace.

| Answer | Result |
|--------|--------|
| Save, save succeeds | changes written to the project file; empty new song |
| Save, save cancelled or failed | nothing changes; status "Nothing changed: the song is as it was." |
| Discard | empty new song; Undo brings the earlier song back |
| Cancel / closed | nothing changes; status "Nothing changed: the song is as it was." |

Default box: object name `newSongUnsavedBox`, text "The song has unsaved changes.", buttons Save (default), Discard,
Cancel (Escape).
