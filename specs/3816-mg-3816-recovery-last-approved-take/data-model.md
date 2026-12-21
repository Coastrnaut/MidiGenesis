# Data model: MG-3816

Nothing is stored. In memory:

| Entity | Fields | Rules |
|---|---|---|
| Approved take | version id, version number, label, time of approval, found yes/no, versions searched | newest first; at most 1000 versions searched |
| Difference | note diff (added, removed, changed, lines), other kinds of change | other kinds in the order tracks, chords, sections, constraints, locks, plan, song settings, note details |
