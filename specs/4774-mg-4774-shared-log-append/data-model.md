# Data Model: MG-4774

No format changes. A log is a list of lines, each closed by one line end.

| State of the last line | What the next append writes |
|---|---|
| no file, or an empty file | the line and a line end |
| closed by a line end | the line and a line end |
| without a line end (cut off, or whole and lacking only its line end) | a line end, the line, a line end |

The cut-off text stays as it is. A reader sees it as one line of its own.
