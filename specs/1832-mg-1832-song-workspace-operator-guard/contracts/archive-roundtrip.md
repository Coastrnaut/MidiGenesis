# Contract (unchanged on main, checked by this feature)

| Archive manifest | Import result |
|------------------|---------------|
| `schemaVersion` in 1..current | imported; schema version kept; head hashes equal the source |
| `schemaVersion` missing | `ws.archive.manifest`, nothing created |
| `schemaVersion` 0 | `ws.archive.manifest`, nothing created |
| `schemaVersion` above current | `ws.restore.schema`, nothing created |
