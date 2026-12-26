# Data model: MG-4852

## Request (in memory, one per window)

| Field | Values | Set by | Cleared by |
|---|---|---|---|
| stop | false, true | Stop, the end of the window | Continue on the Run page (after the marks are gone) |
| pause | false, true | Pause | Resume or Continue (after the marks are gone) |

The Run page's request belongs to one run folder; another folder starts with a new one.

## Marks (files, unchanged)

`STOP` and `PAUSE` in the run folder. Present, or a presence that can't be examined: held.

## States of the batch window

`planned` → `running` → `waiting_for_release` | `paused` | `stopped` | `done` | `incomplete` | `refused`

- Stop while nothing runs: `stopped` at once. Stop during the last pilot song: `stopped`, not `waiting_for_release`.
- Pause during the last pilot song: `paused`; Resume then shows `waiting_for_release` again without a send.
