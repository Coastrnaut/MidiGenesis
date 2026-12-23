# Contract: messages (MG-4200)

`N` is the cell's number, `M` whole minutes.

| Where | Text |
|---|---|
| the run, once for each send | `cell N: Claude Code has written nothing for M min since its start. The request may have gone out; nothing is sent again by itself.` |
| the run, at the first output after that | `cell N: output has come, M min after the start.` |
| `factory status`, in brackets at the end of the cell's line; `note` in the JSON answer | `no output for M min since the start; the request may have gone out; nothing is sent again by itself` |
| `factory status --json` | `"no_output_seconds": S` in the cell |
| `factory watch` | the entries of `events.log`, as for every event |

Exit codes: unchanged. State: `sending`, unchanged.
