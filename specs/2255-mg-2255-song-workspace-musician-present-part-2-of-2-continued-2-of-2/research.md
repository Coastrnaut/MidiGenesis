# Research: MG-2255 AC-1

- Decision: page with a new bounded read (`historyFrom`) rather than raising the 1,000 cap. Rationale: keeps every read
  bounded (workspace rule: bounded reads, limits checked). Alternative: unbounded read (memory and time unbounded).
- Decision: default `historyEntries()` to all. Rationale: the restore dialog and journeys call it without a limit and
  mean "the history"; callers that want the newest one pass 1. Alternative: a new method (two meanings to keep in sync).
- Decision: page start = first parent of the last entry of the previous page; stop when it has no parent.
