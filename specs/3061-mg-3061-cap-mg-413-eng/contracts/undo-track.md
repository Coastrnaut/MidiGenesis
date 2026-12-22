# Contract: Undo after a track switch (MG-3061)

Keys (unchanged): Alt+Down / Alt+Up switch the active shown track in the roll; Ctrl+Z / Edit > Undo undo one song edit;
Ctrl+Y or Ctrl+Shift+Z / Edit > Redo redo it.

| Step | Song | Active track |
|------|------|--------------|
| start | S0 | B |
| drag a B note | S1 ≠ S0 | B |
| Alt+Down | S1 | C |
| Undo | S0 | C (no active-track change reported) |
| Redo | S1 | C |

Planted runs the oracle must refuse: Undo leaves active B; Undo leaves the song at S1.
