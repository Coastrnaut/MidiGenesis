# Contract: read models (MG-326)

Header `include/midigenesis/workspace/read_model.h` (mg_core, Qt-free).

```text
struct TrackSummary { StableId id; std::string name, role; int channel; std::size_t notes; bool locked, muted; };
struct ReadModel { WorkspaceId workspace; BranchRecord branch; RevisionId revision; std::uint64_t sequence;
                   RevisionToken token; RevisionEnvelope envelope; std::vector<TrackSummary> tracks;
                   std::size_t totalNotes; UtcTime publishedAt; };
using ReadModelPtr = std::shared_ptr<const ReadModel>;
ReadModelPtr buildReadModel(const Snapshot&, UtcTime publishedAt = utcNow());

struct RenderTicket { std::string branch; RevisionToken token; };
class ReadModelPublisher {
  bool publish(ReadModelPtr);                           // false: null or not newer (by sequence) for its branch
  ReadModelPtr current(std::string_view branch) const;  // null when never published
  RenderTicket beginRender(const ReadModelPtr&) const;
  bool isCurrent(const RenderTicket&) const;            // accepted render iff true; otherwise discard (stale)
  std::uint64_t subscribe(std::function<void(const ReadModelPtr&)>);  // notified after publish, outside the lock
  void unsubscribe(std::uint64_t);
  std::uint64_t publications() const;
};
```

WriterQueue: `void setPublisher(ReadModelPublisher*)` (call before submitting work, from the owning thread; nullptr
disables). Its `commit`, `restore` and `createBranch` methods publish the affected branch on the writer thread after a
successful result; a snapshot failure after a commit leaves the commit result unchanged (publication is best effort and
the next successful publication supersedes it).
