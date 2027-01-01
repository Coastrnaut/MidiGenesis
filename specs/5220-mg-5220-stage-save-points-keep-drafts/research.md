# Research: Save points by stage keep the drafts

Read on 2026-12-31 on main c57c5d7996 and on this branch. Nothing was run.

## R1. Can a start mark without text be told from an emptied text?

- **Decision**: yes. A record with no key, or only with the window's view, has no typed text.
- **Rationale**: `CheckpointScheduler::eraseDraft` is the only way to take a key out of the window's set, and nothing in `src/` calls it. An emptied editor or brief stores `""` under its key. The window writes its view under `session.view` as soon as the song changes in it (`mainwindow.cpp:991`), so most songs that an older program reopened have a record with this one key.
- **Alternatives**: only the wholly empty set (misses most of these songs); merging key by key with older records (could offer an old paid run's resume record beside a newer session).

## R2. Which time is shown?

- **Decision**: that of the first record which held the text; with several texts, the latest of these times.
- **Rationale**: a record of a run names the text again without the person typing. Its time would make old text look like today's.

## R3. How to judge "applied"

- **Decision**: the hash of the plan, over the first parents from the head back to the version of the text's first record.
- **Rationale**: `RevisionRecord.planHash` is the hash of the stored plan (`envelope.cpp`), and `compiledEnvelope` stores the plan without the private mark. Comparing hashes reads no version. From the first record on, because a text that was typed anew after a later version is a wish to go back.
- **Alternatives**: only the shown version (MG-1638's rule; wrong after the next stage of a session); all versions (wrong for a text typed anew).

## R4. Where the words go

- **Decision**: status line and one notice, as MG-4049's damage message; "applied" in the line under the editor, which says "draft" today.
- **Rationale**: the status line alone is overwritten by the next message.

## R5. Why the old red of MG-4743's window test isn't this feature's

- `draftReopenReport` on that line opens a reader and, while it is open, calls `readDrafts`, which opens another. The store in memory allows that, the song file doesn't (`sqlite_store.cpp`, `ws.store.busy`), and the window drops the error. Nothing on this branch reads drafts while it holds a reader. The new window checks run on the song file, so such a fault would show here.
