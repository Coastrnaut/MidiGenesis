# Data model: MG-1083h
- Pinned migration: version (1..10), sha256 (64 hex) of the LF-normalised DDL text.
- Fixture report: {"revisions": int, "branches": int, "checkpoints": int, "mergeParents": int, ...} (last stdout line).
- Assertion map row: old line, old check message, new id WSO-<line>, kind (exact | pinned-constant).
