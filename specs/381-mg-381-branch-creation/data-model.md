# Data model: MG-381 Branch creation

No new table. A creation adds:

| Record | Fields |
|---|---|
| branches row | id, name (1..128 bytes, no control characters, unique ignoring ASCII case), kind (draft or alternative), head = fork point = source version, archived = 0, created_at |
| `branch.created` event (subject = new branch id) | actor, branch, from (source version), kind, envelope_hash (source content identity), source: {branch, token} when created from a branch head, {version_name} when created from a named version, {} for a version id |

Invariants: no blob, version, head or name changes; the new branch's undo state is empty (MG-379); the graph stays
intact (MG-377: chain of the new branch ends at its fork point).
