# Contract: the order of an approval in a composer session

## `CompositionState::checkApproval(const Approval& approval) const`

Returns no error when `approve(approval)` would commit now, otherwise the same error code and text as `approve`
(`orch.state.unknown_pending`, `not_pending`, `bad_approval`, `stale`, `limit`). Changes nothing, also not the state of an
outdated change.

## Steps of an approval

| Step | Refused by | Text | State afterwards |
|---|---|---|---|
| 1. the song is still the one the session was prepared on | `ws.service.stale` | "Not applied: … review again" (as before) | row waits |
| 2. the session can take it | the codes above | "Not applied: `code` `text`." | as `approve` left it before |
| 3. the song takes it (lock rule, save) | e.g. `ws.service.locked`, `ws.store.io` | "Not applied: `code` `text`" | row waits, session copy unchanged |
| 4. the session records it | - | "Approved …" | `applied`; the other rows are prepared anew as before |
| 4a. it cannot (not expected) | the codes of step 2 | "The change is in the song (undo is available), but the session could not record it: `code` `text`." | the song has the change; the next approval is refused by step 1 |

An AI change gives one notice per attempt, "applied" or "not applied". No step sends a request to a provider.
