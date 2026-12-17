# Data model: MG-3621

- **Case**: `id` = `<fixture>:original` or `<fixture>:<NN>:<kind>`, `dialect` (funk | industrial), `data` (bytes).
- **Leg row**: {native, cli, stdio, stdio_legacy} -> canonical result or an error form (ERROR, EXIT, RPC, TOOL, NO REPLY, MISSING).
- **Failure record** (contracts/failure-record.md): schema mg.differential.failure/1.
- **Store title**: `current.json` pointer with hashes; generations switch only through publish; recover refuses torn pointers.
- **Memory entry**: {value, digest}; damaged -> recompute -> atomic replace -> repaired += 1.
- **Quarantine entry**: {proof, manifest, reason}, appended once per distinct entry; evidence kept.
