# Data Model: MG-326 Read models

| Entity | Fields | Rules |
|---|---|---|
| ReadModel | workspace, branch (record), revision, sequence, token, envelope, tracks[], totalNotes, publishedAt | immutable; envelope hash == token.contentHash |
| TrackSummary | id, name, role, channel, notes, locked, muted | derived from envelope.score |
| ReadModelPublisher | branch name -> current ReadModelPtr; subscribers (id -> callback) | publish forward-only by sequence per branch |
| RenderTicket | branch, token | accept iff current token for branch == token |
| PublishOutcome | bool | false when older/equal sequence or null model |

Not persisted; rebuilt from the store.
