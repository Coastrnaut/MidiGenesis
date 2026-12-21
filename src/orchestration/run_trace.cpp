// Run trace (MG-2538). See include/midigenesis/orchestration/run_trace.h.
#include "midigenesis/orchestration/run_trace.h"

#include <map>
#include <utility>

namespace mg::orch {

namespace {

constexpr std::size_t kAll = 100000;

struct Found {
    TraceStep step;
    std::string content;  // equal content of two sent steps makes the later one a duplicate
};

// The turns of the tool loops of one task, in the order in which they were sent.
Result<std::vector<Found>> loopSteps(ws::StoreReader& reader, const std::string& task) {
    std::vector<Found> out;
    std::map<std::string, std::size_t> last;  // "<loop>#<turn>" -> its newest send
    auto events = reader.eventsFor(task);
    if (!events.ok()) return events.error();
    for (const auto& e : events.value()) {
        if (e.kind.rfind("toolloop.turn_", 0) != 0) continue;
        auto parsed = Json::parse(e.payload);
        if (!parsed.ok()) continue;
        const Json& p = parsed.value();
        const std::string id = p["loop"].asString() + "#" + std::to_string(p["turn"].asInt(0));
        if (e.kind == "toolloop.turn_dispatched") {
            Found f;
            f.step.source = "tool_loop";
            f.step.id = f.content = id;
            f.step.state = "dispatched";
            f.step.sent = f.step.unknown = true;
            last[id] = out.size();
            out.push_back(std::move(f));
            continue;
        }
        const auto at = last.find(id);
        if (at == last.end()) continue;
        TraceStep& s = out[at->second].step;
        if (e.kind == "toolloop.turn_answered") {
            s.state = "answered";
            s.answer = "complete";
            s.unknown = false;
        } else if (e.kind == "toolloop.turn_failed") {
            const std::string kind = p["kind"].asString();
            s.state = "failed";
            s.sent = !p["unsent"].asBool();
            s.unknown = s.sent && (kind == "timeout" || kind == "network" || kind == "server_error");
        } else if (e.kind == "toolloop.turn_resolved" && p["choice"].asString() == "abandon") {
            s.abandoned = true;
        }
    }
    return out;
}

// True when the record of the failure proves that nothing was sent (MG-372).
Result<bool> provenUnsent(ws::StoreReader& reader, const std::string& attempt) {
    auto events = reader.eventsFor(attempt);
    if (!events.ok()) return events.error();
    for (const auto& e : events.value())
        if (e.kind == "attempt.retry_decision")
            if (auto p = Json::parse(e.payload); p.ok() && p.value()["proven_unsent"].asBool()) return true;
    return false;
}

Result<Found> requestStep(ws::StoreReader& reader, const ws::AttemptRecord& a, const std::map<std::string, std::string>& appliedIn) {
    Found f;
    TraceStep& s = f.step;
    s.source = "request";
    s.id = a.id.str();
    s.state = std::string(ws::dispatchStateName(a.state));
    auto entry = reader.journalEntry(a.id);
    if (!entry.ok()) return entry.error();
    auto unsent = provenUnsent(reader, s.id);
    if (!unsent.ok()) return unsent.error();
    s.sent = a.state != ws::DispatchState::Intent && !unsent.value();
    if (entry.value()) {
        const ws::JournalEntry& e = *entry.value();
        if (!e.dispatchedAt) s.sent = false;
        if (s.sent) s.answer = std::string(ws::responseStateName(e.responseState));
        f.content = e.requestDigest;
        s.abandoned = e.resolution == ws::Resolution::Abandon;
    }
    auto candidate = reader.candidateForAttempt(a.id);
    if (!candidate.ok()) return candidate.error();
    if (candidate.value()) {
        s.answer = "complete";
        s.candidate = candidate.value()->id.str();
        if (const auto v = appliedIn.find(s.candidate); v != appliedIn.end()) s.applied = v->second;
    }
    // giving up does not tell what happened to the request: it stays unknown
    s.unknown = s.sent && s.answer == "none" && (a.state == ws::DispatchState::Uncertain || a.state == ws::DispatchState::Dispatched || s.abandoned);
    return f;
}

bool endedByDecision(ws::TaskStatus s) {
    return s == ws::TaskStatus::Approved || s == ws::TaskStatus::Rejected || s == ws::TaskStatus::Cancelled || s == ws::TaskStatus::Skipped;
}

}  // namespace

Result<RunTrace> runTrace(ws::WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    ws::StoreReader& reader = *rd.value();
    // candidate -> the version a decision made from it
    std::map<std::string, std::string> appliedIn;
    auto decisions = reader.decisions(kAll);
    if (!decisions.ok()) return decisions.error();
    for (const auto& d : decisions.value()) {
        if (!d.proposal || !d.resultRevision) continue;
        auto p = reader.proposal(*d.proposal);
        if (!p.ok()) return p.error();
        if (p.value()) appliedIn[p.value()->candidate.str()] = d.resultRevision->str();
    }
    RunTrace out;
    auto sessions = reader.sessions();
    if (!sessions.ok()) return sessions.error();
    for (const auto& session : sessions.value()) {
        auto tasks = reader.tasks(session.id);
        if (!tasks.ok()) return tasks.error();
        auto attempts = reader.attemptsForSession(session.id);
        if (!attempts.ok()) return attempts.error();
        for (const auto& task : tasks.value()) {
            std::vector<Found> found;
            for (const auto& a : attempts.value()) {
                if (!(a.task == task.id)) continue;
                auto f = requestStep(reader, a, appliedIn);
                if (!f.ok()) return f.error();
                found.push_back(std::move(f).take());
            }
            auto turns = loopSteps(reader, task.id.str());
            if (!turns.ok()) return turns.error();
            for (auto& t : turns.value()) found.push_back(std::move(t));
            if (found.empty()) found.emplace_back();
            bool applied = false;
            std::map<std::string, int> sentBefore;
            for (auto& f : found) {
                TraceStep& s = f.step;
                s.number = static_cast<int>(out.steps.size()) + 1;
                s.session = session.id.str();
                s.task = task.id.str();
                s.role = task.role;
                s.taskState = std::string(ws::taskStatusName(task.status));
                if (s.sent && !f.content.empty()) {
                    if (const auto [at, first] = sentBefore.emplace(f.content, s.number); !first) s.duplicateOf = at->second;
                }
                applied = applied || !s.applied.empty();
                out.steps.push_back(s);
            }
            if (out.resumeAt == 0 && !applied && !endedByDecision(task.status) && !out.steps.back().abandoned)
                out.resumeAt = out.steps.back().number;
        }
    }
    out.recovered = !out.steps.empty() && out.resumeAt == 0;
    return out;
}

Json runTraceJson(const RunTrace& t) {
    Json steps = Json::array();
    for (const auto& s : t.steps)
        steps.push(Json(JsonObject{{"number", Json(s.number)}, {"session", Json(s.session)}, {"task", Json(s.task)}, {"role", Json(s.role)},
                                   {"task_state", Json(s.taskState)}, {"source", Json(s.source)}, {"id", Json(s.id)}, {"state", Json(s.state)},
                                   {"sent", Json(s.sent)}, {"answer", Json(s.answer)}, {"candidate", Json(s.candidate)},
                                   {"applied", Json(s.applied)}, {"duplicate_of", Json(s.duplicateOf)}, {"unknown", Json(s.unknown)},
                                   {"abandoned", Json(s.abandoned)}}));
    return Json(JsonObject{{"schema", Json("mg.run-trace/1")}, {"recovered", Json(t.recovered)}, {"resume_at", Json(t.resumeAt)}, {"steps", steps}});
}

std::string runTraceText(const RunTrace& t) {
    if (t.steps.empty()) return "trace     no composer task is stored\n";
    std::string out = "trace\n";
    for (const auto& s : t.steps) {
        out += "  " + std::to_string(s.number) + ". " + s.role + " (" + s.taskState + "): ";
        if (s.source == "none") {
            out += "no request yet\n";
            continue;
        }
        out += (s.source == "tool_loop" ? "turn " : "request ") + s.id + ", " + (s.sent ? "sent" : "not sent") + ", answer " + s.answer;
        out += s.candidate.empty() ? ", no candidate" : ", candidate " + s.candidate;
        out += s.applied.empty() ? ", not in the song" : ", in the song as " + s.applied;
        if (s.duplicateOf) out += ", may repeat step " + std::to_string(s.duplicateOf);
        if (s.unknown) out += ", outcome unknown (it may have been charged)";
        if (s.abandoned) out += ", abandoned";
        out += "\n";
    }
    if (t.resumeAt) {
        out += "go on at step " + std::to_string(t.resumeAt) + "; nothing is sent until you decide\n";
    } else {
        out += "every task is in the song or was ended by a decision\n";
    }
    return out;
}

Result<std::vector<std::string>> draftsSince(ws::WorkspaceService& song, ws::UtcTime since) {
    auto branches = song.branches();
    if (!branches.ok()) return branches.error();
    std::vector<std::string> out;
    for (const auto& b : branches.value()) {
        if (b.kind != ws::BranchKind::Draft || b.archived || !b.head) continue;
        auto head = song.history(b.id.str(), 1);
        if (!head.ok()) return head.error();
        if (!head->empty() && !(head->front().record.createdAt < since)) out.push_back(b.name);
    }
    return out;
}

}  // namespace mg::orch
