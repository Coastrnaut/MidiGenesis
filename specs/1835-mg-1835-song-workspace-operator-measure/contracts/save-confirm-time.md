# Contract: confirmed save time

| Event | confirmedAtMs / confirmDelayMs |
|-------|--------------------------------|
| autosave confirms a store (sync or writer thread), clock set | clock(), clock() - oldest edit of the batch |
| clock not set | unchanged (empty) |
| store fails / refused / in flight | unchanged |
| new edit pending after a confirmed save | unchanged |
| read-back confirms a lost save, nowMs given | nowMs, 0 (confirmedByReadBack true) |
