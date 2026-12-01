// Stage history (MG-476). See include/midigenesis/orchestration/stage_history.h.
#include "midigenesis/orchestration/stage_history.h"

#include <algorithm>
#include <utility>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"

namespace mg::orch {

namespace {

constexpr int kStages = 7;

int indexOf(DurableSessionStage s) { return static_cast<int>(s); }

std::string shortHash(const std::string& h) { return h.substr(0, std::min<std::size_t>(12, h.size())); }

TimelineKind kindOf(const std::string& k) {
    if (k == "session.created") return TimelineKind::Created;
    if (k == "session.stage") return TimelineKind::Stage;
    if (k == "session.mode") return TimelineKind::Mode;
    if (k == "session.status") return TimelineKind::Status;
    if (k == kModeDecisionEvent) return TimelineKind::Decision;
    if (k == "checkpoint.created") return TimelineKind::Checkpoint;
    return TimelineKind::Other;
}

}  // namespace

std::string_view stageStatusName(StageStatus s) {
    switch (s) {
        case StageStatus::Completed: return "completed";
        case StageStatus::Current: return "current";
        case StageStatus::Skipped: return "skipped";
        case StageStatus::NotReached: return "not reached";
    }
    return "not reached";
}

std::string_view timelineKindName(TimelineKind k) {
    switch (k) {
        case TimelineKind::Created: return "created";
        case TimelineKind::Stage: return "stage";
        case TimelineKind::Mode: return "mode";
        case TimelineKind::Status: return "status";
        case TimelineKind::Decision: return "decision";
        case TimelineKind::Checkpoint: return "checkpoint";
        case TimelineKind::Other: return "other";
    }
    return "other";
}

std::string TimelineEntry::text() const {
    std::string t = ws::formatUtc(at) + " " + std::string(timelineKindName(kind));
    if (kind == TimelineKind::Other) t += " (" + eventKind + ")";
    t += " by " + (actor.empty() ? std::string("(no actor recorded)") : actor);
    if (!detail.empty()) t += ": " + detail;
    return t;
}

std::string StageHistory::text() const {
    std::string t = "Stage history of session " + session.str() + " on branch " + branch + " (created " + ws::formatUtc(created) + ").\n";
    for (const auto& s : stages) {
        t += std::string(durableSessionStageName(s.stage)) + ": " + std::string(stageStatusName(s.status));
        if (s.started) t += ", started " + ws::formatUtc(s.started->at) + " by " + s.started->actor;
        if (s.completed)
            t += std::string(s.status == StageStatus::Skipped ? ", passed over " : ", completed ") + ws::formatUtc(s.completed->at) + " by " + s.completed->actor;
        t += "\n";
    }
    t += "Timeline (" + std::to_string(entries.size()) + " recorded entries):\n";
    for (const auto& e : entries) t += "- " + e.text() + "\n";
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<StageHistory> buildStageHistory(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session) {
    auto sv = sessions.load(session);
    if (!sv.ok()) return sv.error();
    const auto& v = sv.value();
    StageHistory out;
    out.session = session;
    out.created = v.record.createdAt;
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto& r = *rd.value();
    out.branch = v.record.branch.str();
    if (auto bs = r.branches(); bs.ok())
        for (const auto& b : bs.value())
            if (b.id == v.record.branch) out.branch = b.name;

    // Session events in stored order.
    std::vector<TimelineEntry> sessionEntries;
    auto evs = r.eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        TimelineEntry t;
        t.at = e.createdAt;
        t.kind = kindOf(e.kind);
        t.eventKind = e.kind;
        t.event = e.id.str();
        auto p = Json::parse(e.payload);
        if (!p.ok() || !p.value().isObject()) {
            out.notes.push_back("a " + e.kind + " record of " + ws::formatUtc(e.createdAt) + " could not be read");
            continue;
        }
        const Json& j = p.value();
        t.actor = j["actor"].asString();
        switch (t.kind) {
            case TimelineKind::Created: t.detail = "session created in " + j["mode"].asString() + " mode with " + std::to_string(j["tasks"].asInt()) + " task(s)"; break;
            case TimelineKind::Stage:
            case TimelineKind::Mode:
            case TimelineKind::Status:
                if (!j["from"].isString() || !j["to"].isString()) {
                    out.notes.push_back("a " + e.kind + " record of " + ws::formatUtc(e.createdAt) + " could not be read");
                    continue;
                }
                t.detail = j["from"].asString() + " -> " + j["to"].asString();
                if (j["reason"].isString() && !j["reason"].asString().empty()) t.detail += " (" + j["reason"].asString() + ")";
                break;
            case TimelineKind::Decision: {
                auto d = modeDecisionFromJson(j, e.id, e.createdAt);
                if (!d.ok()) {
                    out.notes.push_back("a decision record of " + ws::formatUtc(e.createdAt) + " could not be read");
                    continue;
                }
                t.actor = d.value().actor;
                t.detail = std::string(decisionSubjectName(d.value().subject)) + " " + std::string(decisionChoiceName(d.value().choice));
                if (!d.value().candidate.empty()) t.detail += " of candidate " + shortHash(d.value().candidate);
                if (!d.value().milestone.empty()) t.detail += " of milestone " + d.value().milestone;
                if (!d.value().rationale.empty()) t.detail += ": " + d.value().rationale;
                break;
            }
            default: break;
        }
        sessionEntries.push_back(std::move(t));
    }

    // Checkpoints of the session's branch since its creation (stored order: events() is newest first).
    std::vector<TimelineEntry> checkpoints;
    auto all = r.events(kMaxCandidateEventsScanned);
    if (!all.ok()) return all.error();
    if (all.value().size() >= kMaxCandidateEventsScanned)
        out.notes.push_back("older checkpoints may lie beyond the scan limit of " + std::to_string(kMaxCandidateEventsScanned) + " events");
    for (auto it = all.value().rbegin(); it != all.value().rend(); ++it) {
        if (it->kind != "checkpoint.created" || it->createdAt < out.created) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || p.value()["branch"].asString() != v.record.branch.str()) continue;
        TimelineEntry t;
        t.at = it->createdAt;
        t.kind = TimelineKind::Checkpoint;
        t.eventKind = it->kind;
        t.event = it->id.str();
        t.actor = p.value()["actor"].asString();
        t.detail = p.value()["reason"].asString() + " checkpoint of version " + p.value()["revision"].asString();
        checkpoints.push_back(std::move(t));
    }
    // Stable merge by time; session records first on equal times.
    std::size_t a = 0, b = 0;
    while (a < sessionEntries.size() || b < checkpoints.size()) {
        if (b >= checkpoints.size() || (a < sessionEntries.size() && !(checkpoints[b].at < sessionEntries[a].at))) out.entries.push_back(sessionEntries[a++]);
        else out.entries.push_back(checkpoints[b++]);
    }

    // Stage rows from recorded stage changes only.
    out.stages.resize(kStages);
    for (int i = 0; i < kStages; ++i) out.stages[static_cast<std::size_t>(i)].stage = static_cast<DurableSessionStage>(i);
    out.stages[0].started = StageMark{out.created, sessionEntries.empty() ? std::string() : sessionEntries.front().actor};
    int current = 0;
    for (const auto& t : sessionEntries) {
        if (t.kind == TimelineKind::Status && t.detail.rfind("-> completed") != std::string::npos && current == indexOf(DurableSessionStage::Done)) {
            out.stages[static_cast<std::size_t>(current)].completed = StageMark{t.at, t.actor};
            continue;
        }
        if (t.kind != TimelineKind::Stage) continue;
        const auto arrow = t.detail.find(" -> ");
        auto from = durableSessionStageFromName(t.detail.substr(0, arrow));
        std::string toText = t.detail.substr(arrow + 4);
        if (auto paren = toText.find(" ("); paren != std::string::npos) toText = toText.substr(0, paren);
        auto to = durableSessionStageFromName(toText);
        if (!from || !to) continue;
        const int f = indexOf(*from), g = indexOf(*to);
        auto& fr = out.stages[static_cast<std::size_t>(f)];
        auto& tr = out.stages[static_cast<std::size_t>(g)];
        if (g > f) {
            fr.completed = StageMark{t.at, t.actor};
            fr.status = StageStatus::Completed;
            for (int k = f + 1; k < g; ++k) {
                auto& s = out.stages[static_cast<std::size_t>(k)];
                s.status = StageStatus::Skipped;
                s.started.reset();
                s.completed = StageMark{t.at, t.actor};
            }
        } else {
            // Moving back: later stages are no longer completed or skipped.
            for (int k = g; k < kStages; ++k) {
                auto& s = out.stages[static_cast<std::size_t>(k)];
                s.status = StageStatus::NotReached;
                s.completed.reset();
                if (k != g) s.started.reset();
            }
        }
        tr.started = StageMark{t.at, t.actor};
        tr.completed.reset();
        current = g;
    }
    for (int k = 0; k < kStages; ++k) {
        auto& s = out.stages[static_cast<std::size_t>(k)];
        if (k == current) s.status = s.completed ? StageStatus::Completed : StageStatus::Current;
        else if (k > current && s.status != StageStatus::Skipped) s.status = StageStatus::NotReached;
    }
    return out;
}

}  // namespace mg::orch
