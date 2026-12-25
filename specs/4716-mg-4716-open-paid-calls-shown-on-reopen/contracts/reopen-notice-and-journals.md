# Contract: reopen notice, pooling check, journals (MG-4716)

## Core functions (Qt-free, `mg::ai::apiroute`)

### `openCallsOf(folder, projectId) -> OpenCallsRead`

Reads only `folder/projects/<projectKey(projectId)>/calls.jsonl`. Pairs open and close lines by call number; open calls oldest
first; counts unreadable lines; sets `folderUnreadable` when the folder exists but cannot be read. Never writes or creates.
A missing folder or file gives an empty result.

### `reopenNoticeText(const OpenCallsRead&) -> std::string`

Empty when nothing is to be shown (data-model.md). Otherwise exactly this text (owner wording, OD-2; the implementing agent uses
it unchanged until the owner changes it):

> Claude API requests with no known outcome
>
> The studio closed while these requests for this song were being sent. They may have been charged. Their reserved amount
> still counts against your cost limit. They were not sent again, and they will not be sent again by themselves.
>
> `<yyyy-MM-dd HH:mm UTC>` - `<model>` (key `<key label>`), reserved `<amount> USD`[, mock]
>
> [and N more]
> [Some lines could not be read.]
> [The record of earlier Claude API requests can't be read.]

The first line is the box title; the rest is the body. Amounts use the route's `usd()` format (4 decimals, then " USD",
`src/ai/api_verb_route.cpp:58-63`); the time is the open line's `at` in UTC. When the open line has no readable
`worst_micros`, the line says "reserved amount unknown" in place of "reserved `<amount> USD`" (never 0).

### `journalPathFor(folder, openLine) -> std::optional<path>`

`journal == "project"`: `folder/projects/<project>/budget-journal.jsonl`; absent: `folder/budget-journal.jsonl`; other values:
none. For MG-4666's settling door; this feature calls no settle.

### `readTotalsNoWrite(path) -> Result<JournalReadOut>` (`BudgetJournal`)

The same replay as `BudgetJournal::open` without taking the journal lock, writing a quarantine copy or creating the file.
`journal.not_found` when missing (the limit sum treats a missing journal as zero).

## Studio (Qt)

- `MainWindow::showOpenApiCalls(projectId)` runs once per song opening, after the song is open, on the workspace path and the
  song-file path ("studio-song"), writable or read-only.
- It shows one modal `QMessageBox` with one button, OK, when `reopenNoticeText` is not empty. Tests replace the box with a sink
  that records title and body.
- Effects: none. No route built, no settings or key read, no provider called, no file written.

## `studio proof-d record` (CLI)

`checkArmsNotPooled(calls)` runs before any row is read. On failure the command fails with code `gen.arms_mixed` and the message
of `checkArmsNotPooled` (`src/ai/api_verb_route.cpp:106`), exit code as for the command's other parse refusals. Records of one
arm: output unchanged.

## Route `send` (journals and limit)

- New reservations go to `projects/<key>/budget-journal.jsonl`; the open line carries `"journal": "project"`.
- The shared `budget-journal.jsonl` is never deleted, moved, split, copied or written by this feature.
- Under the named limit lock: `room = max(0, cap - others)` (data-model.md), then `reserveAndDispatch` with `room`.
- Refusals before the open line, nothing sent: `journal.over_pot`, `journal.lock_timeout`, `route.api.limit_unreadable`.
