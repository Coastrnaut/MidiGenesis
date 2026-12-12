// Task conflict view (MG-474). See include/midigenesis/orchestration/task_conflicts.h.
#include "midigenesis/orchestration/task_conflicts.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::orch {

namespace {

std::string shortHash(const std::string& h) { return h.substr(0, std::min<std::size_t>(12, h.size())); }

// "X@n" -> "X"; anything else -> "".
std::string cellTrack(const std::string& item) {
    if (item.rfind("track:", 0) == 0 || item.rfind("chord@", 0) == 0 || item.rfind("note:", 0) == 0 || item.rfind("plan:", 0) == 0) return {};
    const auto at = item.rfind('@');
    return at == std::string::npos ? std::string() : item.substr(0, at);
}

struct Pending {
    std::string record;
    ws::TaskId task;
    std::string key, role;
    std::size_t queue = 0, order = 0;
    std::vector<std::string> items;
};

}  // namespace

std::vector<std::string> changeOverlap(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    std::set<std::string> out;
    const std::set<std::string> sa(a.begin(), a.end()), sb(b.begin(), b.end());
    if ((sa.count("*") && !sb.empty()) || (sb.count("*") && !sa.empty())) return {"*"};
    for (const auto& x : sa)
        if (sb.count(x)) out.insert(x);
    auto wholeTracks = [&](const std::set<std::string>& whole, const std::set<std::string>& other) {
        for (const auto& w : whole) {
            if (w.rfind("track:", 0) != 0) continue;
            const std::string t = w.substr(6);
            for (const auto& o : other)
                if (cellTrack(o) == t) out.insert(w);
        }
    };
    wholeTracks(sa, sb);
    wholeTracks(sb, sa);
    return {out.begin(), out.end()};
}

std::string ScopeOverlap::text() const {
    std::string t = a + " and " + b + " can run independently and share ";
    t += wholeSong ? std::string("the whole song") : "bars " + std::to_string(fromBar) + "-" + std::to_string(toBar);
    if (tracks.empty()) t += " on every track";
    else {
        t += " on tracks";
        for (const auto& x : tracks) t += " " + x;
    }
    return t + ".";
}

std::string ProposalConflict::text() const {
    std::string t = "Candidate " + shortHash(a.record) + " of " + a.taskKey + " (" + a.role + ") and candidate " + shortHash(b.record) + " of " + b.taskKey +
                    " (" + b.role + ") both change:";
    for (const auto& o : overlap) t += " " + o;
    return t + ". Choose compare, rebase or reject; they are never merged automatically.";
}

std::string TaskConflictView::text() const {
    std::string t = "Conflicts of session " + session.str() + " on branch " + branch + ": " + std::to_string(overlaps.size()) +
                    " overlapping scope(s), " + std::to_string(conflicts.size()) + " conflicting proposal pair(s), " +
                    std::to_string(recorded.size()) + " recorded conflict(s).\n";
    if (overlaps.empty() && conflicts.empty() && recorded.empty()) t += "No overlapping scopes or conflicting proposals.\n";
    for (const auto& o : overlaps) t += "- Scope: " + o.text() + "\n";
    for (const auto& c : conflicts) t += "- Proposals: " + c.text() + "\n";
    for (const auto& r : recorded) {
        t += "- Recorded conflict: candidate " + shortHash(r.record) + " of " + r.taskKey + " could not be carried onto version " +
             r.checkedRevision.str() + ":";
        for (const auto& x : r.reasons) t += " " + x.kind + " " + x.detail;
        t += "\n";
    }
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<TaskConflictView> buildTaskConflictView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session) {
    auto sv = sessions.load(session);
    if (!sv.ok()) return sv.error();
    const auto& v = sv.value();
    auto head = song.snapshot(v.record.branch.str());
    if (!head.ok()) return head.error();
    TaskConflictView out;
    out.session = session;
    out.branch = head.value().branch.name;

    // US1: independent tasks with overlapping scopes.
    for (std::size_t i = 0; i < v.tasks.size(); ++i)
        for (std::size_t j = i + 1; j < v.tasks.size(); ++j) {
            const auto& a = v.tasks[i];
            const auto& b = v.tasks[j];
            const auto& ra = a.assignment.scope.region;
            const auto& rb = b.assignment.scope.region;
            if (!v.graph.independent(a.key, b.key) || !ra.overlaps(rb)) continue;
            const auto& ta = a.assignment.scope.tracks;
            const auto& tb = b.assignment.scope.tracks;
            std::vector<std::string> shared;
            if (ta.empty()) shared = tb;
            else if (tb.empty()) shared = ta;
            else {
                for (const auto& x : ta)
                    if (std::find(tb.begin(), tb.end(), x) != tb.end()) shared.push_back(x);
                if (shared.empty()) continue;
            }
            ScopeOverlap o;
            o.a = a.key;
            o.b = b.key;
            o.wholeSong = ra.song && rb.song;
            if (!o.wholeSong) {
                o.fromBar = ra.song ? rb.fromBar : rb.song ? ra.fromBar : std::max(ra.fromBar, rb.fromBar);
                o.toBar = ra.song ? rb.toBar : rb.song ? ra.toBar : std::min(ra.toBar, rb.toBar);
            }
            std::sort(shared.begin(), shared.end());
            o.tracks = std::move(shared);
            out.overlaps.push_back(std::move(o));
        }

    // US2: pending candidates and their change items.
    std::set<std::string> decided;
    {
        auto rd = song.store().read();
        if (!rd.ok()) return rd.error();
        auto ds = sessionDecisions(*rd.value(), session);
        if (!ds.ok()) return ds.error();
        for (const auto& d : ds.value())
            if (d.subject == DecisionSubject::Patch && !d.candidate.empty()) decided.insert(d.candidate);
    }
    std::vector<Pending> pending;
    for (std::size_t qi = 0; qi < v.tasks.size(); ++qi) {
        const auto& t = v.tasks[qi];
        auto rec = conflictRecords(song.store(), t.record.id);
        if (!rec.ok()) out.notes.push_back("task " + t.key + ": recorded conflicts could not be read (" + rec.error().code + ")");
        else
            for (const auto& r : rec.value()) out.recorded.push_back({t.key, r.record, r.checkedRevision, r.reasons});
        auto sup = supersededRecords(song.store(), t.record.id);
        std::set<std::string> superseded;
        if (sup.ok()) superseded.insert(sup.value().begin(), sup.value().end());
        else out.notes.push_back("task " + t.key + ": superseded candidates could not be read (" + sup.error().code + ")");
        auto cands = listCandidates(song, t.record.id);
        if (!cands.ok()) {
            out.notes.push_back("task " + t.key + ": stored candidates could not be read (" + cands.error().code + ")");
            continue;
        }
        std::size_t order = 0;
        for (const auto& c : cands.value()) {
            if (decided.count(c.recordHash) || superseded.count(c.recordHash)) continue;
            Pending p;
            p.record = c.recordHash;
            p.task = t.record.id;
            p.key = t.key;
            p.role = t.record.role;
            p.queue = qi;
            p.order = order++;
            p.items = c.record.evaluation.footprint;
            auto loaded = loadCandidate(song, c.recordHash);
            if (!loaded.ok()) {
                out.notes.push_back("task " + t.key + ": candidate " + shortHash(c.recordHash) + " could not be loaded (" + loaded.error().code + ")");
                continue;
            }
            for (StableId id : loaded.value().patch.remove) p.items.push_back("note:" + std::to_string(id));
            for (const auto& m : loaded.value().patch.modify) p.items.push_back("note:" + std::to_string(m.id));
            pending.push_back(std::move(p));
        }
    }
    for (std::size_t i = 0; i < pending.size(); ++i)
        for (std::size_t j = i + 1; j < pending.size(); ++j) {
            if (pending[i].task == pending[j].task) continue;
            auto ov = changeOverlap(pending[i].items, pending[j].items);
            if (ov.empty()) continue;
            const auto& a = pending[i];
            const auto& b = pending[j];
            out.conflicts.push_back({{a.record, a.task, a.key, a.role}, {b.record, b.task, b.key, b.role}, std::move(ov)});
        }
    return out;
}

std::string_view conflictActionName(ConflictAction a) {
    switch (a) {
        case ConflictAction::Compare: return "compare";
        case ConflictAction::Rebase: return "rebase";
        case ConflictAction::Reject: return "reject";
    }
    return "compare";
}

const std::vector<ConflictAction>& conflictActions() {
    static const std::vector<ConflictAction> all{ConflictAction::Compare, ConflictAction::Rebase, ConflictAction::Reject};
    return all;
}

TaskConflictActions::TaskConflictActions(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime TaskConflictActions::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<CandidateComparison> TaskConflictActions::compare(std::string_view a, std::string_view b) { return compareCandidates(*song_, a, b); }

Result<RebaseOutcome> TaskConflictActions::rebase(const ws::SessionId& session, std::string_view record) {
    auto sv = sessions_->load(session);
    if (!sv.ok()) return sv.error();
    for (const auto& t : sv.value().tasks) {
        auto cands = listCandidates(*song_, t.record.id);
        if (!cands.ok()) continue;
        for (const auto& c : cands.value()) {
            if (c.recordHash != record) continue;
            if (song_->readOnly()) return Error{"ws.service.read_only", "the workspace is read-only; nothing was rebased"};
            auto head = song_->snapshot(sv.value().record.branch.str());
            if (!head.ok()) return head.error();
            return rebaseCandidate(*song_, *ids_, t.record.id, readSetFor(t), ingestScopeOf(t.assignment), c, head.value(), now());
        }
    }
    return Error{"orch.conflicts.unknown", "no stored candidate " + std::string(record) + " in this session"};
}

Result<ModeDecision> TaskConflictActions::reject(const ws::SessionId& session, std::string_view record, const TaskActor& actor, std::string rationale) {
    if (song_->readOnly()) return Error{"ws.service.read_only", "the workspace is read-only; nothing was rejected"};
    auto inbox = buildApprovalInbox(*song_, *sessions_);
    if (!inbox.ok()) return inbox.error();
    for (const auto& item : inbox.value().items)
        if (item.kind == InboxItemKind::Patch && item.session == session && item.candidate == record) {
            ApprovalInboxActions decide(*song_, *sessions_, *ids_, clock_);
            return decide.decide(item, DecisionChoice::Reject, actor, std::move(rationale));
        }
    return Error{"orch.conflicts.not_waiting", "this candidate is not waiting for the person's decision"};
}

}  // namespace mg::orch
