# Contract: `factory record from-cell` after a failure

Options, output on success and exit codes are unchanged.

| Situation | Code | Exit | Song folder afterwards |
|---|---|---|---|
| the folder holds files at the start | `factory.record_exists` | 5 | unchanged |
| a header appears before ours | `factory.record_exists` | 5 | unchanged |
| a file with a name that we need appears | `factory.record_exists` | 5 | that file unchanged; our files gone; folder kept |
| any later failure | the failure's own code | as before | our files gone; folder gone when we made it and it is empty |
| another program added an event | the failure's own code | as before | nothing removed, the message says so |
| a foreign event log, also an empty one, appears before our first entry | `factory.record_exists` | 5 | nothing removed, the message names it |
| our own entry failed and its unfinished line can't be removed | the failure's own code | as before | nothing removed, the message says that it is our own entry |
| an own file was changed or can't be removed | the failure's own code | as before | that file stays and is named |
