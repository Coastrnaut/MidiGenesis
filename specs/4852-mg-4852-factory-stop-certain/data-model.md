# Data model: MG-4852

## Request (in memory, one per run folder, shared by both windows)

| Field | Values | Set by | Cleared by |
|---|---|---|---|
| stop | false, true | Stop, the end of the window | Resume or Continue (after the marks are gone) |
| pause | false, true | Pause | Resume or Continue (after the marks are gone) |

It lives as long as the studio. A folder is known by its tidied full path; on Windows and macOS letter case doesn't matter.

## Marks (files, unchanged)

`STOP` and `PAUSE` in the run folder. Present, or a presence that can't be examined: held.

## States of the batch window

`planned` → `running` → `waiting_for_release` | `paused` | `stopped` | `done` | `incomplete` | `refused`

- Stop while nothing runs: `stopped` at once. Stop during the last pilot song: `stopped`, not `waiting_for_release`.
- Stop after a Pause or a limit had ended the round: `stopped`. Resume after a Stop: `running`, or `waiting_for_release` again.
- Pause during the last pilot song: `paused`; Resume then shows `waiting_for_release` again without a send.
