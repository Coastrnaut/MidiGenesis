# MG-324 Single writer queue: research notes

Round 3 research note (one file per feature). Sources S470 and S473 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md. Both were read live on 2026-11-30 as read-only page fetches. S376 (BEGIN IMMEDIATE,
ADR R3-0001) also applies. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S470 | Qt 6, QSqlDatabase class | Detailed Description | A connection may be used only by the thread that created it. | The writer thread calls the storage factory itself, so the write connection is born, used and destroyed there. Readers open their own connection with `openReader`. | Pass one connection between threads (rejected: Qt forbids it). | `test_workspace_writer` writerStoreIsThreadOwned: a store pointer leaked to another thread gets `ws.store.thread`. Inside a job it works. |
| S473 | SQLite, Isolation In SQLite | "Isolation Between Database Connections", "Isolation And Concurrency" | Writers take turns. WAL readers keep a stable snapshot while a writer commits. | Serializing all mutations in-process yields gap-free ordered sequences with no busy retries. Readers on their own connections see monotonically advancing, complete snapshots. | Each caller writes on its own connection and retries on busy (rejected: lock-luck ordering, wasted work, UI stalls). | `core.workspace_writer_standalone` (in-memory store) and `test_workspace_writer` (SQLite): concurrent clients and readers produce a complete chain. |

Observed on this host (2026-11-30, test output, generous bounds rather than performance claims): in-memory store, 100
commits from 4 clients with 168 stale retries. The maximum submission latency while a 300 ms job ran was 0.002 ms. The
worst gap of a 5 ms heartbeat loop under writer load was 16.1 ms. SQLite store: 45 commits from 3 clients with 3
concurrent readers taking 1552 snapshots.
