// Offline fallback choice (MG-462). See include/midigenesis/orchestration/offline_fallback.h.
#include "midigenesis/orchestration/offline_fallback.h"

#include <algorithm>

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::orch {

namespace {
constexpr std::size_t kScanLimit = 10000;

constexpr const char* kConsequence =
    "No request is sent. Earlier candidates and decisions of this work are kept unchanged. The task uses the offline "
    "provider (native algorithms) the next time you run or resume the session.";

bool offerableStatus(ws::TaskStatus s) {
    return s == ws::TaskStatus::Queued || s == ws::TaskStatus::Failed || s == ws::TaskStatus::Interrupted || s == ws::TaskStatus::Uncertain;
}

struct PendingPauseInfo {
    ws::ProviderAttemptId attempt;
    std::string role, profile, reason;
    bool matched = false;
};

void addSource(OfflineFallbackOffer& o, FallbackSource s) {
    if (std::find(o.sources.begin(), o.sources.end(), s) == o.sources.end()) o.sources.push_back(s);
}

std::string failureText(const OfflineFallbackOffer& o, const std::vector<std::string>& pauseReasons) {
    std::string out;
    auto add = [&](const std::string& s) { out += (out.empty() ? "" : "; ") + s; };
    for (auto s : o.sources) {
        switch (s) {
            case FallbackSource::TaskFailed: add("the task failed at its provider"); break;
            case FallbackSource::TaskInterrupted: add("the task was interrupted"); break;
            case FallbackSource::TaskUncertain: add("a request of the task may have been sent; its outcome is unknown"); break;
            case FallbackSource::ProviderPaused: {
                std::string reasons;
                for (const auto& r : pauseReasons) reasons += (reasons.empty() ? "" : ", ") + r;
                add("the provider paused this work (" + reasons + ")");
                break;
            }
        }
    }
    return out;
}
}  // namespace

std::string_view fallbackSourceName(FallbackSource s) {
    switch (s) {
        case FallbackSource::TaskFailed: return "task_failed";
        case FallbackSource::TaskInterrupted: return "task_interrupted";
        case FallbackSource::TaskUncertain: return "task_uncertain";
        case FallbackSource::ProviderPaused: return "provider_paused";
    }
    return "task_failed";
}

Result<std::vector<OfflineFallbackOffer>> offlineFallbackOffers(ws::WorkspaceStore& store) {
    // Pending pauses with the role and profile of their ledger attempts.
    auto pending = ws::ProviderPauseLog(store).pending();
    if (!pending.ok()) return pending.error();
    // Unknown outcomes that block a task (MG-341 pending decisions, MG-494 loop turns).
    auto decisions = ws::RequestJournal(store).pendingDecisions(kScanLimit);
    if (!decisions.ok()) return decisions.error();
    auto loops = ws::openLoops(store);
    if (!loops.ok()) return loops.error();

    auto rdr = store.read();
    if (!rdr.ok()) return rdr.error();
    auto& rd = *rdr.value();
    std::vector<PendingPauseInfo> pauses;
    for (const auto& p : pending.value()) {
        auto a = rd.providerAttempt(p.attempt);
        if (!a.ok()) return a.error();
        PendingPauseInfo info{p.attempt, {}, {}, std::string(ai::pauseReasonName(p.reason)), false};
        if (a.value()) {
            info.role = a.value()->role;
            info.profile = a.value()->providerProfile;
        }
        pauses.push_back(std::move(info));
    }
    auto unknownFor = [&](const ws::TaskId& t) {
        for (const auto& d : decisions.value())
            if (d.attempt.task == t && (d.outcome == ws::Outcome::Unknown || d.outcome == ws::Outcome::ResponseIncomplete)) return true;
        for (const auto& l : loops.value())
            if (l.task == t && l.status == ws::LoopStatus::DecisionNeeded) return true;
        return false;
    };

    std::vector<OfflineFallbackOffer> out;
    auto sessions = rd.sessions();
    if (!sessions.ok()) return sessions.error();
    for (const auto& s : sessions.value()) {
        if (s.status == ws::SessionStatus::Completed || s.status == ws::SessionStatus::Cancelled) continue;
        auto tasks = rd.tasks(s.id);
        if (!tasks.ok()) return tasks.error();
        for (const auto& t : tasks.value()) {
            if (!offerableStatus(t.status) || t.providerProfile == kOfflineProfile) continue;
            OfflineFallbackOffer o;
            o.key = t.id.str();
            o.task = t.id;
            o.session = s.id;
            o.role = t.role;
            o.providerProfile = t.providerProfile;
            if (t.status == ws::TaskStatus::Failed) addSource(o, FallbackSource::TaskFailed);
            if (t.status == ws::TaskStatus::Interrupted) addSource(o, FallbackSource::TaskInterrupted);
            if (t.status == ws::TaskStatus::Uncertain) addSource(o, FallbackSource::TaskUncertain);
            std::vector<std::string> reasons;
            for (auto& p : pauses) {
                if (p.role != t.role || p.profile != t.providerProfile) continue;
                p.matched = true;
                o.pauses.push_back(p.attempt);
                reasons.push_back(p.reason);
                addSource(o, FallbackSource::ProviderPaused);
            }
            if (o.sources.empty()) continue;  // a queued remote task without any failure: nothing to fall back from
            o.failure = failureText(o, reasons);
            o.consequence = kConsequence;
            if (unknownFor(t.id)) {
                o.blocked = true;
                o.blockedReason = "A request of this task has an unknown outcome and may already have been charged. Decide it "
                                  "first (retry or abandon) in the resume overview; nothing is resent automatically.";
            } else if (t.status == ws::TaskStatus::Uncertain) {
                o.blocked = true;
                o.blockedReason = "The task is uncertain: a request may have been sent. Decide the task (retry or abandon) "
                                  "first; nothing is resent automatically.";
            }
            out.push_back(std::move(o));
        }
    }
    for (const auto& p : pauses) {
        if (p.matched) continue;
        OfflineFallbackOffer o;
        o.key = p.attempt.str();
        o.role = p.role;
        o.providerProfile = p.profile;
        o.pauses.push_back(p.attempt);
        addSource(o, FallbackSource::ProviderPaused);
        o.failure = failureText(o, {p.reason});
        o.consequence = "No request is sent. The paused request is closed as continue offline; earlier candidates and "
                        "decisions are kept unchanged.";
        out.push_back(std::move(o));
    }
    return out;
}

OfflineFallback::OfflineFallback(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

Result<OfflineChoiceOutcome> OfflineFallback::chooseOffline(std::string_view key, const ws::Actor& actor) {
    using R = Result<OfflineChoiceOutcome>;
    if (actor.kind != ws::ActorKind::User)
        return R::fail("orch.fallback.not_permitted", "only the person chooses to continue offline; nothing was changed");
    auto offers = offlineFallbackOffers(*store_);
    if (!offers.ok()) return offers.error();
    const OfflineFallbackOffer* offer = nullptr;
    for (const auto& o : offers.value())
        if (o.key == key) offer = &o;
    if (!offer) return R::fail("orch.fallback.missing", "no current offline fallback offer has this key; nothing was changed");
    if (offer->blocked) return R::fail("orch.fallback.blocked", offer->blockedReason);
    OfflineChoiceOutcome out;
    if (offer->task) {
        ResumeRouter router(*store_, *ids_, clock_);
        auto a = router.switchProvider(*offer->task, kOfflineProfile, false, actor);
        if (!a.ok()) return a.error();
        out.assignment = a.value();
    }
    ws::ProviderPauseLog log(*store_, *ids_, clock_);
    for (const auto& p : offer->pauses) {
        auto r = log.resolve(p, ws::PauseResolution{ai::PauseChoice::ContinueOffline, {}, false}, actor);
        if (!r.ok()) {
            if (r.error().code == "ws.pause.resolved" || r.error().code == "ws.pause.missing") {
                out.skippedPauses.push_back(p);
                continue;
            }
            return r.error();  // the reassignment above stands; the pause stays reachable as a pause-only offer
        }
        out.resolvedPauses.push_back(p);
    }
    return out;
}

std::optional<HandoffScope> handoffScopeForOffer(const OfflineFallbackOffer& offer) {
    if (!offer.session) return std::nullopt;
    return HandoffScope{*offer.session, std::string{}, {}};
}

}  // namespace mg::orch
