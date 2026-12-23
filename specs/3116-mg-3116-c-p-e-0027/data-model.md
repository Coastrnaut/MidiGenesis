# Data Model: MG-3116

No new data. Read: LibraryEntry (state ambiguous, otherPaths, locations) and LocationFacts {path, versions, branches,
interrupted} from library_index.h; per-folder truth from `midigenesis_ws history --json` (revision count) and
`info --json` (identity, branches).
