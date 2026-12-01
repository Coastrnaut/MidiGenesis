// Agent handoff view (MG-473). See include/midigenesis/orchestration/agent_handoff.h.
#include "midigenesis/orchestration/agent_handoff.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_assignment.h"

namespace mg::orch {

namespace {

std::string regionText(const TaskRegion& r) {
    return r.song ? std::string("whole song") : r.label + " bars " + std::to_string(r.fromBar) + "-" + std::to_string(r.toBar);
}

std::string shortHash(const std::string& h) { return h.substr(0, std::min<std::size_t>(12, h.size())); }

std::string reasonsText(const std::vector<StaleReason>& rs) {
    std::string t;
    for (std::size_t i = 0; i < rs.size(); ++i) t += (i ? ", " : "") + rs[i].kind + " " + rs[i].detail;
    return t;
}

Result<std::vector<std::string>> trace(const HandoffView& v, std::string_view key, bool up) {
    if (!v.find(key)) return Error{"orch.handoff.unknown", "no task '" + std::string(key) + "' in this session"};
    std::set<std::string> seen;
    std::vector<std::string> frontier{std::string(key)};
    while (!frontier.empty()) {
        std::vector<std::string> next;
        for (const auto& k : frontier)
            for (const auto& e : v.edges) {
                const std::string& from = up ? e.task : e.dependsOn;
                const std::string& to = up ? e.dependsOn : e.task;
                if (from == k && to != key && seen.insert(to).second) next.push_back(to);
            }
        frontier = std::move(next);
    }
    std::vector<std::string> out;
    for (const auto& t : v.tasks)
        if (seen.count(t.key)) out.push_back(t.key);
    return out;
}

}  // namespace

std::string_view outputDecisionName(OutputDecision d) {
    switch (d) {
        case OutputDecision::Undecided: return "undecided";
        case OutputDecision::Approved: return "approved";
        case OutputDecision::Rejected: return "rejected";
        case OutputDecision::ReviseRequested: return "revise requested";
    }
    return "undecided";
}

std::string TaskHandoff::text() const {
    std::string t = "Task " + key + " (" + std::string(taskKindName(kind)) + ", " + regionText(region) + "): role " + role + ", state " +
                    std::string(taskStateName(state)) + ", provider profile " + providerProfile + " (assignment version " +
                    std::to_string(assignmentVersion) + ").\n";
    t += "Input: version " + baseRevision.str() + " (sequence " + std::to_string(baseSequence) + ")" +
         (baseIsHead ? ", the current head of the branch" : ", behind the branch (the branch has moved since)") + ".\n";
    if (stale())
        for (const auto& s : staleLabels)
            t += "Labelled stale" + (s.subject == "task" ? std::string() : " (candidate " + shortHash(s.subject) + ")") + " by version " +
                 s.causingRevision.str() + ": " + reasonsText(s.reasons) + ".\n";
    for (const auto& a : assignments)
        t += "Hand-off " + std::to_string(a.version) + ": role " + a.role + ", provider profile " + a.providerProfile + ", base " +
             a.baseRevision.str() + ", by " + a.actor + (a.reason.empty() ? std::string() : " (" + a.reason + ")") + ".\n";
    if (prerequisites.empty()) t += "Waits for: nothing.\n";
    for (const auto& p : prerequisites) {
        t += "Waits for " + p.key + " (" + std::string(taskStateName(p.state)) + ")";
        if (!p.approvedResults.empty()) {
            t += ", approved results";
            for (const auto& r : p.approvedResults) t += " " + r.str();
        }
        t += ".\n";
    }
    if (!dependents.empty()) {
        t += "Needed by:";
        for (const auto& d : dependents) t += " " + d;
        t += ".\n";
    }
    if (candidates.empty() && outcomes.empty()) t += "Output: nothing produced yet.\n";
    for (const auto& c : candidates) {
        t += "Output: candidate " + shortHash(c.record) + " (version " + c.candidateRevision.str() + " on " + c.candidateBranch + "; " +
             (c.mock ? std::string("scripted test result (mock)") : c.providerProfile == "offline" ? std::string("native algorithms (offline)")
                                                                                                    : "provider profile " + c.providerProfile) +
             (c.model.empty() ? std::string() : ", model label " + c.model) + "): " + std::string(outputDecisionName(c.decision));
        if (c.resultRevision) t += " as version " + c.resultRevision->str();
        if (!c.decisionRationale.empty()) t += " - \"" + c.decisionRationale + "\"";
        if (c.stale) t += "; labelled stale";
        t += ".\n";
        if (c.summary) t += std::string(kRationaleHeading) + ": " + *c.summary + " (" + kRationaleDisclaimer + ")\n";
    }
    for (const auto& o : outcomes) {
        t += "Result outcome: " + o.outcome;
        if (!o.issueCodes.empty()) {
            t += " (issues:";
            for (const auto& c : o.issueCodes) t += " " + c;
            t += ")";
        }
        t += ".\n";
    }
    return t;
}

const TaskHandoff* HandoffView::find(std::string_view key) const {
    for (const auto& t : tasks)
        if (t.key == key) return &t;
    return nullptr;
}

std::string HandoffView::text() const {
    std::string t = "Hand-offs of session " + session.str() + " on branch " + branch + " (head " + headRevision.str() + "): " +
                    std::to_string(tasks.size()) + " task(s), " + std::to_string(edges.size()) + " dependency edge(s).\n";
    for (const auto& e : edges) t += "Edge: " + e.task + " waits for " + e.dependsOn + "\n";
    for (const auto& task : tasks) t += task.text();
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<HandoffView> buildHandoffView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session) {
    auto sv = sessions.load(session);
    if (!sv.ok()) return sv.error();
    const auto& v = sv.value();
    auto head = song.snapshot(v.record.branch.str());
    if (!head.ok()) return head.error();
    HandoffView out;
    out.session = session;
    out.branch = head.value().branch.name;
    out.headRevision = head.value().revision.id;

    std::map<std::string, std::string> keyOf;  // task id -> key
    for (const auto& t : v.tasks) keyOf[t.record.id.str()] = t.key;
    std::map<std::string, ModeDecision> decisionOf;  // candidate record -> newest patch decision
    std::map<std::string, std::uint64_t> sequenceOf;
    {
        auto rd = song.store().read();
        if (!rd.ok()) return rd.error();
        auto rows = rd.value()->taskDependencies(session);
        if (!rows.ok()) return rows.error();
        for (const auto& r : rows.value()) {
            auto a = keyOf.find(r.task.str()), b = keyOf.find(r.dependsOn.str());
            if (a == keyOf.end() || b == keyOf.end()) {
                out.notes.push_back("a dependency row names a task outside the session");
                continue;
            }
            out.edges.push_back({a->second, b->second});
        }
        auto ds = sessionDecisions(*rd.value(), session);
        if (!ds.ok()) return ds.error();
        for (const auto& d : ds.value())
            if (d.subject == DecisionSubject::Patch && !d.candidate.empty()) decisionOf[d.candidate] = d;  // oldest first: newest wins
        for (const auto& t : v.tasks) {
            const std::string id = t.assignment.baseRevision.str();
            if (sequenceOf.count(id)) continue;
            auto rev = rd.value()->revision(t.assignment.baseRevision);
            if (!rev.ok()) return rev.error();
            sequenceOf[id] = rev.value() ? rev.value()->sequence : 0;
        }
    }
    AssignmentService assign(song.store());
    for (const auto& t : v.tasks) {
        TaskHandoff h;
        h.task = t.record.id;
        h.key = t.key;
        h.kind = t.kind;
        h.role = t.assignment.role;
        h.region = t.region;
        h.state = t.state;
        h.providerProfile = t.assignment.providerProfile;
        h.assignmentVersion = t.assignmentVersion;
        h.baseRevision = t.assignment.baseRevision;
        h.baseSequence = sequenceOf[h.baseRevision.str()];
        h.baseIsHead = h.baseRevision == out.headRevision;
        auto hist = assign.history(t.record.id);
        if (!hist.ok()) {
            out.notes.push_back("task " + t.key + ": the assignment history could not be read (" + hist.error().code + ")");
        } else {
            for (const auto& a : hist.value())
                h.assignments.push_back({a.version, a.assignment.role, a.assignment.providerProfile, a.assignment.baseRevision, a.actor, a.reason, a.at});
        }
        for (const auto& e : out.edges) {
            if (e.task == t.key) {
                HandoffPrerequisite p;
                p.key = e.dependsOn;
                if (const auto* pt = v.task(e.dependsOn)) p.state = pt->state;
                h.prerequisites.push_back(std::move(p));
            }
        }
        for (const auto& d : v.tasks)
            for (const auto& e : out.edges)
                if (e.task == d.key && e.dependsOn == t.key) h.dependents.push_back(d.key);
        auto labels = staleLabels(song.store(), t.record.id);
        if (!labels.ok()) {
            out.notes.push_back("task " + t.key + ": stale labels could not be read (" + labels.error().code + ")");
        } else {
            for (const auto& l : labels.value())
                h.staleLabels.push_back({l.kind == InvalidationSubject::Kind::Task ? std::string("task") : l.record, l.causingRevision, l.reasons});
        }
        auto cands = listCandidates(song, t.record.id);
        if (!cands.ok()) {
            out.notes.push_back("task " + t.key + ": stored candidates could not be read (" + cands.error().code + ")");
        } else {
            for (const auto& c : cands.value()) {
                HandoffCandidate hc;
                hc.record = c.recordHash;
                hc.candidateRevision = c.record.candidateRevision;
                hc.candidateBranch = c.record.candidateBranch;
                hc.providerProfile = c.record.provenance.providerProfile;
                hc.model = c.record.provenance.model;
                hc.mock = c.record.provenance.mock;
                hc.createdAt = c.record.createdAt;
                if (auto it = decisionOf.find(c.recordHash); it != decisionOf.end()) {
                    const auto& d = it->second;
                    hc.decision = d.choice == DecisionChoice::Approve  ? OutputDecision::Approved
                                  : d.choice == DecisionChoice::Reject ? OutputDecision::Rejected
                                                                       : OutputDecision::ReviseRequested;
                    if (d.choice == DecisionChoice::Approve) hc.resultRevision = d.resultRevision;
                    hc.decisionRationale = d.rationale;
                }
                for (const auto& s : h.staleLabels)
                    if (s.subject == c.recordHash) hc.stale = true;
                auto rat = candidateRationale(song, c.recordHash);
                if (rat.ok() && rat.value() && !rat.value()->summary.empty()) hc.summary = rat.value()->summary;
                else if (!rat.ok()) out.notes.push_back("task " + t.key + ": a recorded summary could not be read (" + rat.error().code + ")");
                h.candidates.push_back(std::move(hc));
            }
        }
        {
            auto rd = song.store().read();
            if (!rd.ok()) return rd.error();
            auto evs = rd.value()->eventsFor(t.record.id.str());
            if (!evs.ok()) return evs.error();
            for (const auto& e : evs.value()) {
                if (e.kind != kTaskResultEventKind) continue;
                auto p = Json::parse(e.payload);
                if (!p.ok() || !p.value().isObject() || !p.value()["outcome"].isString()) {
                    out.notes.push_back("task " + t.key + ": a result outcome record could not be read");
                    continue;
                }
                HandoffOutcome o;
                o.outcome = p.value()["outcome"].asString();
                for (const auto& i : p.value()["issues"].asArray()) o.issueCodes.push_back(i["code"].asString());
                o.resultHash = p.value()["resultHash"].asString();
                o.at = e.createdAt;
                h.outcomes.push_back(std::move(o));
            }
        }
        out.tasks.push_back(std::move(h));
    }
    // Approved results of prerequisites (now that every task's candidates are known).
    for (auto& h : out.tasks)
        for (auto& p : h.prerequisites)
            if (const auto* pt = out.find(p.key))
                for (const auto& c : pt->candidates)
                    if (c.resultRevision) p.approvedResults.push_back(*c.resultRevision);
    return out;
}

Result<std::vector<std::string>> traceUpstream(const HandoffView& view, std::string_view key) { return trace(view, key, true); }
Result<std::vector<std::string>> traceDownstream(const HandoffView& view, std::string_view key) { return trace(view, key, false); }

}  // namespace mg::orch
