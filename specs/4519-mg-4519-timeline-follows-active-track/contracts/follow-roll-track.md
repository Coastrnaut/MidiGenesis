# Contract: the shared selection follows a roll move

1. A move by the person (Alt+Up/Down in either roll of the main window, Alt+Left/Right, opening a finding) applies the
   table of data-model.md to the shared selection.
2. The timeline marks the active track, the Tracks panel's current row is it, and the inspector's track fields and buttons
   act on it, before the next event is handled.
3. Opening a song, the Tracks panel's activation and the timelines' activation keep their own rules; they do not pass
   through point 1.
4. A second editor window's move changes only that window.
5. No move adds an undo step or a version, and no new text is shown.
