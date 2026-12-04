# MG-356 Persistence end-to-end: research notes

No new source; one registered source (S459) informs MG-356.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S459 | SQLite documentation, Atomic Commit In SQLite | 1; 4.2-4.6; 9.2 | Committed transactions survive a process or OS crash; the next open rolls back an incomplete one; power-cut safety depends on hardware flushes. | A process killed right after each acknowledged write loses nothing, at every stage of a song's life, and the restarted song exports and imports unchanged. | Simulated power cut (not available; MG-351 keeps hardware validation separate). | `test_workspace_persistence_e2e` |

Limitations:

- Process termination exercises the engine's recovery, not disk caches; no power cut is simulated or claimed.
- The only "request" is a stand-in that writes a line to a local log; no provider is involved.
- Events are excluded from the comparison by design (opening a store and importing append audit events).
