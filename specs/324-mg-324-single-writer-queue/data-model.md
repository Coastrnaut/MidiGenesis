# Data Model: MG-324 Single writer queue

| Entity | Fields | Rules |
|---|---|---|
| WriterQueue | writer thread id, jobs (FIFO), state, pending, completed, maxQueued | state running -> stopping -> stopped; maxQueued 1..65536, default 1024 |
| Job | std::function over WorkspaceService | runs once on the writer thread; exception -> ws.queue.exception |
| StoreFactory | () -> Result<shared_ptr<WorkspaceStore>> | called on the thread that will use the store |
| Errors | ws.queue.full, ws.queue.stopped, ws.queue.exception, ws.queue.options | plus service/store errors returned by jobs |

No persistent data: the queue holds jobs only in memory; durability is the store's commit.
