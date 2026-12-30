// MG-444 agent overlay (see include/midigenesis/arrange/agent_overlay.h). Qt-free, read only.
#include "midigenesis/arrange/agent_overlay.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/timeline/status_words.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::arrange {

namespace {

using CellKey = std::pair<int, int>;  // track, section

int sectionOfBar(const Composition& c, int bar) {
    for (std::size_t i = 0; i < c.sections.size(); ++i)
        if (bar >= c.sections[i].startBar && bar < c.sections[i].startBar + c.sections[i].bars) return static_cast<int>(i);
    return -1;
}

int sectionOfTick(const Composition& c, Tick t) { return sectionOfBar(c, c.timeMap.tickToBar(std::max<Tick>(t, 0)).bar); }

std::string chordKey(const ChordEvent& ch) {
    Json j = Json::object();
    j["s"] = static_cast<std::int64_t>(ch.start);
    j["d"] = static_cast<std::int64_t>(ch.duration);
    j["y"] = ch.symbol;
    j["r"] = ch.roman;
    j["o"] = ch.root;
    j["b"] = ch.bass;
    Json p = Json::array();
    for (int x : ch.pitchClasses) p.push(Json(x));
    j["p"] = p;
    return j.dump();
}

struct Diff {
    std::map<CellKey, std::array<int, 3>> cells;  // added, removed, changed
    int added = 0, removed = 0, changed = 0;
    bool harmony = false;
};

// Notes are matched by stable id within the track of the same stable id; a note present on both sides but different
// counts as changed (in the cell of its new onset), a note only in the candidate as added, only in the base as removed.
Diff diffScores(const Composition& base, const Composition& cand) {
    Diff d;
    std::map<StableId, std::size_t> baseTrack;
    for (std::size_t i = 0; i < base.tracks.size(); ++i) baseTrack[base.tracks[i].id] = i;
    std::map<StableId, const Track*> candTracks;
    for (const auto& t : cand.tracks) candTracks[t.id] = &t;
    auto bump = [&](int track, Tick at, int what) {
        auto& c = d.cells[{track, sectionOfTick(base, at)}];
        ++c[static_cast<std::size_t>(what)];
        (what == 0 ? d.added : what == 1 ? d.removed : d.changed)++;
    };
    for (std::size_t ti = 0; ti < base.tracks.size(); ++ti) {
        const auto& bt = base.tracks[ti];
        auto it = candTracks.find(bt.id);
        std::map<StableId, const Note*> cn;
        if (it != candTracks.end())
            for (const auto& n : it->second->notes) cn[n.id] = &n;
        std::set<StableId> seen;
        for (const auto& n : bt.notes) {
            auto f = cn.find(n.id);
            if (f == cn.end()) bump(static_cast<int>(ti), n.start, 1);
            else {
                seen.insert(n.id);
                if (!(*f->second == n)) bump(static_cast<int>(ti), f->second->start, 2);
            }
        }
        for (const auto& [id, n] : cn)
            if (!seen.count(id)) bump(static_cast<int>(ti), n->start, 0);
    }
    // Notes on tracks the base does not have are reported on the new-tracks row (-2) as added.
    for (const auto& t : cand.tracks)
        if (!baseTrack.count(t.id))
            for (const auto& n : t.notes) bump(-2, n.start, 0);
    std::multiset<std::string> bc, cc;
    for (const auto& ch : base.chords) bc.insert(chordKey(ch));
    for (const auto& ch : cand.chords) cc.insert(chordKey(ch));
    if (bc != cc || !(base.keyChanges == cand.keyChanges) || !(base.key == cand.key)) {
        d.harmony = true;
        std::set<int> secs;
        for (const auto& ch : base.chords)
            if (!cc.count(chordKey(ch))) secs.insert(sectionOfTick(base, ch.start));
        for (const auto& ch : cand.chords)
            if (!bc.count(chordKey(ch))) secs.insert(sectionOfTick(base, ch.start));
        if (secs.empty()) secs.insert(-1);
        for (int s : secs) d.cells[{-1, s}];  // presence marks the harmony cell
    }
    return d;
}

}  // namespace

std::string_view overlayItemKindName(OverlayItemKind k) {
    switch (k) {
        case OverlayItemKind::Task: return "task";
        case OverlayItemKind::Proposal: return "proposal";
        case OverlayItemKind::Candidate: return "candidate";
    }
    return "candidate";
}

const OverlayCell* AgentOverlay::cellAt(int track, int section) const {
    for (const auto& c : cells)
        if (c.track == track && c.section == section) return &c;
    return nullptr;
}

std::string AgentOverlay::cellText(const OverlayCell& c) const {
    std::ostringstream os;
    int changes = 0;
    for (auto i : c.items)
        if (items[i].kind != OverlayItemKind::Task) ++changes;
    os << changes << (changes == 1 ? " pending change" : " pending changes");
    if (c.track >= 0) os << " (+" << c.added << " -" << c.removed << " ~" << c.changed << " notes)";
    os << ":";
    for (auto i : c.items) {
        const auto& it = items[i];
        os << " " << overlayItemKindName(it.kind) << " " << it.id << " [" << it.role << ", " << it.status << "]";
        if (it.revision) os << " revision " << it.revision->str();
        os << ";";
    }
    return os.str();
}

std::string AgentOverlay::text() const {
    std::ostringstream os;
    os << "AI work over version " << baseToken << ": " << items.size() << " item(s). Statuses are stored states, not progress estimates.";
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        os << "\n" << overlayItemKindName(it.kind) << " " << it.id << " - role " << it.role << ", status " << it.status;
        if (!it.branch.empty()) os << ", branch " << it.branch;
        if (it.revision) os << ", revision " << it.revision->str();
        if (it.kind != OverlayItemKind::Task && (it.revision || !it.branch.empty()))
            os << ", notes +" << it.added << " -" << it.removed << " ~" << it.changed << (it.harmonyChanged ? ", harmony changed" : "");
        if (it.stale) os << tl::kOlderVersionWords;
        if (!it.note.empty()) os << " (" << it.note << ")";
    }
    return os.str();
}

AgentOverlay buildAgentOverlay(const Composition& base, const std::string& baseToken, const std::optional<ws::SessionRecord>& session,
                               const std::vector<CandidateInput>& candidates) {
    AgentOverlay o;
    o.baseToken = baseToken;
    std::map<std::string, const CandidateInput*> byBranch;
    std::map<std::string, const CandidateInput*> byRevision;
    for (const auto& c : candidates) {
        byBranch[c.branch] = &c;
        byRevision[c.revision.str()] = &c;
    }
    std::map<CellKey, OverlayCell> cells;
    std::set<std::string> usedBranches;
    auto attach = [&](std::size_t idx, const Composition& score) {
        auto d = diffScores(base, score);
        auto& it = o.items[idx];
        it.added = d.added;
        it.removed = d.removed;
        it.changed = d.changed;
        it.harmonyChanged = d.harmony;
        for (const auto& [k, v] : d.cells) {
            auto& cell = cells[k];
            cell.track = k.first;
            cell.section = k.second;
            if (std::find(cell.items.begin(), cell.items.end(), idx) == cell.items.end()) cell.items.push_back(idx);
            cell.added += v[0];
            cell.removed += v[1];
            cell.changed += v[2];
        }
    };
    // Proposals of the session record.
    std::map<std::string, std::vector<std::size_t>> proposalsByRole;
    if (session) {
        for (const auto& p : session->proposals) {
            OverlayItem it;
            it.kind = OverlayItemKind::Proposal;
            it.id = p.id;
            it.role = p.role;
            it.status = p.status;
            it.summary = p.summary;
            it.branch = p.candidateBranch;
            it.revision = p.candidateRevision;
            it.stale = !p.baseToken.empty() && p.baseToken != baseToken;
            o.items.push_back(it);
            const std::size_t idx = o.items.size() - 1;
            proposalsByRole[p.role].push_back(idx);
            const CandidateInput* c = nullptr;
            if (p.candidateRevision) {
                auto f = byRevision.find(p.candidateRevision->str());
                if (f != byRevision.end()) c = f->second;
            }
            if (c) {
                usedBranches.insert(c->branch);
                o.items[idx].author = c->author;
                attach(idx, c->score);
            } else if (p.candidateRevision) {
                o.items[idx].note = "stored candidate not found";
            } else {
                o.items[idx].note = "no stored candidate";
            }
        }
    }
    // Agent candidates on draft branches outside the session record.
    for (const auto& c : candidates) {
        if (usedBranches.count(c.branch)) continue;
        OverlayItem it;
        it.kind = OverlayItemKind::Candidate;
        it.id = c.branch;
        it.role = c.author.rfind("agent:", 0) == 0 ? c.author.substr(6) : c.author;
        it.status = "candidate";
        it.branch = c.branch;
        it.revision = c.revision;
        it.author = c.author;
        it.stale = !c.baseToken.empty() && c.baseToken != baseToken;
        o.items.push_back(it);
        attach(o.items.size() - 1, c.score);
    }
    // Tasks: coverage through the proposals of the same role.
    if (session)
        for (std::size_t ti = 0; ti < session->tasks.size(); ++ti) {
            const auto& t = session->tasks[ti];
            OverlayItem it;
            it.kind = OverlayItemKind::Task;
            it.id = "task:" + std::to_string(ti);
            it.role = t.role;
            it.status = t.status;
            o.items.push_back(it);
            const std::size_t idx = o.items.size() - 1;
            bool covered = false;
            for (auto& [k, cell] : cells)
                for (auto pi : proposalsByRole[t.role])
                    if (std::find(cell.items.begin(), cell.items.end(), pi) != cell.items.end() &&
                        std::find(cell.items.begin(), cell.items.end(), idx) == cell.items.end()) {
                        cell.items.push_back(idx);
                        covered = true;
                    }
            if (!covered) o.items[idx].note = "scope not recorded";
        }
    std::set<std::size_t> inCell;
    for (auto& [k, cell] : cells) {
        for (auto i : cell.items) inCell.insert(i);
        o.cells.push_back(std::move(cell));
    }
    for (std::size_t i = 0; i < o.items.size(); ++i)
        if (!inCell.count(i)) o.unscoped.push_back(i);
    return o;
}

Result<AgentOverlay> agentOverlayFor(ws::WorkspaceService& service, std::string_view branch) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    std::optional<ws::SessionRecord> session;
    std::string sessionNote;
    if (auto drafts = ws::latestDrafts(service, branch); drafts.ok()) {
        if (auto text = drafts->get(ws::kSessionDraftKey)) {
            auto rec = ws::parseSessionRecord(*text);
            if (rec.ok()) session = std::move(rec).take();
            else sessionNote = rec.error().code;
        }
    } else {
        return drafts.error();
    }
    auto all = service.branches();
    if (!all.ok()) return all.error();
    std::vector<CandidateInput> candidates;
    for (const auto& b : all.value()) {
        if (b.kind != ws::BranchKind::Draft || b.archived || !b.head) continue;
        auto snap = service.snapshot(b.name);
        if (!snap.ok()) continue;
        if (snap->revision.author.rfind("agent:", 0) != 0) continue;  // only agent-authored candidates
        CandidateInput c;
        c.branch = b.name;
        c.author = snap->revision.author;
        c.revision = snap->revision.id;
        // The token of the version the candidate was forked from (its first parent), for staleness.
        if (!snap->revision.parents.empty())
            if (auto parent = service.snapshotAt(snap->revision.parents.front().str()); parent.ok()) c.baseToken = parent->token.str();
        c.score = snap->envelope.score;
        candidates.push_back(std::move(c));
    }
    auto o = buildAgentOverlay(head->envelope.score, head->token.str(), session, candidates);
    if (!sessionNote.empty()) {
        OverlayItem it;
        it.kind = OverlayItemKind::Task;
        it.id = "session";
        it.status = "unreadable";
        it.note = "the stored composer-session record could not be read (" + sessionNote + ")";
        o.items.push_back(it);
        o.unscoped.push_back(o.items.size() - 1);
    }
    return o;
}

}  // namespace mg::arrange
