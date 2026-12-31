// Provider pauses (MG-493). See include/midigenesis/workspace/provider_pause.h.
#include "midigenesis/workspace/provider_pause.h"

#include <algorithm>
#include <optional>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/writer_queue.h"

namespace mg::ws {
namespace {

constexpr std::string_view kPaused = "provider.paused";
constexpr std::string_view kResolved = "provider.pause_resolved";
constexpr std::size_t kEventScan = 1'000'000;  // all events; pauses are rare

std::string bounded(std::string s, std::size_t n) { return s.size() <= n ? s : s.substr(0, n); }

struct Scan {
    std::vector<PendingPause> pending;            // oldest first
    std::set<std::string> resolved;               // attempt ids
    std::set<std::string> paused;
};

Result<Scan> scan(StoreReader& r) {
    auto events = r.events(kEventScan);
    if (!events.ok()) return events.error();
    Scan s;
    std::vector<PendingPause> all;
    // events() is newest first; walk oldest first.
    for (auto it = events.value().rbegin(); it != events.value().rend(); ++it) {
        if (!it->subject) continue;
        if (it->kind == kResolved) {
            s.resolved.insert(*it->subject);
            continue;
        }
        if (it->kind != kPaused) continue;
        auto j = Json::parse(it->payload);
        auto id = ProviderAttemptId::parse(*it->subject);
        if (!j.ok() || !j.value().isObject() || !id.ok()) return Result<Scan>::fail("ws.store.corrupt", "malformed pause event");
        const auto& o = j.value().asObject();
        auto get = [&](const char* k) -> const Json* {
            auto f = o.find(k);
            return f == o.end() ? nullptr : &f->second;
        };
        PendingPause p;
        p.attempt = id.value();
        auto reason = get("reason") ? mg::ai::pauseReasonFromName(get("reason")->asString()) : std::nullopt;
        if (!reason) return Result<Scan>::fail("ws.store.corrupt", "pause event without a reason");
        p.reason = *reason;
        if (auto* c = get("failure_code")) p.failureCode = c->asString();
        if (auto* h = get("http_status")) p.httpStatus = static_cast<int>(h->asInt());
        if (auto* w = get("retry_after_ms")) p.retryAfterMs = static_cast<int>(w->asInt());
        if (auto* ch = get("choices"); ch && ch->isArray())
            for (const auto& c : ch->asArray())
                if (auto pc = mg::ai::pauseChoiceFromName(c.asString())) p.choices.push_back(*pc);
        p.pausedAt = it->createdAt;
        s.paused.insert(*it->subject);
        all.push_back(std::move(p));
    }
    for (auto& p : all)
        if (!s.resolved.count(p.attempt.str())) s.pending.push_back(std::move(p));
    return s;
}

}  // namespace

ProviderPauseLog::ProviderPauseLog(WorkspaceStore& store, IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

UtcTime ProviderPauseLog::now() const { return clock_ ? clock_() : utcNow(); }

Status ProviderPauseLog::record(const ProviderAttemptId& attempt, const mg::ai::FailoverDecision& d, const mg::ai::ProviderFailure& f) {
    if (d.action != mg::ai::FailoverAction::Pause || !d.reason) return Status::fail("ws.pause.reason", "only a pause decision is recorded");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto a = tx.value()->providerAttempt(attempt);
    if (!a.ok()) return a.error();
    if (!a.value()) return Status::fail("ws.pause.attempt", "unknown provider attempt " + attempt.str());
    auto s = scan(*tx.value());
    if (!s.ok()) return s.error();
    if (s.value().paused.count(attempt.str())) return Status::fail("ws.pause.exists", "this attempt is already paused");
    JsonArray choices;
    for (auto c : d.choices) choices.push_back(Json(std::string(mg::ai::pauseChoiceName(c))));
    const Json payload(JsonObject{{"reason", Json(std::string(mg::ai::pauseReasonName(*d.reason)))},
                                  {"failure_code", Json(bounded(f.code, 64))},
                                  {"http_status", Json(static_cast<std::int64_t>(f.httpStatus))},
                                  {"retry_after_ms", Json(static_cast<std::int64_t>(d.retryAfterMs))},
                                  {"choices", Json(choices)},
                                  {"explanation", Json(bounded(d.explanation, 1000))}});
    auto id = ids_->next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (auto st = tx.value()->appendEvent(EventRecord{id.value(), std::string(kPaused), attempt.str(), payload.dump(), now()}); !st.ok())
        return st;
    return tx.value()->commit();
}

Result<std::vector<PendingPause>> ProviderPauseLog::pending() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto s = scan(*rd.value());
    if (!s.ok()) return s.error();
    return std::move(s.value().pending);
}

namespace {
// MG-5239: what a request may cost at the prices of today: its old token estimate, each input token at the dearer of the ordinary
// price and the price of stored input. Nothing without a full price of the model.
std::optional<std::int64_t> costToday(const ProviderAttemptRecord& a, const mg::ai::PriceTable& prices) {
    mg::ai::TokenUsage plain, stored;
    plain.inputTokens = stored.cacheCreationInputTokens = a.reservedInputTokens;
    plain.outputTokens = stored.outputTokens = a.reservedOutputTokens;
    auto cost = costToMicros(mg::ai::estimateCost(plain, prices, a.model), true);
    if (const auto more = costToMicros(mg::ai::estimateCost(stored, prices, a.model), true); cost && more) cost = std::max(*cost, *more);
    return cost;
}
}  // namespace

Result<PauseOutcome> ProviderPauseLog::resolve(const ProviderAttemptId& attempt, const PauseResolution& res, const Actor& caller) {
    using R = Result<PauseOutcome>;
    if (caller.kind != ActorKind::User) return R::fail("ws.pause.not_authorized", "only the musician can resolve a paused request");
    PendingPause pause;
    ProviderAttemptRecord original;
    {
        auto rd = store_->read();
        if (!rd.ok()) return rd.error();
        auto s = scan(*rd.value());
        if (!s.ok()) return s.error();
        if (s.value().resolved.count(attempt.str())) return R::fail("ws.pause.resolved", "this pause was already resolved");
        auto it = std::find_if(s.value().pending.begin(), s.value().pending.end(), [&](const PendingPause& p) { return p.attempt == attempt; });
        if (it == s.value().pending.end()) return R::fail("ws.pause.missing", "no pause for attempt " + attempt.str());
        pause = *it;
        auto a = rd.value()->providerAttempt(attempt);
        if (!a.ok()) return a.error();
        if (!a.value()) return R::fail("ws.pause.missing", "the paused attempt no longer exists");
        original = *a.value();
    }
    if (std::find(pause.choices.begin(), pause.choices.end(), res.choice) == pause.choices.end())
        return R::fail("ws.pause.choice", "that choice was not offered for this pause");
    PauseOutcome out;
    out.choice = res.choice;
    JsonObject payload{{"choice", Json(std::string(mg::ai::pauseChoiceName(res.choice)))}, {"actor", Json(caller.label())}};
    if (res.choice == mg::ai::PauseChoice::SwitchProvider) {
        if (res.targetProfile.empty() || res.targetProfile == original.providerProfile)
            return R::fail("ws.pause.profile", "switching needs a different provider profile (accounts are never switched to evade limits)");
        if (!res.consentConfirmed) return R::fail("ws.pause.consent", "the other provider needs your consent first");
        payload.emplace("target_profile", Json(bounded(res.targetProfile, 64)));
        payload.emplace("consent_confirmed", Json(true));
    }
    if (res.choice == mg::ai::PauseChoice::WaitAndRetry) {
        // A new, separately reserved attempt: visible, counted, refused when the budget is exhausted.
        std::string label;
        {
            auto rd = store_->read();
            if (!rd.ok()) return rd.error();
            auto b = rd.value()->providerBudget(original.sessionBudget);
            if (!b.ok()) return b.error();
            if (!b.value()) return R::fail("ws.pause.missing", "the attempt's budget no longer exists");
            label = b.value()->sessionLabel;
        }
        ReservationRequest rq;
        rq.sessionLabel = label;
        rq.role = original.role;
        rq.providerProfile = original.providerProfile;
        rq.model = original.model;
        rq.inputTokens = original.reservedInputTokens;
        rq.outputTokens = original.reservedOutputTokens;
        rq.retainedContextTokens = original.retainedContextTokens;
        if (original.reservedCostMicros) {  // MG-5239: a request that never had a price stays without one
            const auto today = costToday(original, res.prices);
            if (!today) return R::fail("ws.pause.price", "the price of this model isn't known now, so the request can't be reserved; the pause stays open");
            rq.costMicros = std::max(*original.reservedCostMicros, *today);
        }
        auto fresh = ProviderBudgetLedger(*store_, *ids_, clock_).reserve(rq);
        if (!fresh.ok()) return fresh.error();
        out.newAttempt = fresh.value();
        payload.emplace("new_attempt", Json(fresh.value().id.str()));
    }
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto s = scan(*tx.value());  // re-check inside the write transaction
    if (!s.ok()) return s.error();
    if (s.value().resolved.count(attempt.str())) return R::fail("ws.pause.resolved", "this pause was already resolved");
    auto id = ids_->next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (auto st = tx.value()->appendEvent(EventRecord{id.value(), std::string(kResolved), attempt.str(), Json(payload).dump(), now()}); !st.ok())
        return st.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return out;
}

Status QueuedPausePort::record(const ProviderAttemptId& a, const mg::ai::FailoverDecision& d, const mg::ai::ProviderFailure& f) {
    return queue_.submit<Unit>([a, d, f](WorkspaceService& svc) { return ProviderPauseLog(svc.store()).record(a, d, f); }).get();
}

FailoverPolicyProvider::FailoverPolicyProvider(mg::ai::ModelProvider& inner, ProviderPausePort* port, AttemptSource attempts, KeyFileActive keyFile)
    : inner_(inner), port_(port), attempts_(std::move(attempts)), keyFile_(std::move(keyFile)) {}

mg::ai::StructuredResponse FailoverPolicyProvider::send(const mg::ai::StructuredRequest& req) {
    last_.reset();
    recordError_.reset();
    mg::ai::StructuredResponse r = inner_.send(req);
    if (r.ok) return r;
    auto d = mg::ai::decideFailover(r.failure, keyFile_ ? keyFile_() : false);
    last_ = d;
    if (d.action != mg::ai::FailoverAction::Pause) return r;
    r.failure.retryable = false;  // no layer may retry a pause automatically
    r.failure.message += " - paused: " + d.explanation;
    if (port_) {
        const auto attempt = attempts_ ? attempts_() : std::nullopt;
        if (attempt) {
            if (auto st = port_->record(*attempt, d, r.failure); !st.ok()) recordError_ = st.error();
        }
    }
    return r;
}

}  // namespace mg::ws
