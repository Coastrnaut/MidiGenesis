# Contract: cancellation (`include/midigenesis/orchestration/cancellation.h`)

```cpp
namespace mg::orch {
inline constexpr const char* kCancelRecordSchema = "mg.cancel/1";
inline constexpr const char* kCancelRecordEvent = "session.cancel_record";

class CancellationSignal {
public:
    std::stop_token token() const;
    bool cancel();                       // true for the call that requested the stop
    bool cancelled() const;
    using ProviderBinding = std::stop_callback<std::function<void()>>;
    std::unique_ptr<ProviderBinding> bindProvider(ai::ModelProvider& provider) const;  // calls provider.cancel() once
};
bool waitCancellable(std::stop_token token, std::chrono::milliseconds delay);       // true when cancelled

enum class StreamOutcome { Complete, Failed, Cancelled };
struct StreamRun { StreamOutcome outcome; std::size_t events; };
StreamRun consumeStream(std::stop_token token, const std::function<std::optional<std::string>()>& nextChunk,
                        ai::MessageStreamAccumulator& acc);
Status recordCancelledStream(ws::RequestJournal& journal, const ws::AttemptId& attempt, const ws::Usage& usage);

struct CancellationRecord { std::string actor, reason; std::vector<ws::TaskId> cancelled; std::vector<ws::AttemptId> inFlight,
                            abandoned, pendingNeverSent; std::size_t kept; ws::UtcTime at; };
class SessionCanceller {
public:
    SessionCanceller(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal,
                     ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<CancellationRecord> cancel(const ws::SessionId&, CancellationSignal&, const TaskActor&, std::string reason);
    Result<std::optional<CancellationRecord>> record(const ws::SessionId&);
    Status admit(const ws::SessionId&);
};
}
```

Errors: `orch.cancel.actor` (agents), `orch.cancel.reason`, `orch.cancel.cancelled`, `orch.cancel.record`,
`orch.session.*`, `ws.journal.*`, `ws.store.*`.
