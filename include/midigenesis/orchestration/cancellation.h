#pragma once
// Cancellation semantics (MG-371). Contract: specs/371-mg-371-cancellation-semantics/contracts/cancellation.md.
// One cooperative cancellation signal per session run (C++20 stop source / stop token / stop callback): providers are
// told through a stop callback that calls their cancel() once, stream consumers poll the token between server-sent
// events (MG-175 accumulator) and stop at the next event, and waiting workers are woken by an interruptible wait. A
// cancelled stream never yields a result; its request is recorded response-incomplete (MG-341), so the person later
// decides whether to retry or abandon it - nothing retries by itself. Cancelling a session writes one durable record
// (cancelled tasks, requests in flight, never-sent requests abandoned by the person or left for the person when the
// system cancels, completed tasks kept) and then the MG-359 cancel; completed tasks, candidates, staged versions,
// checkpoints and decisions are not touched; requests dispatched before the cancel stay MG-341 decisions. After the
// cancel no request is admitted for the session. Part of mg_core: no Qt, no network.
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/stream.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCancelRecordSchema = "mg.cancel/1";
inline constexpr const char* kCancelRecordEvent = "session.cancel_record";
inline constexpr const char* kCancelledStreamCode = "stream.cancelled";

class CancellationSignal {
public:
    using ProviderBinding = std::stop_callback<std::function<void()>>;
    std::stop_token token() const { return source_.get_token(); }
    // True for the call that requested the stop; later calls return false.
    bool cancel() { return source_.request_stop(); }
    bool cancelled() const { return source_.stop_requested(); }
    // Calls provider.cancel() once when the signal is cancelled (at once when it already is). The provider must outlive
    // the binding; destroying the binding unregisters it.
    std::unique_ptr<ProviderBinding> bindProvider(ai::ModelProvider& provider) const;

private:
    std::stop_source source_;
};

// Waits up to `delay`; returns true as soon as `token` is cancelled (false after the full delay otherwise).
bool waitCancellable(std::stop_token token, std::chrono::milliseconds delay);

enum class StreamOutcome { Complete, Failed, Cancelled };
std::string_view streamOutcomeName(StreamOutcome o);  // complete | failed | cancelled
struct StreamRun {
    StreamOutcome outcome = StreamOutcome::Failed;
    std::size_t events = 0;  // events given to the accumulator
};
// Feeds the chunks returned by `nextChunk` (nullopt = end of stream) through an SSE decoder into `acc`, checking the
// token before every chunk and every event. Cancelled: stops at once; the accumulator's partial text is display-only.
StreamRun consumeStream(std::stop_token token, const std::function<std::optional<std::string>()>& nextChunk, ai::MessageStreamAccumulator& acc);
// MG-341: the cancelled stream's request is recorded response-incomplete (code stream.cancelled).
Status recordCancelledStream(ws::RequestJournal& journal, const ws::AttemptId& attempt, const ws::Usage& usage);

struct CancellationRecord {
    std::string actor;
    std::string reason;
    std::vector<ws::TaskId> cancelled;          // non-final tasks at cancel time
    std::vector<ws::AttemptId> inFlight;         // dispatched requests without an answer (may have been charged)
    std::vector<ws::AttemptId> abandoned;        // never-sent requests abandoned by the person
    std::vector<ws::AttemptId> pendingNeverSent;  // never-sent requests left for the person (system cancel)
    std::size_t kept = 0;                        // succeeded tasks, unchanged
    ws::UtcTime at;
    bool operator==(const CancellationRecord&) const = default;
};

// MG-2469: a candidate stored after the cancel for a task the cancel record lists as cancelled (a worker already past
// the provider). Kept, never applied; ids, hash and time only.
struct LateCandidate {
    ws::TaskId task;
    ws::RevisionId candidateRevision;
    std::string candidateHash;
    ws::UtcTime createdAt;
    bool operator==(const LateCandidate&) const = default;
};

class SessionCanceller {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services and the journal must share one store and outlive the canceller.
    SessionCanceller(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal,
                     ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Trips `signal` first (providers and workers stop), then records and cancels. Idempotent: a second call returns
    // the stored record. Errors: orch.cancel.actor (agents), orch.cancel.reason, orch.session.*, ws.journal.*, ws.store.*.
    Result<CancellationRecord> cancel(const ws::SessionId& session, CancellationSignal& signal, const TaskActor& actor, std::string reason);
    // `whole` (MG-5313): StoreReader::whole of the reader that it used; admit() asks it, a cancel doesn't.
    Result<std::optional<CancellationRecord>> record(const ws::SessionId& session, Status* whole = nullptr);
    // MG-2469: the session's late candidates (record task order, then store order; createdAt at or after the record
    // time); empty without a cancel record. Read-only: never admits, sends or resends anything.
    Result<std::vector<LateCandidate>> lateCandidates(const ws::SessionId& session);
    // Refused (orch.cancel.cancelled) once a cancellation record exists or the session status is cancelled.
    Status admit(const ws::SessionId& session);

private:
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::RequestJournal* journal_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
