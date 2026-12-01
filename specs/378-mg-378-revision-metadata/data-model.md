# Data model: MG-378 Revision metadata

No new table. `revision.committed` event payload (canonical JSON, sorted keys), new keys marked *:

| Key | Type | Rule |
|---|---|---|
| actor | string | Actor label, equals revisions.author |
| branch | string | branch id, equals revisions.branch_id |
| kind | string | operation (changeKindName) |
| revision, sequence | string, int | the version |
| meta* | int | 1 = this payload carries full metadata |
| author_type* | string | user / agent / system |
| role* | string | agents only, else "" |
| base_revision* | string | first parent id |
| base_hash* | string | first parent's envelope hash |
| result_hash* | string | the version's envelope hash |
| merge_parents* | array of string | parents 1..7 |
| target* | string or null | restore/undo/redo: the restored version |
| provider* | object or null | {"profile": 1..64 [A-Za-z0-9._:-], "model": 1..128 printable, no space/@/backslash} |

`RevisionMetadata` (service.h): revision, sequence, branch, authorType (ActorKind), role, author, operation
(`create` or a change kind name), baseRevision?, baseHash?, resultHash, mergeParents, target?, scope, rationale,
provider? (ProviderRef), createdAt, recorded (bool).

Validation: a provider is refused (`ws.service.provider`) for kinds other than agent_patch/approval, for empty or
over-long values, characters outside the rules, and values starting with `sk-` (case-insensitive) or containing `@`.
