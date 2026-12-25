# Contract: reopen notice, pooling check, journals (MG-4716)

## openCallsOf(folder, projectId) -> {calls, unreadableLines}

Qt-free. Reads only `folder/projects/<projectKey(projectId)>/calls.jsonl`. An open line without a close line of the same call
number is an open call. Oldest first. Never writes. A missing folder or file gives no calls and no error.

## Reopen notice (studio)

- When: once per song opening, after the song is open, when `openCallsOf` returns at least one call (or unreadable lines).
- Form: one message box, title and button "OK", modal to the main window.
- Text (owner wording, OD-2; the implementing agent uses exactly this until the owner changes it):

  > Claude API requests with no known outcome
  >
  > The studio closed while these requests for this song were being sent. They may have been charged. Their reserved amount
  > still counts against your cost limit. They were not sent again, and they will not be sent again by themselves.
  >
  > `<time, UTC>` - `<model>` (key `<key label>`), reserved `<amount> USD`[, mock]
  >
  > [and N more]
  > [Some lines of the record could not be read.]

- Effects: none. No route built, no provider called, no file written, no reservation settled.

## Pooling check in `studio proof-d record`

`checkArmsNotPooled(calls)` runs before any row is read; on failure the command fails with `gen.arms_mixed` and the message of
`checkArmsNotPooled` (`src/ai/api_verb_route.cpp:107`); exit code as for other parse refusals of the command.

## Journals and the limit

- New reservations: `projects/<key>/budget-journal.jsonl`.
- `budget-journal.jsonl` (shared): never deleted, moved, split or copied; read for totals; written only to settle its own held
  reservations.
- Limit: studio-wide over all journals (data-model.md), checked and reserved under `limit.lock`.
- Refusal when over: the existing journal code (`journal.over_pot`), before the open line and before any send.
