# Contract: what the person reads under "Local only"

| Moment | Code | The message says |
|---|---|---|
| Before anything starts | `net.local_only` | the network mode is "Local only"; Claude Code sends to Anthropic, so it was not started and nothing was sent; choose Approved remote in Models > Network mode to use it |
| A program was stopped | `net.local_only` | "Local only" was chosen while Claude Code ran; it was stopped before its whole answer came; it may be charged; nothing is resent |
| A usage reading was stopped | `net.local_only` | the same, for the reading; it may be charged, although a usage report normally is not |
| A batch | `net.local_only` | paused; no further song was touched; start it again to go on |

Beside the first and the last message stands the button "Open the network mode setting", in the send preview, the Ask view, the Run
page, the verb panel, the Claude Code settings and the song flow. It shows the setting and changes nothing.

The question that offers a model on this computer, while the mode is Offline or was never chosen:

| Claude Code | The question says | Answers |
|---|---|---|
| not turned on | using the model sets "Local only"; Claude Code is not used until the person allows it | the model (stores "Local only"); Cancel (stores nothing) |
| turned off, but a song or request of it is still running | the same as not turned on; the running song or request then ends, may be charged and is not sent again | the model (stores "Local only"); Cancel, the default (stores nothing) |
| turned on | which one do you want; with "only", a Claude Code song or request that is running ends, may be charged and is not sent again | the model only ("Local only"); the model and Claude Code ("Approved remote"); Cancel, the default (stores nothing) |

The Offline refusal (`net.offline`) advises Approved remote only. A complete answer that had arrived is kept and shown as usual.
