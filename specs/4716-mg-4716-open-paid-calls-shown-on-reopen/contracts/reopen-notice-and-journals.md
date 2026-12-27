# Contract: reopen notice, pooling check, journals (MG-4716)

## Core functions (Qt-free, `mg::ai::apiroute`)

### `openCallsOf(folder, projectId) -> OpenCallsRead`

Reads only `folder/projects/<projectKey(projectId)>/calls.jsonl` and, without writing or locking, the journal that holds each
open line's reservation (`journalPathFor`, then the file's bytes through `journalRequestDetails`, one read per journal). Pairs
open and close lines by call number; open calls oldest first; counts unreadable lines; sets `folderUnreadable` when the folder
exists but cannot be read; sets each call's `group` from the state of its `reservation` (data-model.md) and `resentAt` (a
`resend` line names the call). A journal that cannot be read puts its calls in the group RecordUnreadable; `folderUnreadable` is only about calls.jsonl and its folders. Never writes or
creates. A missing folder or file gives an empty result.

### `reopenNoticeText(const OpenCallsRead&) -> std::string`

Empty when nothing is to be shown (data-model.md). Otherwise exactly this text:

> Claude API requests whose record wasn't closed
>
> [held group, when it has calls:]
> These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were
> being sent, they may still be running in this or another window, or their end couldn't be saved.[ They may have been
> charged.] Their reserved amount still counts against your cost limit. The studio did not send them again and will not send
> them again by itself.
>
> `<time>` - `<model>` (key `<key label>`), reserved `<amount> USD`[, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
>
> [no-known-outcome group, when it has calls:]
> These requests ended with no known outcome, and their record was not closed.[ They may have been charged.] Their reserved
> amount still counts against your cost limit. The studio did not send them again and will not send them again by itself.
>
> `<time>` - `<model>` (key `<key label>`), reserved `<amount> USD`[, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
>
> [not-in-record group, when it has calls:]
> These requests are not in the spending record.[ They may have been charged.] The spending record has no entry of their own
> for them, so their cost may not count against your cost limit. The studio did not send them again and will not send them
> again by itself.
>
> `<time>` - `<model>` (key `<key label>`)[, highest possible cost `<amount> USD`][, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
>
> [entry-damaged group (not found beside a damaged journal line, or an unknown `journal` value), when it has calls:]
> These requests' entries in the spending record can't be read.[ They may have been charged.] An amount may still count against
> your cost limit. The studio did not send them again and will not send them again by itself.
>
> `<time>` - `<model>` (key `<key label>`)[, highest possible cost `<amount> USD`][, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
>
> [record-unreadable group, when it has calls:]
> The spending record[ (`<journal files relative to claude-api>`)] can't be read. No request is sent through the Claude API from
> the AI verbs until it can. Close other programs that use it, or put it back from a backup. An older copy leaves out later
> costs; compare it with your Claude account.[ They may have been charged.] The studio did not send them again and will not
> send them again by itself.
>
> `<time>` - `<model>` (key `<key label>`)[, highest possible cost `<amount> USD`][, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
>
> [answered group, when it has calls:]
> These requests were answered and booked, but their record was not closed. No amount is held for them.[ Their cost counts
> against your cost limit.] (the last sentence when one of them is not a mock)
>
> `<time>` - `<model>` (key `<key label>`)[, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
>
> [no-charge group, when it has calls:]
> These requests ended without a charge, but their record was not closed. No amount is held for them.
>
> `<time>` - `<model>` (key `<key label>`)[, sent again by you `<time>`][, mock, never charged][, for a new song that wasn't stored]
> [and N older ones] (in any group with calls not among the 20 newest)
>
> [unlisted requests (FR-011), when the song's spending record holds amounts for requests its calls.jsonl doesn't list:]
> The spending record holds an amount for 1 request that this song's record of Claude API requests doesn't list. It may have
> been sent, and its amount still counts against your cost limit. The studio will not send it again by itself. Check your
> Claude account.
> (for N > 1: "holds amounts for N requests ... They may have been sent, and their amounts still count against your cost
> limit. The studio will not send them again by itself. Check your Claude account.")
>
> [MG-4776's damaged-lines sentence: "Line N of this song's record of Claude API requests is damaged. Requests may be
> missing here. Check your Claude account before you send anything again." (lines named, the first five, then "and N more")]
> [MG-4776's newer-version sentence, for lines a newer version wrote]
> [The missing-record or empty-record sentence of MG-4776's contract (FR-016)]
> [The record of earlier Claude API requests can't be read.]

"They may have been charged." appears in a group only when one of its calls is not a mock. "sent again by you `<time>`" appears
only when the open line of the new call named by the `resend` line exists. Groups appear in the order shown (held, no known
outcome, not in the spending record, entry can't be read, spending record can't be read, answered, no charge),
newest first within each; every group with calls is named; at most 20 call lines in all, the newest calls, and a group
with more ends "and N older ones" (RECHECK c 4). The held-group sentences are
owner wording (OD-2) except its first sentence, which is the lead's ruling 377 for the owner's list; the other group sentences, "sent again by you" and "mock, never charged" are lead wording for the owner
to confirm; ", for a new song that wasn't stored" (ruling 450: a call whose open line carries `no_stored_song`, listed at
every opening of any song while it stays open) is lead wording for the owner's list; ruling 329 (lead, reversible) gave the title and the record-unreadable sentence; ruling 377 the held first sentence and the not-in-record sentence.

The first line is the box title; the rest is the body. Amounts use the route's `usd()` format (4 decimals, then " USD",
`src/ai/api_verb_route.cpp:58-63`); the time is the open line's `at` in UTC. When the open line has no readable
`worst_micros`, the line says "reserved amount unknown" in place of "reserved `<amount> USD`" (never 0).

### `journalPathFor(folder, openLine) -> std::optional<path>`

`journal == "project"`: `folder/projects/<project>/budget-journal.jsonl`; absent: `folder/budget-journal.jsonl`; other values:
none. For MG-4666's settling door; this feature calls no settle.

### `readTotalsNoWrite(path) -> Result<JournalReadOut>` (`BudgetJournal`)

The same replay as `BudgetJournal::open` without taking the journal lock, writing a quarantine copy or creating the file.
`journal.not_found` only when the file is known not to exist (the limit sum treats that as zero); when the existence check
itself reports an error (for example a folder without access rights) it returns `journal.unreadable`, and the limit sum refuses
with `route.api.limit_unreadable`.

## Studio (Qt)

- `MainWindow::showOpenApiCalls()` runs once per song opening, after the song is open: at the end of `afterSongAttached()`
  (every workspace door, New Song included) and after `openProject` when no workspace is attached; never on MIDI import;
  writable or read-only. The key is the AI panel's: the workspace service id, "studio-song" only when that id is empty.
- It shows one modal `QMessageBox` with one button, OK, when `reopenNoticeText` is not empty. In a window that asks no
  questions (no recovery prompt; a normal `--workspace` start asks) it adds to the status line, after the message already
  there, "%n Claude API request(s) with no known outcome for this song; see the record before sending again." (n = held,
  no-known-outcome, not-in-record, entry-damaged and record-unreadable calls, plus the requests the song's spending record
  holds as reserved, dispatched or uncertain that no open line lists, T065); with n = 0 it adds the unreadable sentence that applies, else nothing; it opens no box. Tests
  replace the box with a sink that records title and body.
- `openApiCallCount()` (for MG-4666's indicator) is the same n.
- Effects: none. No route built, no settings or key read, no provider called, no file written.

## `studio proof-d record` (CLI)

`checkArmsNotPooled(calls)` runs before any row is read. On failure the command fails with code `gen.arms_mixed` and the message
of `checkArmsNotPooled` (`src/ai/api_verb_route.cpp:106`), exit code as for the command's other parse refusals. Records of one
arm: output unchanged.

## Route `send` (journals and limit)

- New reservations go to `projects/<key>/budget-journal.jsonl`; the open line carries `"journal": "project"`.
- The shared `budget-journal.jsonl` is never deleted, moved, split, copied or written by this feature.
- Under the named limit lock: `room = max(0, cap - others)` (data-model.md), then `reserveAndDispatch` with `room`.
- Refusals before the open line, nothing sent: `journal.over_pot`, `journal.lock_timeout` (after `Options::limitLockWait`,
  30 s by default), `route.api.limit_unreadable` (a journal in the sum or the `projects/` folder cannot be read).
- An amount held or spent in another project's journal counts exactly as one in the shared journal.
- The limit lock is held from the sum until `reserveAndDispatch` has written the reservation and released before the provider
  send. Test seam: `Options::afterLimitSumForTest` (called between the sum and the reservation, lock held) lets a test show the
  lock is held there; a scripted provider can show it is free during the send.
