# Data model: MG-4946

Nothing new is stored. Facts read from an older song:

| Fact | Rule |
|---|---|
| identity, title | from the one song record; none: the song is unreadable |
| versions, branches | the number of all stored ones |
| position | the highest version number; 0 without a version |
| last change | the newest version's time; empty without a version |
