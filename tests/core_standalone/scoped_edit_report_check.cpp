// MG-3022 report of a scoped edit: intended and actual changed notes, prior score kept on refusal. Modes:
//   committed  backlog.mg_3022.ac01_intended_and_actual: a planted scoped proposal rewriting the bass in bars 5-8 is
//              accepted through the reporting variant; intended == actual == the notes that differ between the two
//              stored versions (read by the test and compared by its own note diff); an edit that changes nothing
//              reports 0 and 0; a list of 25 ids shows 20 and "(+5 more)".
//   refused    backlog.mg_3022.ac01_prior_score_kept_on_refusal: outside-scope, stale and locked refusals (and two
//              proposal-set refusals) each leave actual empty and head revision and content hash unchanged.
//   planted    backlog.mg_3022.ac01_planted_report_rejected: the oracle accepts the real reports and rejects a report
//              whose actual list misses a changed note and one claiming the prior score was kept while the head moved.
// Qt-free, in-memory, offline. Contract: specs/3022-mg-3022-cap-workspace-locks-scoped-edit-report-eng/contracts/.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/scoped_accept.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;

constexpr Tick kBar = 1920;
constexpr Tick kBegin = 4 * kBar, kEnd = 8 * kBar;  // bars 5-8

Note mk(Composition& c, Tick start, Tick dur, int pitch, int vel, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    n.locked = locked;
    return n;
}

// 12 bars: Bass one note per bar (bar 6 note-locked), Pad one chord per bar.
Composition fixture() {
    Composition c;
    c.title = "scoped report";
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = TrackRole::Pad;
    pad.channel = 2;
    for (int b = 0; b < 12; ++b) bass.notes.push_back(mk(c, b * kBar, 960, 40, 100, b == 5));
    for (int b = 0; b < 12; ++b)
        for (int p : {60, 64, 67}) pad.notes.push_back(mk(c, b * kBar, kBar, p, 70));
    c.tracks = {bass, pad};
    return c;
}

// The test's own note diff: ids present on one side only, or whose note or track differs.
std::vector<StableId> ownDiff(const Composition& a, const Composition& b) {
    std::map<StableId, std::pair<StableId, Note>> x, y;
    for (const auto& t : a.tracks)
        for (const auto& n : t.notes) x[n.id] = {t.id, n};
    for (const auto& t : b.tracks)
        for (const auto& n : t.notes) y[n.id] = {t.id, n};
    std::vector<StableId> out;
    for (const auto& [id, v] : x)
        if (!y.count(id) || !(y[id].first == v.first && y[id].second == v.second)) out.push_back(id);
    for (const auto& [id, v] : y)
        if (!x.count(id)) out.push_back(id);
    std::sort(out.begin(), out.end());
    return out;
}

edit::ScopedProposal proposalOn(const Snapshot& h, Composition result) {
    edit::ScopedProposal p;
    p.baseToken = h.token.str();
    p.base = h.envelope.score;
    p.result = std::move(result);
    p.scope.tracks = {h.envelope.score.tracks[0].id};
    p.scope.begin = kBegin;
    p.scope.end = kEnd;
    return p;
}

// Rewrites the bass in bars 5-8 except the locked bar-6 note: bar 5 and 7 pitches change, bar 8 removed, one added.
struct Rewrite {
    Composition result;
    std::vector<StableId> added, removed, altered;
};
Rewrite rewriteBass(const Composition& base) {
    Rewrite w{base, {}, {}, {}};
    auto& notes = w.result.tracks[0].notes;
    notes[4].pitch = 43;
    notes[6].pitch = 45;
    w.altered = {notes[4].id, notes[6].id};
    w.removed = {notes[7].id};
    notes.erase(notes.begin() + 7);
    const Note added = mk(w.result, 7 * kBar + 960, 480, 47, 96);
    w.added = {added.id};
    notes.push_back(added);
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return w;
}

struct Song {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> person;
};
int openSong(Song& s) {
    auto created = WorkspaceService::create(s.store, "Report");
    CHECK(created.ok());
    s.svc.emplace(std::move(created).take());
    auto b = DocumentBridge::attach(*s.svc);
    CHECK(b.ok());
    s.person.emplace(std::move(b).take());
    // Content first, then the lock alone (a lock change carries no other content change).
    Composition unlocked = fixture();
    unlocked.tracks[0].notes[5].locked = false;
    CHECK(s.person->edit(unlocked, "seed").ok());
    CHECK(s.person->edit(fixture(), "lock bar 6").ok());
    return 0;
}

// The oracle: the report must match what the test itself read before and after the attempt.
bool reportHolds(const ScopedEditReport& r, const Snapshot& before, const Snapshot& after) {
    if (r.beforeRevision != before.revision.id || r.beforeHash != before.revision.envelopeHash) return false;
    if (r.afterRevision != after.revision.id || r.afterHash != after.revision.envelopeHash) return false;
    const bool moved = before.revision.id != after.revision.id || before.revision.envelopeHash != after.revision.envelopeHash;
    if (r.committed) {
        if (r.refusal || r.priorKept || r.actual != ownDiff(before.envelope.score, after.envelope.score)) return false;
        std::vector<StableId> intended = r.added;
        intended.insert(intended.end(), r.removed.begin(), r.removed.end());
        intended.insert(intended.end(), r.altered.begin(), r.altered.end());
        std::sort(intended.begin(), intended.end());
        return r.agree == (intended == r.actual);
    }
    return r.refusal && r.actual.empty() && r.priorKept && *r.priorKept == !moved;
}

bool ascending(const std::vector<StableId>& v) { return std::is_sorted(v.begin(), v.end()); }

int committed() {
    Song s;
    CHECK(openSong(s) == 0);
    const Snapshot before = s.svc->snapshot("main").take();
    const Rewrite w = rewriteBass(before.envelope.score);
    const auto r = acceptScopedProposalReported(*s.svc, proposalOn(before, w.result), "main", Actor::user());
    if (r.refusal) std::fprintf(stderr, "%s: %s\n", r.refusal->code.c_str(), r.refusal->message.c_str());
    CHECK(r.committed && r.result && !r.refusal && !r.priorKept);
    const Snapshot after = s.svc->snapshot("main").take();
    CHECK(after.revision.id == r.result->revision && after.revision.id != before.revision.id);
    CHECK(r.added == w.added && r.removed == w.removed && r.altered == w.altered && r.outside.empty());
    const auto changed = ownDiff(before.envelope.score, after.envelope.score);
    CHECK(changed.size() == 4 && r.actual == changed);  // actual = exactly the notes that differ between the versions
    CHECK(r.agree);
    CHECK(ascending(r.added) && ascending(r.removed) && ascending(r.altered) && ascending(r.actual));
    CHECK(reportHolds(r, before, after));
    const Json j = scopedEditReportJson(r);
    CHECK(j["schema"].asString() == "mg.ws.scoped_edit_report/1" && j["committed"].asBool() && j["agree"].asBool());
    CHECK(r.text().find("intended and actual agree: yes") != std::string::npos);

    // A scoped edit that changes nothing: committed or refused exactly as today; intended 0 and actual 0.
    const Snapshot h = s.svc->snapshot("main").take();
    const auto none = acceptScopedProposalReported(*s.svc, proposalOn(h, h.envelope.score), "main", Actor::user());
    CHECK(none.added.empty() && none.removed.empty() && none.altered.empty() && none.actual.empty());
    CHECK(reportHolds(none, h, s.svc->snapshot("main").take()));

    // Lists in text are cut at 20 ids.
    ScopedEditReport many;
    for (StableId id = 1; id <= 25; ++id) many.added.push_back(id);
    const std::string text = many.text();
    CHECK(text.find("(+5 more)") != std::string::npos && text.find(", 20") != std::string::npos &&
          text.find(", 21") == std::string::npos);
    std::printf("scoped_edit_report_check: OK committed\n");
    return 0;
}

// One refusal: actual empty, head revision and content hash unchanged, the oracle holds.
int expectKept(const ScopedEditReport& r, const Snapshot& before, Song& s, const std::string& code) {
    const Snapshot after = s.svc->snapshot("main").take();
    if (r.refusal) std::fprintf(stderr, "refusal %s: %s\n", r.refusal->code.c_str(), r.refusal->message.c_str());
    CHECK(!r.committed && r.refusal && r.refusal->code.rfind(code, 0) == 0);
    CHECK(r.actual.empty() && r.priorKept && *r.priorKept);
    CHECK(after.revision.id == before.revision.id && after.revision.envelopeHash == before.revision.envelopeHash);
    CHECK(r.beforeRevision == r.afterRevision && r.beforeHash == r.afterHash && !r.beforeHash.empty());
    CHECK(reportHolds(r, before, after));
    CHECK(r.text().find("prior score kept: yes") != std::string::npos);
    return 0;
}

int refused() {
    Song s;
    CHECK(openSong(s) == 0);
    {  // outside the scope: the rewrite also changes one pad note in bar 1
        const Snapshot before = s.svc->snapshot("main").take();
        Rewrite w = rewriteBass(before.envelope.score);
        w.result.tracks[1].notes[0].velocity = 71;
        const StableId pad = w.result.tracks[1].notes[0].id;
        const auto r = acceptScopedProposalReported(*s.svc, proposalOn(before, w.result), "main", Actor::user());
        CHECK(expectKept(r, before, s, "ws.service.out_of_scope") == 0);
        CHECK(r.outside == std::vector<StableId>{pad});
        CHECK(r.added == w.added && r.altered == w.altered);  // the intended notes are still reported
    }
    {  // stale: the head moved after the proposal was made
        const Snapshot made = s.svc->snapshot("main").take();
        const Rewrite w = rewriteBass(made.envelope.score);
        Composition other = s.person->score();
        other.tracks[1].notes[3].velocity = 72;
        CHECK(s.person->edit(other, "pad edit").ok());
        const Snapshot before = s.svc->snapshot("main").take();
        const auto r = acceptScopedProposalReported(*s.svc, proposalOn(made, w.result), "main", Actor::user());
        CHECK(expectKept(r, before, s, "ws.service.stale") == 0);
        CHECK(r.refusal->message.find("regenerate on the current version") != std::string::npos);
    }
    {  // a locked note in scope
        const Snapshot before = s.svc->snapshot("main").take();
        Composition result = before.envelope.score;
        CHECK(result.tracks[0].notes[5].locked);
        result.tracks[0].notes[5].velocity = 80;
        const auto r = acceptScopedProposalReported(*s.svc, proposalOn(before, result), "main", Actor::user());
        CHECK(expectKept(r, before, s, "ws.service.lock") == 0);
    }
    {  // proposal set: a rejected member and an unknown id
        const Snapshot before = s.svc->snapshot("main").take();
        edit::ProposalSet set;
        const auto id = set.add(proposalOn(before, rewriteBass(before.envelope.score).result), 7);
        CHECK(set.reject(id).ok());
        const auto r = acceptFromSetReported(*s.svc, set, id, "main", Actor::user());
        CHECK(expectKept(r, before, s, "regen.proposal_rejected") == 0);
        const auto u = acceptFromSetReported(*s.svc, set, id + 100, "main", Actor::user());
        CHECK(expectKept(u, before, s, "regen.proposal_unknown") == 0);
    }
    std::printf("scoped_edit_report_check: OK refused\n");
    return 0;
}

int planted() {
    Song s;
    CHECK(openSong(s) == 0);
    const Snapshot before = s.svc->snapshot("main").take();
    const Rewrite w = rewriteBass(before.envelope.score);
    // A refusal first (outside scope), then the real commit.
    Composition bad = w.result;
    bad.tracks[1].notes[0].velocity = 71;
    const auto refusedReport = acceptScopedProposalReported(*s.svc, proposalOn(before, bad), "main", Actor::user());
    CHECK(reportHolds(refusedReport, before, s.svc->snapshot("main").take()));
    const auto real = acceptScopedProposalReported(*s.svc, proposalOn(before, w.result), "main", Actor::user());
    const Snapshot after = s.svc->snapshot("main").take();
    CHECK(real.committed && reportHolds(real, before, after));

    // Planted 1: the actual list leaves out one changed note.
    ScopedEditReport missing = real;
    missing.actual.erase(missing.actual.begin());
    CHECK(!reportHolds(missing, before, after));
    // Planted 2: "prior score kept" claimed while the head moved.
    ScopedEditReport claimed = real;
    claimed.committed = false;
    claimed.result.reset();
    claimed.refusal = Error{"ws.service.stale", "planted"};
    claimed.actual.clear();
    claimed.agree = false;
    claimed.priorKept = true;
    CHECK(!reportHolds(claimed, before, after));
    std::printf("scoped_edit_report_check: OK planted\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(scoped_edit_report_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "committed") return committed();
    if (mode == "refused") return refused();
    if (mode == "planted") return planted();
    std::fprintf(stderr, "usage: scoped_edit_report_check committed|refused|planted\n");
    return 2;
}
