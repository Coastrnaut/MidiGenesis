# Research: MG-5309

Read at b8af58b861. Nothing was built or run for it.

## R1. Which record

- **Decision**: `PersistentBudgetProvider` over `OpenOnUseBudgetPort` with a `SongSpan`, on one store outside the songs (ruling 515).
- **Rationale**: Compose uses exactly this in a song folder (mainwindow.cpp:317-340). It reserves and marks the dispatch before the send, counts requests,
  tokens and cost, and stores no text (schema 0002).
- **Alternatives considered**: the AI verbs' record (src/ai/api_verb_route.cpp): cost only, its own cap and consent, one call per send, its reader names
  an open call at every opening. `provider-calls.jsonl` (MG-1228): written before a send too, but it holds no money and no end of a call.

## R2. One store, not one file per studio

- **Decision**: all studios write to one store. Each window has its own period ("studio <time> <12 hex digits>", as in a song folder).
- **Rationale**: `songTotal` adds up one store in one write transaction, and Start a new count is placed by the order of rows in it (ruling 484). Files per
  studio would need a second way of counting, and a deleted file would go unnoticed.
- The write transaction (BEGIN IMMEDIATE, busy time 5,000 ms) is the store lock of ruling 515: check and entry are one step; no lock in time is
  an error, and `PersistentBudgetProvider` then sends nothing (`budget.persistent_unavailable`).

## R3. How a running studio is recognised

- **Decision**: `ProjectLock` on `compose-calls/running/<12 hex digits of the period>/`. The window takes it before its first row. The budget port
  holds it by shared ownership, so it lives until the window and its last job have let the port go.
- **Rationale**: the lock is held by the open file (LockFileEx; open-file locks on Linux and macOS), ends with the process, and doesn't depend on the thread
  that took it. A named lock (`NamedProcessLock`) is a mutex of its thread on Windows; that is the fault of MG-5306.
- Another studio that starts takes the lock of a period with open rows. If it gets it, that studio has ended, and it holds the lock while it changes
  the rows, so two starting studios can't do it at the same time. If it doesn't get it, it leaves the rows alone.
- Taking a lock can fail for a moment because another studio is looking at it. The window's own lock is therefore tried again for at most 5 seconds.

## R4. Rows that a stopped studio left

- **Decision**: a row that never was marked as leaving is settled as not sent. The others become uncertain by `recoverInterrupted(label)` and stay charged.
- **Rationale**: the mark is committed before the send, so a row without it can't have left. `settle` allows reserved -> not sent (the provider layer
  uses it when the mark fails).
- In a song folder a reserved row becomes uncertain too (document.cpp:1766). That isn't changed here.

## R5. Named once

- **Decision**: after the person closed the notice, one event `compose.interrupted_told` per row is written, with the row's id as its subject. Named are
  uncertain rows with the code `budget.interrupted` that have no such event.
- **Rationale**: the state change can be repeated without harm, and the mark comes after the notice, so a stop in between names the request again and
  never drops it. Events are part of the schema.
- **Alternatives considered**: naming what `recoverInterrupted` has just changed. A stop between the change and the notice would then lose the notice.

## R6. Is it the record that was there before (ruling 294)

- **Decision**: a sign file `compose-calls-begun.txt` in the application data folder, outside `compose-calls`. Order at the first entry: store, period, sign,
  first row. Order of every later look: sign first, then the store. With a sign, a store that is missing or holds no period is refused as missing.
- **Rationale**: a stop between two of these steps never leaves a sign without a store with a period. Looking at the sign first means that another
  studio's first entry can't look like a missing record.
- The kept plans are no sign: earlier versions kept them without a record.
- **Alternatives considered**: the sign beside the settings. On Windows the settings can move to another computer with the person's profile while this folder
  stays; the sign would then stop Compose there for no reason. Known limit: with the whole data folder deleted, the count starts at zero.

## R7. The way on

- **Decision**: Start a new count. With a usable record: `startNewSongCount` on it. With a missing or damaged one: one question, then the old files are renamed
  (`calls.sqlite.damaged-<time>`, with its two side files) and a new store is begun with a period and the restart event. A store of a newer version
  (`ws.schema.newer`) is never renamed.
- **Rationale**: the refusal names a way that works; nothing is deleted; only the person's press does it.
- If another studio has the damaged file open, the renaming fails; then nothing changes and the reason is shown (row 20).
- Two studios (outside reading, M3): the question can stay open for minutes. The replacement therefore holds one lock for all studios and looks again under it. Without
  the second look, a studio could put the fresh record of another one aside, with a request in it. `ProjectLock` on `compose-calls` is enough: it belongs to
  the open file, also between two windows of one program.
- Cut-off requests in a damaged record (S1): the question is the last moment to name them, because the new record doesn't hold them. SQLite can often still read
  a part of a damaged file, so what can be read is named, and the question says when it isn't everything.

## R7b. What "damaged" means (outside reading, M2)

- **Decision**: the closed list in data-model.md; everything else is "not usable now" and is never replaced.
- **Rationale**: `SqliteWorkspaceStore::openImpl` refuses healthy files too: an older schema opened for reading (`ws.store.read_only`), a file without tables
  (`ws.store.not_workspace`), a moment without access (`ws.store.permission`, `ws.store.io`). Calling these damaged would tell the person to throw a good count away.
- `ws.schema.version` (tables without a version) is on the list too: it is a finding about the content that trying again never changes.

## R8. When the check is made

- **Decision**: at the press, beside the check for the kept plans' folder and so before the consent question, the record is looked at: usable, or can be
  begun. A refusal there ends Compose with its reason. The same look is made at every reservation, on the job's thread.
- **Rationale**: the person isn't asked for consent for something that can't be sent. A limit that is reached is found at the reservation, as in a song folder:
  the plan is then made offline and the note says why (`noteBudgetStop`, announced as today).

## R9. Which song counts as one without a folder

- **Decision**: `!doc_->attached()` at the press, the role `generate_compose` and the way Claude. A song that is open read-only is attached and is refused earlier.
  A song that is attached and has no `workerStoreFactory()` has neither record: nothing is sent with Claude.
- The job keeps the port it was given, so an answer is entered where its request was entered.
