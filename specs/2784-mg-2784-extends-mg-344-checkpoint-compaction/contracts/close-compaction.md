# Contract: close compaction and read-only fallback (MG-2784)

```cpp
namespace mg::ws {
enum class CloseCompactionOutcome { Done, Deferred, NotApplicable };
std::string_view closeCompactionOutcomeName(CloseCompactionOutcome o);  // done | deferred | not_applicable
struct CloseCompaction {
    CloseCompactionOutcome outcome = CloseCompactionOutcome::NotApplicable;
    bool sidecarsRemoved = false;
    int foldedFrames = 0;
    std::string message;  // one plain sentence, no path
};
class SqliteWorkspaceStore {
    // Explicit close: fold the journal, leave write-ahead logging when this is the only connection, close.
    // Errors: ws.store.busy (open transaction; nothing changed), ws.store.thread. After any return other than an error
    // the store is closed: later calls fail with ws.store.closed.
    Result<CloseCompaction> closeCompacted();
};
struct SqliteOptions { bool simulateMissingSidecarFailureForTest = false; /* read-only opens only */ };
struct SqliteDiagnostics { bool readOnlyFallback = false; std::string fallbackNotice; };
}
```

Never deletes or rewrites rows; never runs on its own. Tests: `backlog.r8_511.ac01`, `backlog.r8_511.ac02`.
