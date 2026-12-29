# Contract: the record of Compose requests of songs without a song folder

## ComposeRecord (mg_gui, src/gui/compose_record.h)

One object per studio window. Its calls may come from the window's thread and from a job's thread; every call opens its own connection.

- `look()`: the state of the table in data-model.md, with the file it is about. Reads only; makes nothing.
  Damage that shows only when the rows are read or written (a store error for a corrupt file) counts as damaged too, in every call below.
- `ready()`: ok when a request could be entered now: first time or usable, and the folder can be written. Otherwise the refusal text.
- `budget(limits span, countFrom)`: what `ProviderChainOptions::persistentBudget` needs. Its port
  1. looks at the record before every call and refuses each state but "first time" and "usable";
  2. at the first reservation takes the window's lock, begins the store if this is the first time, opens the period and writes the sign, in the order
     lock, store, period, sign, row;
  3. after that first reservation never begins a store again: a store that is gone is an error;
  4. holds the lock until the last owner of the port is gone.
- `unfinished()`: for every period with open rows whose lock it can take: rows never marked become not sent, the others uncertain; then returns all uncertain
  rows with the code `budget.interrupted` and no told event, the oldest first. A lock that isn't free leaves that period untouched. An unusable record
  returns its state and changes nothing.
- `told(ids)`: writes the told events, all in one transaction. An error is returned; the requests are then named again at the next start.
- `lastRefusal()`: the text of the last refusal of this window's port; empty after an entry. The provider layer keeps only the code of a port error,
  so the note of the job takes the text from here.
- `startNewCount(replace)`: usable: the restart event, by the person. Missing or damaged: refused with "needs a yes" unless `replace`; then the old files are
  renamed and a new store with period, sign and restart event is begun. First time: ok, nothing is made. Newer: refused.

Nothing here sends, and nothing here is called by a command line program or by the MCP server.

## Studio window

- `enterInSongRecord`: with a song folder as today. Without one, for the role `generate_compose` with Claude, `o.persistentBudget` comes from the
  window's `ComposeRecord`. Every other role and way stays as today.
- `composeWithProvider`: directly after the check of the kept plans' folder and before the consent question, `ready()`; a refusal is shown and Compose
  ends. The checks before it and the consent question are unchanged.
- Start (`launch`, not in the smoke test): after the notice of MG-4803, `unfinished()`. Rows: one box with one line per request (at most 10, then the
  number of the others), closed with OK, then `told`. A state that can't be used: one line in the status bar at every start. A window that asks no questions
  shows neither box nor told mark.
- `startNewSongCount`: with a song folder as today. Without one, `startNewCount(false)`; if that needs a yes, one question whose default is No; then the window's
  own count starts again too, as today. After a No nothing changes, the window's count included.
- `noteBudgetStop`: for this record the text of `lastRefusal()` instead of "the song's cost record".

## Ledger (mg_core)

- `SongSpan::songsWithoutFolder` (default false) changes words only: "your songs without a song folder used U in the studio" for "this song used U in its
  studio windows"; "to count these songs again from 0" for "to count this song again from 0"; "an earlier request of these songs" for "an earlier
  request of this song". Codes, numbers and the decision are the same.

## Refusals (nothing is sent)

| Case | Code | Text (words-5309.md) |
|---|---|---|
| folder can't be written | `compose.record_unwritable` | row 3 |
| missing | `compose.record_missing` | row 4 |
| damaged | `compose.record_unreadable` | row 5 |
| newer version | `compose.record_newer` | row 6 |
| not free in 5 seconds, or no lock for this window | `compose.record_busy` | row 7 |
| a limit | `budget.persistent_refused` (as in a song folder) | rows 8, 9 |
