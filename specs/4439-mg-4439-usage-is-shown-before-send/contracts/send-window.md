# Contract: the send window (MG-4439)

The texts are in the table of [spec.md](../spec.md). After a press that read the usage, the line below says: "Your usage is shown above. Nothing was
sent yet; press Send to send."

| What `pressSend()` did | It returns |
|---|---|
| started to read the usage | `usage.reading` |
| read the usage and showed it (only when the window works without a thread, in tests) | `usage.shown` |
| could not read it | the code of the reader |
| was called while the usage is being read or a send runs | `cli.busy` |
| sent, or was refused | as before |

The reader: `readUsage(delivered, stop)`. When `*stop` becomes true, the reading ends with `cli.usage.read_stopped`: a wait for a turn ends without a
start; a running program is ended. It is logged, it is not counted as a failed reading, and it holds no later reading. Without `stop` nothing
changes.

The guide `docs/guides/privacy-security.md`, "What is sent", describes the order.
