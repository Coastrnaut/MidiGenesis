# Contract: WriterQueue (MG-324)

Header `include/midigenesis/workspace/writer_queue.h` (mg_core, Qt-free).

```text
using StoreFactory = std::function<Result<std::shared_ptr<WorkspaceStore>>()>;
struct WriterQueueOptions { std::size_t maxQueued = 1024; };
class WriterQueue {
  static Result<std::unique_ptr<WriterQueue>> start(StoreFactory, WriterQueueOptions = {});  // opens on the writer thread
  template <class T> std::future<Result<T>> submit(std::function<Result<T>(WorkspaceService&)> job);
  std::future<Result<CommitResult>> commit(ChangeRequest, Actor);
  std::future<Result<CommitResult>> restore(std::string branch, std::string baseToken, std::string target, ChangeKind, std::string reason, Actor);
  std::future<Result<BranchRecord>> createBranch(std::string name, BranchKind, std::string from, Actor);
  std::future<Result<CheckpointRecord>> checkpoint(std::string branch, CheckpointReason, std::optional<std::string> draft, Actor);
  std::future<Result<Snapshot>> snapshot(std::string branch);
  void stop();                       // refuse new jobs, drain queued, join (idempotent; also in the destructor)
  std::thread::id writerThread() const;
  std::size_t pending() const;
  std::uint64_t completed() const;
};
struct ReaderService { std::shared_ptr<WorkspaceStore> store; WorkspaceService service; };
Result<ReaderService> openReader(const StoreFactory&);   // on the calling thread
```

Errors: `ws.queue.full` (bound reached, returned immediately), `ws.queue.stopped`, `ws.queue.exception` (job threw),
`ws.queue.options` (maxQueued 0 or above 65536); start() returns the factory or open() error.
