# Data model: MG-3938

Nothing is stored in addition.

| Field | Type | Default | Set by | Read by |
|---|---|---|---|---|
| `ChangeRequest::listeningAids` | `Strict` or `Allowed` | `Strict` | `DocumentBridge` | `WorkspaceService::prepare` |
| setting of `DocumentBridge` | the same | `Strict` | `StudioDocument` | its edits, undo, redo, restore; `StudioDocument::locksAllow` |
| `AsyncStoreJob::listeningAids` | the same | `Strict` | `EditAutosave` | `storeEdit` on the writer thread |

`Allowed` has an effect only when caller, program and kind allow it (contract). Otherwise the strict comparison is used; the request is
not refused for carrying it.
