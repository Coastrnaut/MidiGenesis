# Data Model: MG-3800

**Egress capture** (`mg.evidence.egress_capture/2`), a JSON object:

| Field | Rule |
|---|---|
| `schema` | `mg.evidence.egress_capture/2` |
| `run` | text, not empty: the name of the run folder, without its path |
| `stage`, `cell` | text, not empty |
| `attempt` | whole number from 1 |
| `transport_attempts`, `network_objects`, `host_lookups` | whole numbers from 0, as in version 1 |

**Attempt event** (`mg.evidence.attempt/1`): unchanged. `capture_sha256` is the hash of the capture file.

An attempt is the triple stage, cell, attempt number within one ledger.
