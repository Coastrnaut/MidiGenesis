# Contract: orchestration composition state (MG-202)

Header `include/midigenesis/orchestration/state.h`, namespace `mg::orch`, part of mg_core (no Qt, no I/O).

```cpp
struct CreateResult { std::unique_ptr<CompositionState> state; StateError error; };
CreateResult CompositionState::create(mgl::Project initial, std::vector<IntentConstraint> constraints = {},
                                      StateLimits limits = {});
SnapshotPtr  current() const;                       // shared_ptr<const Snapshot>, never null after create
SnapshotPtr  snapshotAt(std::uint64_t seq) const;   // null when never existed or evicted
StageResult  stage(const ChangeRequest& r);         // validates, dry-runs on a copy; state unchanged
CommitResult approve(const Approval& a);            // applies iff pending, base current, approval matches
StateError   reject(const std::string& pendingId);  // code empty on success
std::vector<PendingInfo>    pending() const;        // all pending changes with status, in id order
std::vector<RevisionRecord> history() const;        // append-only, ascending sequence
Json snapshotToJson(const Snapshot& s);             // canonical, deterministic
ChangeRequest requestOn(const Snapshot& s, std::string author, ChangeKind k); // base fields filled
```

Guarantees:

1. `current()` from any thread returns a published snapshot; a published snapshot is never modified.
2. `stage` refuses (no pending entry created) when: base not current (`stale`), author/payload invalid, MGL refusal (`mgl`), lock invariant (`lock_violation`), author not permitted (`not_permitted`), empty result (`empty_change`), limit reached (`limit`), revert target evicted (`evicted`).
3. `approve` refuses with `unknown_pending`, `not_pending`, `bad_approval` (empty approver or revision mismatch) or `stale` (the pending change becomes `stale`); state unchanged on every refusal.
4. A successful `approve` publishes sequence = current + 1 whose project equals the staged result exactly and appends one history record.
