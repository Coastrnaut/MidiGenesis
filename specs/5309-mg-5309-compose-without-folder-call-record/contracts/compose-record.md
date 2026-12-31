# Contract: the record of Compose requests of songs without a song folder

## ComposeRecord (mg_gui, src/gui/compose_record.h)

One object per studio window. Its calls may come from the window's thread and from a job's thread; every call opens its own connection.

- `look()`: the state of the table in data-model.md, with the file it is about. Reads only; makes nothing. Damaged is a closed list there; every error
  that isn't
  on it is "not usable now". Damage that shows only when the rows are read or written (`ws.store.corrupt`) counts as damaged too, in every call below.
- `ready()`: ok when a request could be entered now: first time or usable, and the folder can be written. Otherwise the refusal text.
- `port(record-only limits)`: the port for `ProviderChainOptions::persistentBudget`; the window adds the span and `countFrom`. The port
  1. looks at the record before every call and refuses each state but "first time" and "usable";
  2. at the first reservation takes the window's lock. If this is the first time, it takes the record lock (`ProjectLock` on `compose-calls`), looks
  again and begins
     the store. It then opens the period and writes the sign. The order is lock, store, period, sign, row; a free row (MG-4878, ruling 596) leaves out the sign;
  3. after that first reservation never begins a store again: a store that is gone is an error. If another studio has replaced the record meanwhile,
  the window's
     period is opened in the new one before its next row;
  4. holds the window's lock from the first entry until the window and its last job have ended, and never gives it back between two jobs. Both the
     `ComposeRecord` of the window and every port own it together.
- `unfinished()`: for every period with open rows whose lock it can take: rows never marked become not sent, the others uncertain; then returns all uncertain
  rows with the code `budget.interrupted` and no told event, the oldest first. A lock that isn't free leaves that period untouched; an error while
  taking a lock counts as not free.
  An unusable record returns its state and changes nothing. A record that can be read and not written returns "not writable".
- `openRequests()`: for the question before a replacement: the requests that are marked as leaving or uncertain and have no told event, read without
  changing anything, and `complete` = the whole record could be read. A missing record gives none and `complete` = false. Requests of a studio that is
  still running are among them.
- `told(ids)`: writes the told events, all in one transaction. An error is returned; the requests are then named again at the next start.
- `lastRefusal()`: the text of the last refusal of this window's port; empty after an entry. A failed entry of an answer sets it too (row 25): the
  provider layer then refuses the repair itself (`budget.persistent_unsettled`), without a reservation. The provider layer keeps only the code of a port error, so the
  note of the job takes the text from here. If the request's row isn't in the record any more, because another studio replaced it, the second text of row 25 holds.
- `startNewCount(replace)`: by the person only.

  | State | Result |
  |---|---|
  | usable | the restart event (row 10) |
  | first time | ok, nothing is made (row 10) |
  | missing, damaged | "needs a yes" unless `replace`; with it, the replacement below |
  | newer | the file is never touched; "only this window" (row 19) |
  | busy, not writable, not usable now | refused, nothing changed (row 22) |

  **Replacement**: it takes the record lock, tried for at most 5 seconds, and holds it to the end. Under it, it looks at the record again. Usable by then: only
  the restart event is written. Newer, busy, not writable or not usable now by then: as in the table. Still missing or damaged: the old files (if any)
  are renamed, and a new store with period, sign and restart event is begun. The file and its two side files are renamed as one step: if one of them can't be
  renamed, the ones before it get their old names back, and nothing has changed (row 20). If the new store can't be begun, a damaged file stays under its
  new name, the state is "missing", and the text says so (row 21; it speaks of a damaged file only when one was put aside).

Nothing here sends, and nothing here is called by a command line program or by the MCP server.

## Studio window

- `enterInSongRecord`: with a song folder as today. Without one, for the role `generate_compose` with Claude, `o.persistentBudget` comes from the
  window's `ComposeRecord`. Every other role and way stays as today.
- `composeWithProvider`: directly after the check of the kept plans' folder and before the consent question, `ready()`; a refusal is shown and Compose
  ends. The checks before it and the consent question are unchanged.
- Start (`launch`, not in the smoke test): after the notice of MG-4803, `unfinished()`. Rows: one box with one line per request (at most 10, then the
  number of the others), closed with OK, then `told`. A state that can't be used: one line in the status bar at every start, for its own state (rows
  13a to 13c);
  busy is the exception and says nothing. A window that asks no questions shows neither box nor told mark.
- A song that is attached but gives no store for its record (`workerStoreFactory()` is empty) sends nothing with Claude; it never falls back to this record.
- `startNewSongCount`: with a song folder as today, whatever the state of this record. Without one, `startNewCount(false)`; if that needs a yes, one question
  (row 11) with the requests of `openRequests()`, whose default and Escape answer are No; after a Yes `startNewCount(true)`. The window's own count starts again
  too where the count was started, where nothing had to be made (first time), and with a newer record. In every other case, and after a No, nothing
  changes, the window's count included.
- `noteBudgetStop`: for this record the text of `lastRefusal()` instead of "the song's cost record".

## Ledger (mg_core)

- `SongSpan::songsWithoutFolder` (default false) changes words only: "your songs without a song folder used U in the studio" for "this song used U in its
  studio windows"; "to count these songs again from 0" for "to count this song again from 0"; "an earlier request of your songs without a song folder"
  for "an earlier request of this song". The sentence for a clock that is behind says "these songs" too (row 24). Codes, numbers and the decision are the same.

## Refusals (nothing is sent)

| Case | Code | Text (words-5309.md) |
|---|---|---|
| folder can't be written | `compose.record_unwritable` | row 3 |
| missing | `compose.record_missing` | row 4 |
| damaged | `compose.record_unreadable` | row 5 |
| newer version | `compose.record_newer` | row 6 |
| not free in 5 seconds: the store, the record lock, or this window's lock while another one holds it | `compose.record_busy` | row 7 |
| the folder of this window's lock can't be written | `compose.record_unwritable` | row 3, with that folder |
| can't be used at the moment | `compose.record_unavailable` | row 18 |
| the use of an answer couldn't be entered, so no repair | `budget.persistent_unsettled` (as in a song folder) | row 25 |
| a limit | `budget.persistent_refused` (as in a song folder) | rows 8, 9 |
