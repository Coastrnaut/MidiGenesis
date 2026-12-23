# Data model: The guides name the batches that Offline doesn't stop (MG-4331)

No data changes. What each mode stops:

| Sender | Offline | Local only | Another way to stop |
|---|---|---|---|
| Claude Code in the studio, batches of the studio included | stopped | stopped | **Stop** |
| song batch from the command line | not stopped | not stopped | `factory stop` |
| `studio critique` with a local model | refused, stopped | allowed, local only | Ctrl+C |
