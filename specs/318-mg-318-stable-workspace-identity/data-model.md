# Data Model: MG-318 Stable workspace identity

| Entity | Fields | Rules |
|---|---|---|
| IdKind | Workspace(wsp), Branch(brn), Revision(rev), Session(ses), Task(tsk), Attempt(att), Candidate(cnd), Proposal(prp), Decision(dec), Event(evt), Checkpoint(chk) | prefix is 3 lowercase letters + `_` |
| Uuid | 16 bytes | version nibble 7, variant bits 10, not nil, not max |
| Id<K> | Uuid; default-constructed = null (not valid for storage) | text `<prefix>_<uuid>` (40 chars); total order = byte order; equality = byte equality |
| UtcTime | int64 ms since epoch | 0 <= ms <= 253402300799999 (9999-12-31T23:59:59.999Z) |
| IdGenerator | clock (returns UtcTime ms), random (fills 10 bytes, returns false on failure), last Uuid | strictly increasing output; thread-safe |
| ProjectIdentity | id: WorkspaceId, createdAt: UtcTime, title: string | title 1..256 bytes, no control characters; JSON `{"createdAt":"...","id":"wsp_...","schema":"mg.workspace.identity/1","title":"..."}` |
| Score stamp | metadata["workspace.projectId"] = WorkspaceId text | absent = no identity; malformed = error |

Error codes: `ws.id.length`, `ws.id.prefix`, `ws.id.kind`, `ws.id.syntax`, `ws.id.nil`, `ws.id.version`,
`ws.id.variant`, `ws.id.random_unavailable`, `ws.time.syntax`, `ws.time.offset`, `ws.time.range`,
`ws.identity.schema`, `ws.identity.title`.
