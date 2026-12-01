# Contract: request intent journal (MG-340)

```cpp
namespace mg::ws {
enum class ResponseState { None, Incomplete, Complete };       // none | incomplete | complete
enum class Resolution { Send, Retry, Abandon };                // send | retry | abandon
struct JournalEntry { /* see data-model.md */ };
// StoreReader:      Result<std::optional<JournalEntry>> journalEntry(const AttemptId&);
//                   Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId&);
// StoreTransaction: Status insertJournalEntry(const JournalEntry&);  Status updateJournalEntry(const JournalEntry&);

struct IntentInput {
    TaskId task;
    std::int64_t reserveMicros = 0;               // >= 0
    bool billable = true;
    std::string requestDigest;                    // SHA-256 hex of the exact request bytes (64 lowercase hex)
    std::optional<std::int64_t> budgetLimitMicros;  // session limit; refuse above it
    std::optional<AttemptId> retryOf;             // MG-341 explicit retry
};
struct Intent { AttemptId attempt; EventId event; std::int64_t sessionCountedMicros; };
class DispatchPermit {                            // only RequestJournal can create one
public:
    const AttemptId& attempt() const; const std::string& requestDigest() const;
};
struct BudgetUsage { std::int64_t countedMicros = 0, reservedOpenMicros = 0, knownSpentMicros = 0; std::size_t attempts = 0; };

class RequestJournal {
    // ... MG-339 members ...
    void setSaveTracker(const SaveTracker* tracker);                // MG-337 integration; nullptr disables
    Result<Intent> recordIntent(const IntentInput& in);             // ws.journal.invalid|not_found|budget|persistence, ws.service.read_only, ws.store.*
    Result<DispatchPermit> beginDispatch(const AttemptId& attempt); // ws.journal.state|not_found, ws.store.*
    Status dispatch(const AttemptId& attempt, const std::function<Status(const DispatchPermit&)>& send);
    Result<BudgetUsage> budgetUsage(const SessionId& session);
};
}
```

Events: `attempt.intent` (subject attempt; payload task, billable, reserved), `attempt.dispatched` (subject attempt).

Crash child scenarios: `intent-committed`, `dispatch-marked`, `after-send`; the stand-in sender appends
`<attempt id>` to `<db>.requests.log` and flushes before READY.
