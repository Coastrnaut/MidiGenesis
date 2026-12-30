# Contract: records and words

## Claude API route

- `SendOutcome::callRecordLost`: a line about this call is kept because it couldn't be saved.
- `keptRecordProblem()`: saves what is kept in this route's folder; gives `route.api.record_unwritable` when something can't be saved. `send` and `resend` ask it before all other checks of the record.
- `saveKeptRecordLines(folder, wait)`: the same for the window; gives the record that still can't be saved, or nothing.

## Claude Code route

- Refusal when the start record can't be saved: `persistence.paused`; nothing started, nothing counted.
- `openCliCalls(dataFolder, song)`: the open starts of that song and of songs without a folder, oldest first; `unreadable` when a record can't be read.
- `cliCallsTold(calls)`: notes `told` for each.

## Words (draft, the owner decides)

Beside the answer of the Claude API, as for Claude Code: "The answer is here, but the record of this call couldn't be saved." / "The record of this call couldn't be saved."

Refused send, Claude API: "Not sent: the record of the last Claude API call could not be saved in <folder>. Every new try saves it first, so the Claude API goes on as soon as that folder can be
written to again; no restart is needed."

Refused start, Claude Code: "Not sent: the record of this Claude Code call could not be saved in <folder>. Claude Code was not started."

Notice, one call: title "A Claude Code call without a known end". Text: "This call was started, and nothing shows how it ended. The studio may have stopped while it ran. It may have
used a part of your Claude plan. The studio did not send it again and will not send it again by itself. It is listed only this once." The last sentence stands only in a window that can write. Then one row: time, call number, model, kind.

Several calls: title "Claude Code calls without a known end". Text: the same in the plural.

A call of a song without a folder has at its end: ", in the New song window"; a stand-in has ", mock".

Status line of a window that asks nothing: "A Claude Code call has no known end." / "%1 Claude Code calls have no known end."

Status line, unreadable: "The record of earlier Claude Code calls can't be read."
