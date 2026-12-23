# Contract: what the person reads under "Local only"

| Moment | Code | The message says |
|---|---|---|
| Before anything starts | `net.local_only` | the network mode is "Local only"; Claude Code sends to Anthropic, so it was not started and nothing was sent; choose Approved remote in Models > Network mode to use it |
| A program was stopped | `net.local_only` | "Local only" was chosen while Claude Code ran; it was stopped before its whole answer came; it may be charged; nothing is resent |
| A usage reading was stopped | `net.local_only` | the same, for the reading; it may be charged, although a usage report normally is not |
| A batch | `net.local_only` | paused; no further song was touched; start it again to go on |

The Offline refusal (`net.offline`) advises Approved remote only. A complete answer that had arrived is kept and shown as usual.
