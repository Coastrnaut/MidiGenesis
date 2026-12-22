# Data Model: MG-3494

## RestoreDifference (in memory, not stored)
- `action`: undo | redo | reject (undo/redo given by the caller; the store does not tell them apart here)
- `before`, `after`: revision ids (undo/redo) or "base" / "proposal <id>" (reject)
- `applied`: true for undo/redo, false for reject
- `added`, `removed`, `changed`: note ids, each sorted ascending, disjoint
- Rule: a proposal whose result equals its base -> all three lists empty.
