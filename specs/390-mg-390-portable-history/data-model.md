# Data model: MG-390 Portable history

No schema change. `mg.backup/1` manifest snapshot summary gains an optional member:

```json
"history": {
  "schema": "mg.history/1",
  "branches": [{"id", "name", "kind", "head", "forked_from", "archived"}],
  "revisions": [{"id", "sequence", "branch", "parents": [...], "envelope", "score", "plan", "constraints", "locks", "author"}],
  "names": [{"name", "revision"}],
  "removed_sequences": [n, ...],
  "objects": ["<hash>", ...],
  "digest": "<sha256 of the canonical JSON without digest>"
}
```

Ordering: branches by id, revisions by sequence, names by name, removed sequences ascending, objects sorted. Empty
strings for absent head/fork/plan.
