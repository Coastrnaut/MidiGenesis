// Cancellation semantics (MG-371). See include/midigenesis/orchestration/cancellation.h and
// specs/371-mg-371-cancellation-semantics/contracts/cancellation.md.
#include "midigenesis/orchestration/cancellation.h"

#include <condition_variable>
#include <mutex>

#include "midigenesis/core/json.h"

namespace mg::orch {

namespace {
// The MG-359 lifecycle owns tasks.status; resolving a request leaves the task row to the session (MG-341 option).
ws::ResolveOptions keepTaskRow() {
    ws::ResolveOptions o;
    o.keepTaskStatus = true;
    return o;
}
Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

Json ids(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

template <class Id>
std::vector<std::string> strs(const std::vector<Id>& v) {
    std::vector<std::string> out;
    for (const auto& i : v) out.push_back(i.str());
    return out;
}

template <class Id>
Result<std::vector<Id>> parseIds(const Json& a) {
    std::vector<Id> out;
    if (!a.isArray()) return fail("orch.cancel.record", "malformed cancellation record");
    for (const auto& v : a.asArray()) {
        auto id = Id::parse(v.asString());
        if (!id.ok()) return fail("orch.cancel.record", "malformed id in the cancellation record");
        out.push_back(id.value());
    }
    return out;
}

Json recordJson(const CancellationRecord& r) {
    Json j = Json::object();
    j["schema"] = Json(kCancelRecordSchema);
    j["actor"] = Json(r.actor);
    j["reason"] = Json(r.reason);
    j["cancelled"] = ids(strs(r.cancelled));
    j["inFlight"] = ids(strs(r.inFlight));
    j["abandoned"] = ids(strs(r.abandoned));
    j["pendingNeverSent"] = ids(strs(r.pendingNeverSent));
    j["kept"] = Json(static_cast<std::int64_t>(r.kept));
    return j;
}

Result<CancellationRecord> recordFrom(const Json& j, ws::UtcTime at) {
    if (j["schema"].asString() != kCancelRecordSchema) return fail("orch.cancel.record", "malformed cancellation record");
    CancellationRecord r;
    r.actor = j["actor"].asString();
    r.reason = j["reason"].asString();
    auto c = parseIds<ws::TaskId>(j["cancelled"]);
    auto f = parseIds<ws::AttemptId>(j["inFlight"]);
    auto a = parseIds<ws::AttemptId>(j["abandoned"]);
    auto p = parseIds<ws::AttemptId>(j["pendingNeverSent"]);
    if (!c.ok()) return c.error();
    if (!f.ok()) return f.error();
    if (!a.ok()) return a.error();
    if (!p.ok()) return p.error();
    r.cancelled = std::move(c).take();
    r.inFlight = std::move(f).take();
    r.abandoned = std::move(a).take();
    r.pendingNeverSent = std::move(p).take();
    r.kept = static_cast<std::size_t>(j["kept"].asInt());
    r.at = at;
    return r;
}
}  // namespace

std::unique_ptr<CancellationSignal::ProviderBinding> CancellationSignal::bindProvider(ai::ModelProvider& provider) const {
    ai::ModelProvider* p = &provider;
    return std::make_unique<ProviderBinding>(source_.get_token(), std::function<void()>([p] { p->cancel(); }));
}

bool waitCancellable(std::stop_token token, std::chrono::milliseconds delay) {
    std::mutex m;
    std::condition_variable_any cv;
    std::unique_lock lock(m);
    // Returns the predicate's value: false after the full delay, true when a stop was requested.
    cv.wait_for(lock, token, delay, [] { return false; });
    return token.stop_requested();
}

std::string_view streamOutcomeName(StreamOutcome o) {
    switch (o) {
        case StreamOutcome::Complete: return "complete";
        case StreamOutcome::Failed: return "failed";
        case StreamOutcome::Cancelled: return "cancelled";
    }
    return "failed";
}

StreamRun consumeStream(std::stop_token token, const std::function<std::optional<std::string>()>& nextChunk, ai::MessageStreamAccumulator& acc) {
    StreamRun run;
    ai::SseDecoder decoder;
    while (true) {
        if (token.stop_requested()) {
            run.outcome = StreamOutcome::Cancelled;
            return run;
        }
        auto chunk = nextChunk();
        if (!chunk) break;
        std::vector<ai::SseEvent> events;
        if (!decoder.feed(*chunk, events)) {
            run.outcome = StreamOutcome::Failed;
            return run;
        }
        for (const auto& e : events) {
            if (token.stop_requested()) {
                run.outcome = StreamOutcome::Cancelled;
                return run;
            }
            ++run.events;
            if (!acc.onEvent(e)) {
                run.outcome = StreamOutcome::Failed;
                return run;
            }
        }
    }
    run.outcome = acc.complete() ? StreamOutcome::Complete : StreamOutcome::Failed;
    return run;
}

Status recordCancelledStream(ws::RequestJournal& journal, const ws::AttemptId& attempt, const ws::Usage& usage) {
    return journal.recordIncomplete(attempt, kCancelledStreamCode, usage);
}

SessionCanceller::SessionCanceller(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, ws::IdGenerator& ids,
                                   Clock clock)
    : song_(&song), sessions_(&sessions), journal_(&journal), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime SessionCanceller::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<std::optional<CancellationRecord>> SessionCanceller::record(const ws::SessionId& session, Status* whole) {
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto evs = reader.value()->eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    std::optional<CancellationRecord> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kCancelRecordEvent) continue;
        auto parsed = Json::parse(e.payload);
        if (!parsed.ok()) return fail("orch.cancel.record", "unreadable cancellation record");
        auto r = recordFrom(parsed.value(), e.createdAt);
        if (!r.ok()) return r.error();
        out = std::move(r).take();
    }
    if (whole) *whole = reader.value()->whole();
    return out;
}

Result<std::vector<LateCandidate>> SessionCanceller::lateCandidates(const ws::SessionId& session) {
    auto rec = record(session);
    if (!rec.ok()) return rec.error();
    std::vector<LateCandidate> out;
    if (!rec.value()) return out;
    const CancellationRecord& r = *rec.value();
    for (const auto& task : r.cancelled) {
        auto stored = listCandidates(*song_, task);
        if (!stored.ok()) return stored.error();
        for (const auto& c : stored.value())
            if (c.record.createdAt >= r.at)
                out.push_back(LateCandidate{c.record.task, c.record.candidateRevision, c.record.candidateHash, c.record.createdAt});
    }
    return out;
}

Status SessionCanceller::admit(const ws::SessionId& session) {
    Status whole = okStatus();
    auto existing = record(session, &whole);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return fail("orch.cancel.cancelled", "the session was cancelled; no request is sent");
    auto view = sessions_->load(session);
    if (!view.ok()) return whole.ok() ? view.error() : whole.error();  // a session that doesn't fit together often follows from records read in part
    if (view.value().record.status == ws::SessionStatus::Cancelled)
        return fail("orch.cancel.cancelled", "the session was cancelled; no request is sent");
    return whole;
}

Result<CancellationRecord> SessionCanceller::cancel(const ws::SessionId& session, CancellationSignal& signal, const TaskActor& actor,
                                                    std::string reason) {
    if (actor.kind == TaskActorKind::Agent) return fail("orch.cancel.actor", "agents cannot cancel a session");
    if (auto s = checkTransitionReason(reason); !s.ok()) return fail("orch.cancel.reason", s.error().message);
    // Stop providers and workers first: nothing new is sent while the record is written.
    signal.cancel();
    auto existing = record(session);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return *existing.value();
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    CancellationRecord r;
    r.actor = actor.label();
    r.reason = reason;
    r.at = now();
    for (const auto& t : v.tasks) {
        if (t.state == TaskState::Succeeded) ++r.kept;
        if (!isFinalTaskState(t.state)) r.cancelled.push_back(t.record.id);
    }
    std::vector<ws::AttemptId> intents;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto attempts = reader.value()->attemptsForSession(session);
        if (!attempts.ok()) return attempts.error();
        for (const auto& a : attempts.value()) {
            if (a.state == ws::DispatchState::Dispatched) r.inFlight.push_back(a.id);
            if (a.state == ws::DispatchState::Intent) intents.push_back(a.id);
        }
    }
    for (const auto& a : intents) {
        if (actor.kind == TaskActorKind::User) {
            auto res = journal_->resolve(a, ws::Resolution::Abandon, ws::Actor::user(), keepTaskRow());
            if (!res.ok()) return res.error();
            r.abandoned.push_back(a);
        } else {
            r.pendingNeverSent.push_back(a);
        }
    }
    {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kCancelRecordEvent, session.str(), recordJson(r).dump(), r.at}); !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    if (v.record.status != ws::SessionStatus::Cancelled && v.record.status != ws::SessionStatus::Completed)
        if (auto s = sessions_->cancel(session, actor, reason); !s.ok()) return s.error();
    return r;
}

}  // namespace mg::orch
