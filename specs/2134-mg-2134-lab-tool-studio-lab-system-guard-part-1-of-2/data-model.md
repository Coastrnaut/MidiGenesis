# Data Model: The frozen checks Q1-Q8 score a planted song file

| Entity | Fields |
|---|---|
| Song folder | `export/`, `log.tsv`, `receipt.tsv`, `table.tsv`; layout in [contracts/song-folder.md](contracts/song-folder.md) |
| Song table | tempo, conductor track, meta types expected besides the usual eight, roles, drum notes, sections, required roles per section; none has a default |
| Role | name, track, channel 1-16, lowest and highest pitch; the drum role has a note list instead |
| Answer | per row a list of faults (none means 1), and reports that never change a verdict |
| Planted song | name, tested row, eight expected verdicts, the change to the good song |
