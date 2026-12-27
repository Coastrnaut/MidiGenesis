# Contract: Offline stops running studio work (MG-4227)

| Path | When | Result |
| --- | --- | --- |
| Composer run with a handed-in provider (song flow, resume) | stored network settings differ from the run's | run cancelled once; no further request; status "Offline stopped the run; the results that arrived are kept." (mode Offline) or "The network settings changed while the run was going." (other change), then the cancel status |
| Same run | settings stored again unchanged | run goes on |
| Studio factory route | each send while the studio's stored mode is Offline or its settings cannot be read | refused `net.offline`, no program started, not resent; the batch pauses, no other song is touched, Resume makes the rest |
| Studio factory route | Offline while the song's program runs, answer not complete | program ended; song `uncertain`, class `offline_stopped`, "may be charged"; batch paused; Rerun asks first |
| Single Claude Code send | Offline while it runs (this window, another window, unreadable settings), answer not complete | program ended; `net.offline`, "may be charged"; what arrived is kept; counted as a call |
| Factory song or single send | Offline while it runs, answer complete | program ended; the answer is the result (`complete_after_offline`) |
| Claude Code usage reading | Offline while it runs | program ended; `net.offline`, "may be charged"; `possible_send` in the usage log; not a failed reading |
| Claude Code usage reading | Offline while it waits for its turn | `net.offline`; nothing started |
| Command-line factory route | any send | unchanged |
| Studio provider chain (layer 2) | each request after Offline is stored, signal or not, also when stored during the name lookup | refused `net.offline` by the adapter, nothing sent |
| Same chain | Offline while the request runs, its body had left | connection ended; `net.uncertain_delivery` naming `net.offline`, "may be charged"; not resent |
| Same chain | Offline while the request runs, nothing had left | connection ended; `net.offline` |
| `studio critique s5a`, `studio critique run --provider local:qwen` | the studio's stored mode is Offline or its settings cannot be read | exit 7 `studio.provider.offline`, no connection |
| The same commands | any other stored mode, or none | unchanged (this computer only) |

The `net.offline` message is MG-4104's: it says how to go online again (Models > Network mode).
