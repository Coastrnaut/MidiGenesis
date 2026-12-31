// Candidate browser (MG-497). See include/midigenesis/orchestration/candidate_browser.h.
#include "midigenesis/orchestration/candidate_browser.h"

#include "midigenesis/orchestration/candidate_annotations.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::orch {

namespace {

struct Stored {
    CandidateRecord record;
    std::string hash;
};

std::string statusWords(CandidateStatus s) {
    switch (s) {
        case CandidateStatus::Undecided: return "undecided (waiting for your decision)";
        case CandidateStatus::Approved: return "approved";
        case CandidateStatus::Rejected: return "rejected";
        case CandidateStatus::Revise: return "revise (revision requested)";
        case CandidateStatus::Stale: return "stale (undecided; the song changed since it was prepared)";
    }
    return "undecided";
}

std::string sectionFor(const Composition& base, const TaskRegion& region, bool& whole, int& from, int& to) {
    whole = region.song;
    if (region.song) {
        from = to = 0;
        return kWholeSong;
    }
    from = region.fromBar;
    to = region.toBar;
    for (const auto& s : base.sections)
        if (s.startBar + 1 == region.fromBar && s.startBar + s.bars == region.toBar && !s.label.empty()) return s.label;
    return "bars " + std::to_string(region.fromBar) + "-" + std::to_string(region.toBar);
}

}  // namespace

std::string_view candidateStatusName(CandidateStatus s) {
    switch (s) {
        case CandidateStatus::Undecided: return "undecided";
        case CandidateStatus::Approved: return "approved";
        case CandidateStatus::Rejected: return "rejected";
        case CandidateStatus::Revise: return "revise";
        case CandidateStatus::Stale: return "stale";
    }
    return "undecided";
}

std::optional<CandidateStatus> candidateStatusFromName(std::string_view name) {
    for (auto s : {CandidateStatus::Undecided, CandidateStatus::Approved, CandidateStatus::Rejected, CandidateStatus::Revise, CandidateStatus::Stale})
        if (candidateStatusName(s) == name) return s;
    return std::nullopt;
}

std::string CandidateRow::text() const {
    std::string t = "Candidate " + candidate.substr(0, std::min<std::size_t>(candidate.size(), 16)) + " - " + role + " - ";
    t += taskKey.empty() ? "task " + task.str() + " (no session)" : "task " + taskKey;
    t += " - " + section + ". Status: " + statusWords(status) + ".";
    if (baseMoved && status != CandidateStatus::Stale) t += " The song has changed since it was prepared.";
    t += " Branch " + branch + "; candidate branch " + candidateBranch + ".";
    t += " Changes: " + std::to_string(added) + " added, " + std::to_string(removed) + " removed, " + std::to_string(modified) + " modified.";
    for (std::size_t i = 0; i < tags.size(); ++i) t += (i ? ", " : " Tags: ") + tags[i];
    if (!tags.empty()) t += ".";
    t += " Source: " + (mock ? std::string("scripted test result (mock), ") : std::string()) + "profile " + providerProfile +
         (model.empty() ? "" : ", model " + model) + ".";
    t += " Stored " + ws::formatUtc(createdAt) + ".";
    return t;
}

bool CandidateFilter::matches(const CandidateRow& r) const {
    if (task && r.task.str() != *task) return false;
    if (branch && r.branch != *branch) return false;
    if (section && r.section != *section) return false;
    if (provider && r.providerProfile != *provider) return false;
    if (status && r.status != *status) return false;
    if (tag && std::find(r.tags.begin(), r.tags.end(), *tag) == r.tags.end()) return false;
    return true;
}

CandidateFacets CandidateBrowser::facets() const {
    std::set<std::string> t, b, s, p, g;
    std::set<int> st;
    for (const auto& r : rows) {
        t.insert(r.task.str());
        b.insert(r.branch);
        s.insert(r.section);
        p.insert(r.providerProfile);
        g.insert(r.tags.begin(), r.tags.end());
        st.insert(static_cast<int>(r.status));
    }
    CandidateFacets f;
    f.tasks.assign(t.begin(), t.end());
    f.branches.assign(b.begin(), b.end());
    f.sections.assign(s.begin(), s.end());
    f.providers.assign(p.begin(), p.end());
    f.tags.assign(g.begin(), g.end());
    for (int v : st) f.statuses.push_back(static_cast<CandidateStatus>(v));
    return f;
}

std::string CandidateBrowser::text() const {
    std::string t;
    if (rows.empty()) t = notes.empty() && !filtered ? "No candidates are stored for this song.\n" : "No candidate matches the chosen filters.\n";
    else t = std::to_string(rows.size()) + " stored candidate(s):\n";
    for (std::size_t i = 0; i < rows.size(); ++i) t += std::to_string(i + 1) + ". " + rows[i].text() + "\n";
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<CandidateBrowser> browseCandidates(ws::WorkspaceService& song, SessionService& sessions) {
    using R = Result<CandidateBrowser>;
    // 1. Every candidate event and record, oldest first, in one read transaction.
    std::vector<Stored> stored;
    std::set<std::string> annotated;  // tasks with candidate notes
    {
        auto rd = song.store().read();
        if (!rd.ok()) return rd.error();
        auto evs = rd.value()->events(kMaxCandidateEventsScanned);
        if (!evs.ok()) return evs.error();
        const auto& list = evs.value();
        std::set<std::string> seen;
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            if (it->kind == kAnnotationEvent && it->subject) annotated.insert(*it->subject);
            if (it->kind != kCandidateStoredEvent) continue;
            auto payload = Json::parse(it->payload);
            if (!payload.ok() || !payload.value()["record"].isString()) return R::fail("cand.record", "a candidate event is malformed");
            const std::string hash = payload.value()["record"].asString();
            if (!seen.insert(hash).second) continue;
            auto bytes = rd.value()->blobs().get(hash, ws::BlobKind::Candidate);
            if (!bytes.ok()) return bytes.error();
            auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
            if (!j.ok()) return R::fail("cand.record", "a candidate record is not JSON");
            auto rec = candidateRecordFromJson(j.value());
            if (!rec.ok()) return rec.error();
            if (it->subject.value_or("") != rec.value().task.str()) return R::fail("cand.integrity", "a candidate event names another task's record");
            stored.push_back(Stored{std::move(rec).take(), hash});
        }
    }
    CandidateBrowser out;
    // MG-2542: the tags of the person's latest notes, read once per task that has notes.
    std::map<std::string, std::vector<std::string>> tagsOf;  // candidate -> tags
    std::set<std::string> asked;
    for (const auto& s : stored) {
        const std::string task = s.record.task.str();
        if (!annotated.count(task) || !asked.insert(task).second) continue;
        auto notes = taskAnnotations(song, s.record.task);
        if (!notes.ok()) {
            out.notes.push_back("the notes of task " + task + " could not be read (" + notes.error().code + "); its candidates are listed without tags");
            continue;
        }
        for (const auto& a : notes.value()) tagsOf[a.candidate] = a.content.tags;
    }
    // 2. Sessions, their tasks and decisions.
    struct TaskInfo {
        const SessionTaskView* task = nullptr;
        std::size_t session = 0;
    };
    std::vector<SessionView> views;
    std::vector<std::string> branchNames;
    std::vector<std::string> headTokens;
    std::vector<std::map<std::string, DecisionChoice>> decided;  // candidate -> newest patch decision
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    auto branches = song.branches();
    if (!branches.ok()) return branches.error();
    auto nameOf = [&](const ws::BranchId& id) -> std::string {
        for (const auto& b : branches.value())
            if (b.id == id) return b.name;
        return id.str();
    };
    auto headOf = [&](const std::string& ref) -> std::string {
        auto snap = song.snapshot(ref);
        return snap.ok() ? snap.value().token.str() : std::string();
    };
    for (const auto& rec : list.value()) {
        auto view = sessions.load(rec.id);
        if (!view.ok()) {
            out.notes.push_back("session " + rec.id.str() + " could not be read (" + view.error().code + "); its candidates are listed without it");
            continue;
        }
        std::map<std::string, DecisionChoice> d;
        {
            auto rd = song.store().read();
            if (!rd.ok()) return rd.error();
            auto ds = sessionDecisions(*rd.value(), rec.id);
            if (!ds.ok()) {
                out.notes.push_back("decisions of session " + rec.id.str() + " could not be read (" + ds.error().code + ")");
            } else {
                for (const auto& x : ds.value())
                    if (x.subject == DecisionSubject::Patch && !x.candidate.empty()) d[x.candidate] = x.choice;  // oldest first: newest wins
            }
        }
        views.push_back(std::move(view).take());
        branchNames.push_back(nameOf(views.back().record.branch));
        headTokens.push_back(headOf(views.back().record.branch.str()));
        decided.push_back(std::move(d));
    }
    std::map<std::string, TaskInfo> tasks;
    for (std::size_t i = 0; i < views.size(); ++i)
        for (const auto& t : views[i].tasks) tasks[t.record.id.str()] = TaskInfo{&t, i};
    // 3. Rows.
    std::map<std::string, Composition> bases;  // base revision -> score (section labels)
    for (std::size_t idx = 0; idx < stored.size(); ++idx) {
        const auto& s = stored[idx];
        const auto& rec = s.record;
        CandidateRow row;
        row.candidate = s.hash;
        if (auto g = tagsOf.find(s.hash); g != tagsOf.end()) row.tags = g->second;
        row.task = rec.task;
        row.candidateBranch = rec.candidateBranch;
        row.role = rec.provenance.role;
        row.providerProfile = rec.provenance.providerProfile;
        row.model = rec.provenance.model;
        row.mock = rec.provenance.mock;
        row.added = rec.evaluation.added;
        row.removed = rec.evaluation.removed;
        row.modified = rec.evaluation.modified;
        row.baseRevision = rec.baseRevision;
        row.createdAt = rec.createdAt;
        row.storageIndex = idx;
        std::string head;
        std::optional<DecisionChoice> choice;
        auto ti = tasks.find(rec.task.str());
        if (ti != tasks.end()) {
            const auto& v = views[ti->second.session];
            const auto* t = ti->second.task;
            row.session = v.record.id;
            row.sessionCreatedAt = v.record.createdAt;
            row.branch = branchNames[ti->second.session];
            row.taskKey = t->key;
            row.queue = t->queue;
            head = headTokens[ti->second.session];
            auto b = bases.find(rec.baseRevision.str());
            if (b == bases.end()) {
                auto snap = song.snapshotAt(rec.baseRevision.str());
                b = bases.emplace(rec.baseRevision.str(), snap.ok() ? snap.value().envelope.score : Composition{}).first;
            }
            row.section = sectionFor(b->second, t->region, row.wholeSong, row.fromBar, row.toBar);
            auto d = decided[ti->second.session].find(s.hash);
            if (d != decided[ti->second.session].end()) choice = d->second;
        } else {
            head = headOf(rec.branch ? rec.branch->str() : std::string("main"));
        }
        row.baseMoved = !head.empty() && head != rec.baseToken;
        if (choice) row.status = *choice == DecisionChoice::Approve ? CandidateStatus::Approved
                                 : *choice == DecisionChoice::Reject ? CandidateStatus::Rejected
                                                                     : CandidateStatus::Revise;
        else row.status = row.baseMoved ? CandidateStatus::Stale : CandidateStatus::Undecided;
        out.rows.push_back(std::move(row));
    }
    std::stable_sort(out.rows.begin(), out.rows.end(), [](const CandidateRow& a, const CandidateRow& b) {
        if (a.session.has_value() != b.session.has_value()) return a.session.has_value();
        if (a.sessionCreatedAt != b.sessionCreatedAt) return a.sessionCreatedAt < b.sessionCreatedAt;
        if (a.session != b.session) return (a.session ? a.session->str() : std::string()) < (b.session ? b.session->str() : std::string());
        if (a.queue != b.queue) return a.queue < b.queue;
        if (a.createdAt != b.createdAt) return a.createdAt < b.createdAt;
        return a.storageIndex < b.storageIndex;
    });
    return out;
}

CandidateBrowser filterCandidates(const CandidateBrowser& all, const CandidateFilter& filter) {
    CandidateBrowser out;
    out.notes = all.notes;
    out.filtered = true;
    for (const auto& r : all.rows)
        if (filter.matches(r)) out.rows.push_back(r);
    return out;
}

}  // namespace mg::orch
