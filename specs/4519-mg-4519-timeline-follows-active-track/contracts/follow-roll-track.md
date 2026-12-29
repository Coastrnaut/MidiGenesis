# Contract: the shared selection follows a roll move

1. A move by the person (Alt+Up/Down in either roll of the main window, Alt+Left/Right, opening a finding) applies the
   table of data-model.md to the shared selection.
2. The timeline marks the active track, the Tracks panel's current row is it, and the inspector's track fields and buttons
   act on it, before the next event is handled.
3. Every other way in which a roll's track changes keeps its own rule and doesn't pass through point 1 (src/gui/studio_shell.cpp unless
   another file is named):

   | What changes the roll's track | Roll | Shared selection |
   |---|---|---|
   | A track activated in the Tracks panel | both | that track is selected |
   | A lane clicked in either timeline | layered | set by the timeline itself (one track, or one more with Ctrl) |
   | A motif's place chosen in the motif lane (MG-2967) | layered | its track and its range are selected |
   | A song opened, or a first track added to an empty song | both: the first track, while the roll has none | stays |
   | The active track removed, by an edit, Undo or another version (`TrackLayerModel::reconcile`, src/pianoroll/layers.cpp) | layered: a shown, editable track, or none | only drops the removed track |
   | The active track hidden in the Track manager (MG-4126) | layered: the next shown track | stays |
   | The view of a song restored when it is opened (MG-404) | layered: the stored track | stays |
   | A second editor window opened (src/gui/aux_window.cpp) | only that window's roll: the main roll's track | stays |
4. A second editor window's move changes only that window.
5. No move adds an undo step or a version, and no new text is shown.
