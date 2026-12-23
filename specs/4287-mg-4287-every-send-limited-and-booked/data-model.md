# Data model: MG-4287

No new table and no new field.

## Entry in the song's cost record (existing)

| Request | Role in the entry |
|---|---|
| Provider studio, Check status | `status_check` (new) |
| Models panel, Test connection | `connection_test` (new) |
| Composer session | the role that asked (MG-833: the request carries its role); `composer_session` only for a request without one, as before |

Life of an entry, as before: reserved at the highest possible cost, marked as sent, completed with the reported use. An entry left
open by a crash is marked uncertain at the next start and stays charged.

## Kept counts (in memory, from the opening of the window)

| Page | Counts | Starts again |
|---|---|---|
| Composer session with Claude; with a local model | requests, tokens, cost of all runs | when the window is opened again |
| Test connection | requests, tokens, cost of all tests | when the window is opened again |
| Check status and batch | as before | when the window is opened again |
