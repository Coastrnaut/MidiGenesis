# Contract: applying a walk when a lock or a read-only song is in the way

| State of the song | Every change accepted | Some accepted |
|---|---|---|
| The walk is up to date; it changes locked notes | `ws.service.locked` ("alters locked material") | `review.walk.revalidate`, message with `ingest.lock` |
| The walk is up to date; the proposal would take a lock away | `ws.service.locked` ("lock_change") | not possible: the accepted part is put on the locked song |
| The lock was set after the walk was started | `ws.service.stale` | `ws.service.stale` |
| Open for reading only | `ws.service.read_only` | `ws.service.read_only`; if an accepted part breaks a lock, `review.walk.revalidate` first (FR-003) |
| A lock elsewhere, the walk is up to date | applied | applied |

In every refused case the song's newest version and the number of stored events are the same as before.
