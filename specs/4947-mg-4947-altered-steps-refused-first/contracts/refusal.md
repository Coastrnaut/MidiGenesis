# Contract: an older song with an altered upgrade record

| Way | Answer | Song folder |
|---|---|---|
| a writing command | `ws.schema.pin`: "the record of earlier upgrades in this song was changed: it does not match format N. The song was not upgraded; nothing was changed. Restore a backup into a new workspace"; exit code as `ws.schema.pin` has today | song file unchanged, no safety copy; the lock file as today |
| the studio | no song shown; the message for a damaged older song (`ws.health.corrupt`) with "the record of earlier upgrades was changed" and "neither upgraded nor changed" | the same |
| `health`, `validate` | damage, exit 5 (MG-4909) | nothing written |
