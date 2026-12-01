# Research: MG-324 Single writer queue

Sources: S470 (QSqlDatabase: connection only on its creating thread), S473 (SQLite isolation: one writer, WAL snapshot
readers), plus S376 (BEGIN IMMEDIATE). Note: docs/round3/research/mg-324-single-writer-queue.md.

- Decision: one dedicated writer thread owning the write handle. Rationale: S470 forbids cross-thread connection use;
  S473 allows one writer at a time anyway, so serializing in-process avoids busy retries. Alternative: per-call
  connections with busy retry (rejected: wasted work, ordering by lock luck).
- Decision: bounded FIFO with immediate refusal when full. Rationale: never block the interface thread. Alternative:
  blocking push (rejected: UI stall).
- Decision: futures for results, no callbacks into caller threads. Rationale: keeps core Qt-free; GUI marshals later.
- Decision: no retry of stale inside the queue. Rationale: compare-and-commit must surface conflicts (ADR R3-0001).
- Decision: readers open their own handles via the same factory. Rationale: S473 snapshot isolation per connection.
