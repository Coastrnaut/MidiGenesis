// AI activity view (MG-595). See include/midigenesis/orchestration/ai_activity.h.
#include "midigenesis/orchestration/ai_activity.h"

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/progress_map.h"
#include "midigenesis/orchestration/result_summaries.h"
#include "midigenesis/orchestration/role_task_cards.h"
#include "midigenesis/workspace/cost_token_view.h"

#include <algorithm>
#include <set>

namespace mg::orch {

namespace {

bool openStatus(ws::SessionStatus s) {
    return s == ws::SessionStatus::Active || s == ws::SessionStatus::Paused || s == ws::SessionStatus::Interrupted;
}

std::string firstLine(const std::string& s) {
    std::string out = s.substr(0, s.find('\n'));
    if (out.size() > 80) out = out.substr(0, 77) + "...";
    return out;
}

std::string modeName(ws::SessionMode m) {
    switch (m) {
        case ws::SessionMode::Guided: return "guided";
        case ws::SessionMode::Collaborative: return "collaborative";
        case ws::SessionMode::Autonomous: return "autonomous";
    }
    return "guided";
}

}  // namespace

std::string_view activityLinkKindName(ActivityLinkKind k) {
    switch (k) {
        case ActivityLinkKind::Task: return "task";
        case ActivityLinkKind::Session: return "session";
        case ActivityLinkKind::Approval: return "approval";
        case ActivityLinkKind::Cost: return "cost";
        case ActivityLinkKind::Action: return "action";
    }
    return "session";
}

std::string ActivityTask::text() const {
    std::string t = state + " - " + role + " - " + key + " (" + region + ") - " + provider + ", " + model;
    if (state == "uncertain") t += " - may have been sent; never resent automatically";
    else if (state == "interrupted") t += " - stopped; continues only when you resume it";
    else if (dispatchIntent) t += " - a provider request may be in flight";
    return t;
}

std::string ActivitySession::progressText() const {
    std::string t = std::to_string(finished) + " of " + std::to_string(total) + " tasks finished";
    std::vector<std::string> parts;
    auto add = [&](std::size_t n, const char* what) {
        if (n) parts.push_back(std::to_string(n) + " " + what);
    };
    add(running, "running");
    add(waiting, "waiting approval");
    add(uncertain, "uncertain");
    add(interrupted, "interrupted");
    add(failed, "failed");
    add(queued, "queued");
    if (!parts.empty()) {
        t += " (";
        for (std::size_t i = 0; i < parts.size(); ++i) t += (i ? ", " : "") + parts[i];
        t += ")";
    }
    return t;
}

std::string ActivitySession::text() const {
    std::string t = (label.empty() ? std::string("Song session") : label) + " - " + mode + ", " + status + " - " + progressText();
    if (accepted || rejected || waitingResults)
        t += "; results: " + std::to_string(accepted) + " accepted, " + std::to_string(rejected) + " rejected, " + std::to_string(waitingResults) +
             " waiting";
    return t;
}

std::string ActivityCost::text() const {
    std::string t = "Budget period " + label + (budgetExists ? "" : " (no budget recorded)") + ": " + std::to_string(attempts) + " recorded attempt" +
                    (attempts == 1 ? "" : "s");
    if (openAttempts) t += ", " + std::to_string(openAttempts) + " open";
    if (uncertainAttempts) t += ", " + std::to_string(uncertainAttempts) + " uncertain";
    t += ". " + totals + " Costs are estimates from your prices and the recorded usage; the provider's bill is not known here.";
    // MG-2583: what was never recorded is named, never shown as zero.
    if (unknownCostAttempts || unknownUsageAttempts) {
        auto n = [](int k) { return std::to_string(k) + (k == 1 ? " attempt" : " attempts"); };
        t += " Unknown: cost of " + n(unknownCostAttempts) + ", token use of " + n(unknownUsageAttempts) + "; they are not counted as zero.";
        if (unknownCostAttempts > 0 && knownCostAttempts == 0)
            t += " The cost is unknown.";
    }
    return t;
}

std::string ActivityCancelled::text() const {
    std::string t = (label.empty() ? std::string("Song session") : label) + " - " + mode + ", cancelled at " + ws::formatUtc(cancelledAt) + " - ";
    if (requestsAfter == 0) return t + "no provider request was recorded after the cancel";
    return t + std::to_string(requestsAfter) + (requestsAfter == 1 ? " provider request by its roles was" : " provider requests by its roles were") +
           " recorded after the cancel";
}

bool AiActivity::empty() const {
    return now.empty() && sessions.empty() && settledSessions == 0 && approvals.empty() && !cost && actions.empty() && cancelled.empty() &&
           earlierCancelled == 0 && refused.empty();
}

std::string AiActivity::summary() const {
    if (empty()) return "idle";
    std::size_t uncertain = 0, working = 0, interrupted = 0;
    for (const auto& t : now) {
        uncertain += t.state == "uncertain" ? 1 : 0;
        working += t.state == "running" ? 1 : 0;
        interrupted += t.state == "interrupted" ? 1 : 0;
    }
    for (const auto& a : actions) {
        uncertain += a.state == "uncertain" ? 1 : 0;
        interrupted += a.state == "interrupted" ? 1 : 0;
    }
    std::vector<std::string> parts;
    if (working) parts.push_back(std::to_string(working) + " working");
    if (!approvals.empty()) parts.push_back(std::to_string(approvals.size()) + " to approve");
    if (uncertain) parts.push_back(std::to_string(uncertain) + " uncertain");
    if (interrupted) parts.push_back(std::to_string(interrupted) + " interrupted");
    const std::size_t open = sessions.size() + settledSessions;
    if (parts.empty() && open) parts.push_back(std::to_string(open) + " open session" + (open == 1 ? "" : "s"));
    if (parts.empty()) parts.push_back("nothing running");
    std::string t;
    for (std::size_t i = 0; i < parts.size(); ++i) t += (i ? ", " : "") + parts[i];
    return t;
}

std::string AiActivity::text() const {
    if (empty() && notes.empty()) return "No AI work is recorded for this song.";
    std::string t = "Working now:\n";
    if (now.empty()) t += "  nothing is running\n";
    for (const auto& x : now) t += "  " + x.text() + "\n";
    t += "Song sessions:\n";
    if (sessions.empty()) t += "  no open session\n";
    for (const auto& s : sessions) t += "  " + s.text() + "\n";
    if (settledSessions)
        t += "  " + std::to_string(settledSessions) + " other open session" + (settledSessions == 1 ? " has" : "s have") + " every task finished\n";
    t += "Recently cancelled:\n";  // MG-2583
    if (cancelled.empty()) t += "  none\n";
    for (const auto& c : cancelled) t += "  " + c.text() + "\n";
    if (earlierCancelled)
        t += "  " + std::to_string(earlierCancelled) + " earlier cancelled session" + (earlierCancelled == 1 ? "" : "s") + "\n";
    t += "Waiting for your approval:\n";
    if (approvals.empty()) t += "  nothing waits\n";
    for (const auto& a : approvals) t += "  " + a.text + "\n";
    t += "Contextual actions needing attention:\n";
    if (actions.empty()) t += "  none\n";
    for (const auto& a : actions) t += "  " + a.label + " - " + a.stateText + "\n";
    t += "Refused AI answers:\n";  // MG-4131
    if (refused.empty()) t += "  none\n";
    for (const auto& r : refused) {
        t += "  " + r.text() + "\n";
        for (const auto& line : r.lines) t += "    " + line + "\n";
    }
    if (earlierRefused) t += "  " + std::to_string(earlierRefused) + " earlier refused answer" + (earlierRefused == 1 ? "" : "s") + "\n";
    t += "Cost (recorded):\n  " + (cost ? cost->text() : std::string("no provider attempt is recorded")) + "\n";
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<AiActivity> buildAiActivity(ws::WorkspaceService& song, SessionService& sessions, const std::vector<std::string>& configuredLabels) {
    AiActivity out;
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    std::vector<ActivityCancelled> cancelled;  // MG-2583
    for (const auto& rec : list.value()) {
        if (rec.status == ws::SessionStatus::Cancelled) {
            auto view = sessions.load(rec.id);
            ActivityCancelled c;
            c.session = rec.id.str();
            c.mode = modeName(rec.mode);
            c.cancelledAt = rec.updatedAt;
            c.link = ActivityLink{ActivityLinkKind::Session, c.session, c.session};
            if (!view.ok()) {
                out.notes.push_back("cancelled session " + c.session + " could not be read: " + view.error().message);
            } else {
                c.label = firstLine(view.value().brief);
                std::set<std::string> roles;
                for (const auto& t : view.value().tasks) roles.insert(t.record.role);
                c.roles.assign(roles.begin(), roles.end());
            }
            cancelled.push_back(std::move(c));
            continue;
        }
        if (!openStatus(rec.status)) continue;
        auto view = sessions.load(rec.id);
        if (!view.ok()) {
            out.notes.push_back("session " + rec.id.str() + " could not be read: " + view.error().message);
            continue;
        }
        const SessionView& v = view.value();
        ActivitySession s;
        s.session = rec.id.str();
        s.mode = modeName(rec.mode);
        s.status = std::string(ws::sessionStatusName(rec.status));
        auto br = song.snapshot(rec.branch.str());
        s.branch = br.ok() ? br.value().branch.name : rec.branch.str();
        s.label = firstLine(v.brief);
        s.link = ActivityLink{ActivityLinkKind::Session, s.session, s.session};
        for (const auto& t : v.tasks) {
            ++s.total;
            switch (t.state) {
                case TaskState::Succeeded:
                case TaskState::Cancelled: ++s.finished; break;
                case TaskState::Running: ++s.running; break;
                case TaskState::WaitingApproval: ++s.waiting; break;
                case TaskState::Failed: ++s.failed; break;
                case TaskState::Uncertain: ++s.uncertain; break;
                case TaskState::Interrupted: ++s.interrupted; break;
                case TaskState::Queued:
                case TaskState::Ready: ++s.queued; break;
            }
        }
        if (s.total > 0 && s.finished == s.total) {
            ++out.settledSessions;  // nothing is happening there; counted, not listed
            continue;
        }
        // MG-468 task cards for the tasks working now (provider and model as recorded).
        auto cards = roleTaskCardsFor(song, rec.id);
        if (!cards.ok()) {
            out.notes.push_back("task cards of session " + s.session + " could not be read: " + cards.error().message);
        } else {
            for (const auto& c : cards.value().cards) {
                if (c.state != TaskState::Running && c.state != TaskState::Uncertain && c.state != TaskState::Interrupted) continue;
                ActivityTask a;
                a.session = s.session;
                a.task = c.task.str();
                a.key = c.key;
                a.role = c.role;
                a.state = std::string(taskStateName(c.state));
                a.region = c.region;
                a.provider = c.providerText;
                a.model = c.modelText();
                a.mock = c.mock;
                a.dispatchIntent = c.dispatchIntent;
                // MG-469 status word and reason for the task (e.g. "running").
                if (const SessionTaskView* tv = v.task(c.task)) {
                    const TaskProgress p = taskProgress(*tv, v);
                    if (!p.reason.empty()) a.region += "; " + p.reason;
                }
                a.link = ActivityLink{ActivityLinkKind::Task, a.task, s.session};
                out.now.push_back(std::move(a));
            }
        }
        // MG-475 result counts.
        auto results = buildResultSummary(song, sessions, rec.id);
        if (results.ok()) {
            s.accepted = results.value().accepted;
            s.rejected = results.value().rejected;
            s.waitingResults = results.value().waiting;
        } else {
            out.notes.push_back("results of session " + s.session + " could not be read: " + results.error().message);
        }
        out.sessions.push_back(std::move(s));
    }
    // MG-454 approval inbox.
    auto inbox = buildApprovalInbox(song, sessions);
    if (!inbox.ok()) return inbox.error();
    for (const auto& n : inbox.value().notes) out.notes.push_back(n);
    for (const auto& i : inbox.value().items) {
        ActivityApproval a;
        a.title = i.title();
        a.text = i.text();
        a.link = ActivityLink{ActivityLinkKind::Approval, i.kind == InboxItemKind::Patch ? i.candidate : i.task ? i.task->str() : i.session.str(),
                              i.session.str()};
        out.approvals.push_back(std::move(a));
    }
    // MG-4131: received answers that were refused, newest first.
    auto refused = refusedAnswers(song.store());
    if (!refused.ok()) return refused.error();
    out.refused = std::move(refused.value().answers);
    if (out.refused.size() > kMaxListedRefused) {
        out.earlierRefused = out.refused.size() - kMaxListedRefused;
        out.refused.resize(kMaxListedRefused);
    }
    if (refused.value().unreadable)
        out.notes.push_back(std::to_string(refused.value().unreadable) + (refused.value().unreadable == 1 ? " record" : " records") +
                            " of refused answers could not be read");
    // MG-463 cost of the newest recorded period.
    auto periods = ws::budgetPeriods(song.store(), configuredLabels);
    if (!periods.ok()) return periods.error();
    std::set<std::string> named;  // MG-5309: once each, also a period that isn't the newest
    const auto unreadable = [&](const std::string& label, const Error& e) {
        if (named.insert(label).second) out.notes.push_back("budget period " + label + " could not be read: " + e.message);
    };
    // MG-2583: provider requests by a cancelled session's roles sent after its cancel, over every stored period.
    if (!cancelled.empty()) {
        for (const auto& p : periods.value()) {
            auto v = ws::costTokenView(song.store(), p.label);
            if (!v.ok()) {
                unreadable(p.label, v.error());
                continue;
            }
            for (const auto& row : v.value().attempts) {
                const auto& a = row.record;
                if (!a.dispatched) continue;
                for (auto& c : cancelled)
                    if (a.createdAt > c.cancelledAt && std::binary_search(c.roles.begin(), c.roles.end(), a.role)) ++c.requestsAfter;
            }
        }
        std::sort(cancelled.begin(), cancelled.end(), [](const ActivityCancelled& x, const ActivityCancelled& y) {
            return x.cancelledAt != y.cancelledAt ? x.cancelledAt > y.cancelledAt : x.session < y.session;
        });
        if (cancelled.size() > kMaxListedCancelled) {
            out.earlierCancelled = cancelled.size() - kMaxListedCancelled;
            cancelled.resize(kMaxListedCancelled);
        }
        out.cancelled = std::move(cancelled);
    }
    for (auto it = periods.value().rbegin(); it != periods.value().rend(); ++it) {
        auto v = ws::costTokenView(song.store(), it->label);
        if (!v.ok()) {
            unreadable(it->label, v.error());
            continue;
        }
        if (!v.value().budgetExists && v.value().attempts.empty()) continue;
        ActivityCost c;
        c.label = it->label;
        c.budgetExists = v.value().budgetExists;
        const auto& u = v.value().totals;
        c.attempts = u.attempts;
        c.openAttempts = u.openAttempts;
        c.uncertainAttempts = u.uncertainAttempts;
        c.unknownCostAttempts = u.unknownCostAttempts;
        c.requests = u.requests;
        c.inputTokens = u.inputTokens;
        c.outputTokens = u.outputTokens;
        c.knownCostMicros = u.knownCostMicros;
        const auto& sp = v.value().split;  // MG-1314
        c.billedAttempts = sp.billed.attempts;
        c.billedCostMicros = sp.billed.knownCostMicros;
        c.billedUnknown = sp.billed.unknownCostAttempts;
        c.bookedAttempts = sp.booked.attempts;
        c.bookedCostMicros = sp.booked.knownCostMicros;
        c.bookedUnknown = sp.booked.unknownCostAttempts;
        for (const auto& row : v.value().attempts) {  // MG-2583
            if (row.record.dispatched && !row.record.usageKnown && row.tokenSource == ws::TokenSource::ReservedEstimate) ++c.unknownUsageAttempts;
            if (row.costSource == ws::CostSource::Estimate || row.costSource == ws::CostSource::ReservedEstimate) ++c.knownCostAttempts;
        }
        c.currency = v.value().currency.empty() ? u.currency : v.value().currency;
        c.totals = ws::totalsText(v.value());
        c.link = ActivityLink{ActivityLinkKind::Cost, c.label, {}};
        out.cost = std::move(c);
        break;
    }
    // MG-594 contextual actions without a final outcome.
    ContextActionService actions(song, sessions);
    auto acts = actions.list();
    if (!acts.ok()) {
        out.notes.push_back("contextual actions could not be read: " + acts.error().message);
    } else {
        for (const auto& a : acts.value()) {
            if (a.state != ContextActionState::Interrupted && a.state != ContextActionState::Uncertain) continue;
            ActivityAction x;
            x.id = a.id;
            x.label = contextActionLabel(a.action, a.target) + ": " + a.label;
            x.state = std::string(contextActionStateName(a.state));
            x.stateText = a.stateText();
            x.link = ActivityLink{ActivityLinkKind::Action, a.id, a.session.str()};
            out.actions.push_back(std::move(x));
        }
    }
    return out;
}

}  // namespace mg::orch
