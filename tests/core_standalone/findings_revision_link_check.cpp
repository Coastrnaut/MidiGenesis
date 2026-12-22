// Qt-free check of findings navigation linked to an immutable revision (MG-2526, additions to MG-472). Links only
// mg_core. On the MG-472 mode fixture (20-bar Bass song, guided session) a critic report citing the bar-6 note is
// recorded and the findings view is built at head H1. The person then deletes the cited note and moves the bar-7 note.
//   link     every finding resolved at H1 equals the view's target (track, bars, ticks, sections, notes, missing notes,
//            in song, whole song, revision); the rebuilt view shows the note missing and names the new head; the stale
//            report is true before the rebuild and false after; an unknown revision is refused and nothing is stored;
//            the H1 view text is unchanged.
//   planted  a resolver that uses the branch head instead of the recorded revision fails the same assertions.
// Contract: specs/2526-mg-2526-extends-mg-472-agent-findings-view/contracts/revision-link.md. No provider is contacted.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/agent_findings.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
using Resolver = Result<NavigationTarget> (*)(ws::WorkspaceService&, std::string_view, const AgentFinding&, const std::string& branch);

Result<NavigationTarget> real(ws::WorkspaceService& s, std::string_view rev, const AgentFinding& f, const std::string&) {
    return resolveFindingAt(s, rev, f);
}
// Planted fault: navigation resolved on the moving head of the branch.
Result<NavigationTarget> headResolver(ws::WorkspaceService& s, std::string_view, const AgentFinding& f, const std::string& branch) {
    auto head = s.snapshot(branch);
    if (!head.ok()) return head.error();
    NavigationTarget t = resolveTarget(head.value().envelope.score, f.track, f.bar, f.bars, f.noteIds);
    t.revision = head.value().revision.id.str();
    return t;
}

bool same(const NavigationTarget& a, const NavigationTarget& b) {
    return a.track == b.track && a.fromBar == b.fromBar && a.toBar == b.toBar && a.fromTick == b.fromTick && a.toTick == b.toTick &&
           a.sections == b.sections && a.notes == b.notes && a.missingNotes == b.missingNotes && a.inSong == b.inSong &&
           a.wholeSong == b.wholeSong && a.revision == b.revision;
}
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
const ws::TaskId* taskOfKind(const SessionView& v, TaskKind k) {
    for (const auto& t : v.tasks)
        if (t.kind == k) return &t.record.id;
    return nullptr;
}
Note* noteAtBar(Composition& c, int bar1) {
    for (auto& n : c.tracks[0].notes)
        if (n.start == (bar1 - 1) * mgtest::kModeBar) return &n;
    return nullptr;
}
CriticFinding finding(const std::string& metric, int bar, int bars, std::vector<StableId> notes) {
    CriticFinding f;
    f.id = metric + "@bar" + std::to_string(bar);
    f.metric = metric;
    f.kind = "bar";
    f.bar = bar;
    f.bars = bars;
    f.track = "Bass";
    f.trackIndex = 0;
    f.value = 0.9;
    f.typical = 0.5;
    f.deviation = 0.4;
    f.severity = 0.8;
    f.confidence = 0.7;
    f.noteIds = std::move(notes);
    f.text = "Bass measures high in bar " + std::to_string(bar) + ".";
    return f;
}

int check(Resolver resolve) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "findings", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto sv = sessions.load(sid).take();
    const ws::TaskId harmony = *taskOfKind(sv, TaskKind::Harmony);
    Composition h1score = song.snapshot("main").take().envelope.score;
    const StableId bar6 = noteAtBar(h1score, 6)->id, bar7 = noteAtBar(h1score, 7)->id;
    const std::string metric = analysis::metricRegistry().front().id;
    CriticReport report;
    report.metrics = {metric};
    report.basis = "registered symbolic metrics";
    report.findings = {finding(metric, 6, 1, {bar6}), finding(metric, 7, 2, {bar7})};
    CHECK(recordCriticFindings(song, ids, harmony, report, ws::UtcTime{1700000100000}).value() == 1);

    auto view = buildFindingsView(song, sessions, sid);
    CHECK(view.ok() && view->findings.size() == 2);
    const std::string h1 = view->revision;
    CHECK(!h1.empty() && h1 == song.snapshot("main")->revision.id.str() && view->token == song.snapshot("main")->token.str());
    for (const auto& f : view->findings) CHECK(f.target.revision == h1 && f.target.missingNotes.empty());
    const std::string textH1 = view->text();
    CHECK(textH1.find(h1) == std::string::npos);  // the text does not show the revision
    CHECK(!findingsViewStale(song, view.value()).value());

    // The person deletes the cited bar-6 note and moves the bar-7 note into bar 8.
    {
        Composition e = person.score();
        auto& notes = e.tracks[0].notes;
        notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const Note& n) { return n.id == bar6; }), notes.end());
        for (auto& n : notes)
            if (n.id == bar7) n.start += mgtest::kModeBar;
        CHECK(person.edit(e, "rework bars 6-7").ok());
    }
    CHECK(findingsViewStale(song, view.value()).value());
    const std::size_t e0 = events(store);
    int equal = 0;
    for (const auto& f : view->findings) {
        auto t = resolve(song, h1, f, view->branch);
        CHECK(t.ok());
        CHECK(same(t.value(), f.target));  // the same target as the view showed
        ++equal;
    }
    auto bad = resolveFindingAt(song, "rev_does_not_exist", view->findings.front());
    CHECK(!bad.ok());
    CHECK(events(store) == e0);  // resolving stores nothing
    CHECK(view->text() == textH1);
    auto rebuilt = buildFindingsView(song, sessions, sid);
    CHECK(rebuilt.ok() && rebuilt->revision != h1 && rebuilt->revision == song.snapshot("main")->revision.id.str());
    bool missing = false;
    for (const auto& f : rebuilt->findings)
        for (StableId id : f.target.missingNotes) missing = missing || id == bar6;
    CHECK(missing);
    CHECK(!findingsViewStale(song, rebuilt.value()).value());
    std::printf("findings_revision_link_check: OK link (%d findings re-resolved equal at the view revision, head shows the note missing, stale set then cleared)\n",
                equal);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(findings_revision_link_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "link") return check(&real);
    if (mode == "planted") {
        std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
        CHECK(check(&headResolver) != 0);
        std::printf("findings_revision_link_check: OK planted (head resolver caught)\n");
        return 0;
    }
    std::fprintf(stderr, "usage: findings_revision_link_check link|planted\n");
    return 2;
}
