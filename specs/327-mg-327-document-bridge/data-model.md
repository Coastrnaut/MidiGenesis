# Data model: MG-327 Document bridge

No schema change. In-memory entities only.

| Entity | Fields | Rules |
|---|---|---|
| DocumentBridge | service (non-owning), branch name, head `Snapshot`, undo `vector<RevisionId>`, redo `vector<RevisionId>`, lastError | head replaced only after success; undo/redo bounded to 200; redo cleared by edit/approve/commitEnvelope |
| Edit request | edited `Composition`, label (<= 2000 bytes, used as reason) | kind = lock_change iff lock summary differs from head, else manual_edit; attached plan becomes detached with reason "manual edit: <label>" |
| Approval request | proposed `Composition`, base token text, label | kind approval; actor person; base token parsed (`RevisionToken::parse`) - malformed refused `ws.bridge.token` |
| Legacy token | `legacy-<n>`, n increments on every change in legacy StudioDocument | only compared for equality |

State transitions of the head: `observed(T)` -> commit ok -> `observed(T')`; commit refused -> unchanged; `refresh()`
-> `observed(current head)`.
