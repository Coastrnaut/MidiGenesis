// Resume routing (MG-494). See include/midigenesis/orchestration/resume_routing.h.
#include "midigenesis/orchestration/resume_routing.h"

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::orch {

namespace {
constexpr std::size_t kOverviewLimit = 10000;

Error refuse(const char* code, std::string message) { return Error{code, std::move(message)}; }
}  // namespace

std::string_view resumeItemKindName(ResumeItemKind k) {
    switch (k) {
        case ResumeItemKind::Request: return "request";
        case ResumeItemKind::Pause: return "pause";
        case ResumeItemKind::ToolLoop: return "tool_loop";
    }
    return "request";
}

Result<ResumeOverview> resumeOverview(ws::WorkspaceStore& store) {
    ResumeOverview out;
    // MG-341 decisions (read-only by contract).
    ws::RequestJournal journal(store);
    auto pending = journal.pendingDecisions(kOverviewLimit);
    if (!pending.ok()) return pending.error();
    for (const auto& d : pending.value()) {
        ResumeItem i;
        i.kind = ResumeItemKind::Request;
        i.task = d.attempt.task;
        i.id = d.attempt.id.str();
        i.state = std::string(ws::outcomeName(d.outcome));
        i.billable = d.billable;
        for (auto c : d.choices) i.choices.emplace_back(ws::resolutionName(c));
        i.explanation = d.explanation;
        out.items.push_back(std::move(i));
    }
    // MG-493 pauses.
    auto pauses = ws::ProviderPauseLog(store).pending();
    if (!pauses.ok()) return pauses.error();
    for (const auto& p : pauses.value()) {
        ResumeItem i;
        i.kind = ResumeItemKind::Pause;
        i.id = p.attempt.str();
        i.state = std::string(ai::pauseReasonName(p.reason));
        for (auto c : p.choices) i.choices.emplace_back(ai::pauseChoiceName(c));
        i.explanation = "The provider paused this work (" + i.state + "); nothing is sent until you choose.";
        out.items.push_back(std::move(i));
    }
    // MG-494 interrupted tool loops.
    auto loops = ws::openLoops(store);
    if (!loops.ok()) return loops.error();
    for (const auto& l : loops.value()) {
        ResumeItem i;
        i.kind = ResumeItemKind::ToolLoop;
        i.task = l.task;
        i.id = l.loop;
        i.state = std::string(ws::loopStatusName(l.status));
        if (l.status == ws::LoopStatus::DecisionNeeded) {
            i.choices = {"retry", "abandon"};
            i.explanation = "A model turn of this tool loop was sent but its answer was not saved. It may already have been charged; "
                            "retrying may charge again and the new answer may differ.";
        } else {
            i.choices = {"resume"};
            i.explanation = "This tool loop was interrupted. Resuming reuses every saved answer and tool result; only turns not yet "
                            "answered are sent.";
        }
        out.items.push_back(std::move(i));
    }
    return out;
}

ResumeRouter::ResumeRouter(ws::WorkspaceStore& store, ws::IdGenerator& ids, Clock clock) : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

Result<AssignmentRecord> ResumeRouter::switchProvider(const ws::TaskId& task, std::string targetProfile, bool consentConfirmed,
                                                      const ws::Actor& actor) {
    auto p = prepareSwitch(task, std::move(targetProfile), consentConfirmed, actor);
    if (!p.ok()) return p.error();
    auto& s = p.value();
    return AssignmentService(*store_, *ids_, clock_).reassign(task, s.expectedVersion, std::move(s.next), TaskActor::user(), std::move(s.reason));
}

Result<PreparedSwitch> ResumeRouter::prepareSwitch(const ws::TaskId& task, std::string targetProfile, bool consentConfirmed,
                                                   const ws::Actor& actor) {
    if (actor.kind != ws::ActorKind::User)
        return refuse("orch.resume.not_permitted", "only the person switches the provider of unfinished work; nothing was changed");
    AssignmentService assignments(*store_, *ids_, clock_);
    auto current = assignments.current(task);
    if (!current.ok()) return current.error();
    if (current.value().assignment.providerProfile == targetProfile)
        return refuse("orch.resume.same_profile", "the task already uses this provider profile");
    if (!isValidProviderProfileId(targetProfile))
        return refuse("orch.assign.profile", "a provider profile is 'offline' or an opaque id 'pp_' + 16 lowercase hex digits");
    if (targetProfile != kOfflineProfile && !consentConfirmed)
        return refuse("orch.resume.consent", "the consent check for the new provider has not succeeded; nothing was changed");
    // Unknown outcomes are decided first: they may already have been charged at the old provider.
    ws::RequestJournal journal(*store_);
    auto pending = journal.pendingDecisions(kOverviewLimit);
    if (!pending.ok()) return pending.error();
    for (const auto& d : pending.value())
        if (d.attempt.task == task && (d.outcome == ws::Outcome::Unknown || d.outcome == ws::Outcome::ResponseIncomplete))
            return refuse("orch.resume.unresolved", "a request of this task has an unknown outcome; retry or abandon it first");
    auto loops = ws::openLoops(*store_);
    if (!loops.ok()) return loops.error();
    for (const auto& l : loops.value())
        if (l.task == task && l.status == ws::LoopStatus::DecisionNeeded)
            return refuse("orch.resume.unresolved", "a tool-loop turn of this task has an unknown outcome; retry or abandon it first");
    TaskAssignment next = current.value().assignment;
    next.providerProfile = targetProfile;
    const std::string reason = targetProfile == kOfflineProfile ? "resume: continue offline" : "resume: provider switch; consent confirmed";
    return PreparedSwitch{task, current.value().version, std::move(next), reason};
}

}  // namespace mg::orch
