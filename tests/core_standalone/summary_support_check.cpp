// Qt-free MG-2516 summary support check (extends MG-455; contract
// specs/2516-mg-2516-extends-mg-455-proposal-detail/contracts/summary-check.md). A candidate of bass@s01 adds a long
// Bass note from bar 2 into bar 3 and moves the bar-4 Bass note into bar 1. Its stated findings name bar 1 (Bass), bar 3
// (Bass), bar 4 (Bass, the old place of the moved note), bar 2 (Drums) and bar 4 without a track (supported) and bar 6
// (unsupported, no track). The proposal detail must label each finding as an independent oracle does, give the reasons,
// mark only the unsupported lines in its text, keep the MG-455 text for a fully supported summary and for no summary,
// and write nothing. Planted faults (a track-blind check, the marks removed from the text) are caught.
#include "mg_test_main.h"
#include <exception>
#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/proposal_detail.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
bool has(const std::string& t, const std::string& s) { return t.find(s) != std::string::npos; }

Result<StoredCandidate> storePatch(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& sid, const NotePatch& p) {
    const auto session = sessions.load(sid).take();
    const auto* t = session.task("bass@s01");
    if (!t) return Error{"test.missing", "bass@s01"};
    auto base = song.snapshot("main").take();
    auto r = checkNotePatch(base.envelope.score, IngestScope::bars(t->record.role, t->region.fromBar, t->region.toBar, {"Bass"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", "patch refused"};
    return storeIngestedCandidate(song, ws::processIdGenerator(), t->record.id, CandidateProvenance{t->record.role, "offline", "scripted-fixture", true},
                                  base, r, ws::UtcTime{1700000000000});
}

// Independent oracle: the (track, bar) cells where the base and candidate songs differ, note by note (by stable id).
std::set<std::pair<std::string, int>> oracleCells(const Composition& a, const Composition& b) {
    std::set<std::pair<std::string, int>> cells;
    auto addCells = [&](const std::string& track, const Note& n) {
        for (Tick t = n.start; t < n.start + n.duration; t += 1) {
            cells.insert({track, static_cast<int>(t / mgtest::kModeBar) + 1});
            t = (t / mgtest::kModeBar + 1) * mgtest::kModeBar - 1;  // jump to the end of this bar
        }
    };
    auto find = [](const Composition& c, StableId id, std::string& track) -> const Note* {
        for (const auto& tr : c.tracks)
            for (const auto& n : tr.notes)
                if (n.id == id) {
                    track = tr.name;
                    return &n;
                }
        return nullptr;
    };
    for (const auto& tr : a.tracks)
        for (const auto& n : tr.notes) {
            std::string t2;
            const Note* m = find(b, n.id, t2);
            if (!m || !(*m == n) || t2 != tr.name) {
                addCells(tr.name, n);
                if (m) addCells(t2, *m);
            }
        }
    for (const auto& tr : b.tracks)
        for (const auto& n : tr.notes) {
            std::string t2;
            if (!find(a, n.id, t2)) addCells(tr.name, n);
        }
    return cells;
}

// Empty = the checks equal the oracle's labels and reasons.
std::string judge(const std::vector<Finding>& fs, const std::vector<SummaryCheck>& ks, const std::set<std::pair<std::string, int>>& cells) {
    if (ks.size() != fs.size()) return "one check per finding";
    for (std::size_t i = 0; i < fs.size(); ++i) {
        bool sup = false;
        for (const auto& c : cells)
            if (c.second == fs[i].bar && (fs[i].track.empty() || c.first == fs[i].track)) sup = true;
        const std::string reason = sup ? "" : fs[i].track.empty() ? "no note changed in bar " + std::to_string(fs[i].bar)
                                                                  : "no note changed on track " + fs[i].track + " in bar " + std::to_string(fs[i].bar);
        if (ks[i].finding != i || ks[i].supported != sup || ks[i].reason != reason) return "finding " + std::to_string(i) + " mislabelled";
    }
    return {};
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "support", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const Composition base = song.snapshot("main").take().envelope.score;
    StableId bar4 = 0;
    for (const auto& n : base.tracks[0].notes)
        if (n.start == 3 * mgtest::kModeBar) bar4 = n.id;
    CHECK(bar4 != 0);

    NotePatch p;
    p.add = {NoteAdd{"Bass", 47, mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar, 90}};  // bar 2 beat 3 into bar 3
    NoteModify mv;
    mv.id = bar4;
    mv.start = mgtest::kModeBar * 3 / 4;  // bar 4 -> bar 1 beat 4
    mv.duration = mgtest::kModeBar / 4;
    p.modify = {mv};
    auto cand = storePatch(song, sessions, sid, p).take();
    const auto cells = oracleCells(base, loadCandidate(song, cand.recordHash).take().envelope.score);

    // No summary: no checks, no marks.
    ProposalDetail noSummary;
    {
        auto d = proposalDetail(song, cand.recordHash).take();
        noSummary = d;
        CHECK(d.summaryChecks.empty() && d.summarySupported && d.unsupportedFindings == 0);
        CHECK(!has(d.text(), "not supported by the changed notes"));
    }

    const std::vector<Finding> fs = {{"Bass", 1, "pickup into the downbeat"}, {"Bass", 3, "the long note rings over the bar line"},
                                     {"Bass", 4, "bar 4 left open"},           {"Drums", 2, "a fill under the bass"},
                                     {"", 4, "space before the verse"},        {"", 6, "the verse starts stronger"}};
    CHECK(recordCandidateRationale(song, ids, {cand.recordHash, RationaleSource::Result, "Moves the bar-4 note forward and adds a long note.", fs},
                                   ws::UtcTime{1700000001000}).ok());
    const std::size_t e0 = events(store);
    auto d = proposalDetail(song, cand.recordHash).take();
    CHECK(events(store) == e0);  // reading writes nothing
    CHECK(judge(fs, d.summaryChecks, cells).empty());
    CHECK(d.summarySupported && d.unsupportedFindings == 2);
    CHECK(d.summaryChecks[3].reason == "no note changed on track Drums in bar 2");
    CHECK(d.summaryChecks[5].reason == "no note changed in bar 6");
    for (std::size_t i : {std::size_t(0), std::size_t(1), std::size_t(2), std::size_t(4)}) CHECK(d.summaryChecks[i].supported);
    const std::string t = d.text();
    CHECK(has(t, "- bar 2 (Drums): a fill under the bass\n  (not supported by the changed notes: no note changed on track Drums in bar 2)\n"));
    CHECK(has(t, "- bar 6: the verse starts stronger\n  (not supported by the changed notes: no note changed in bar 6)\n"));
    CHECK(has(t, "- bar 1 (Bass): pickup into the downbeat\n- bar 3 (Bass)"));  // supported lines carry no mark
    CHECK(has(t, "Summary check: 2 of 6 finding(s) not supported by the changed notes (this compares the summary with the notes, it does not judge the music)."));
    CHECK(!has(t, "The summary is not supported"));

    // The same detail with every check supported reads as the MG-455 text (no mark lines at all).
    {
        ProposalDetail allOk = d;
        for (auto& k : allOk.summaryChecks) {
            k.supported = true;
            k.reason.clear();
        }
        allOk.unsupportedFindings = 0;
        const std::string t2 = allOk.text();
        CHECK(!has(t2, "not supported") && !has(t2, "Summary check:"));
        CHECK(has(t2, "- bar 2 (Drums): a fill under the bass\n- bar 4: space"));
    }
    // A result with no changed notes: the whole summary is marked (detail built with no changes).
    {
        ProposalDetail none = d;
        none.changes.clear();
        none.summarySupported = false;
        CHECK(has(none.text(), "(The summary is not supported by the changed notes: no note changed in this result.)"));
    }

    // Byte identity (T010): the fully supported text is the marked text with exactly its mark lines removed, and the
    // no-summary text is the same detail's text built without checks.
    {
        std::string stripped, line;
        for (char ch : t) {
            line += ch;
            if (ch != '\n') continue;
            if (line.rfind("  (not supported by the changed notes: ", 0) != 0 && line.rfind("Summary check: ", 0) != 0 &&
                line.rfind("(The summary is not supported by the changed notes", 0) != 0)
                stripped += line;
            line.clear();
        }
        stripped += line;
        ProposalDetail allOk = d;
        for (auto& k : allOk.summaryChecks) k.supported = true;
        allOk.unsupportedFindings = 0;
        CHECK(allOk.text() == stripped);
        ProposalDetail bare = noSummary;
        bare.summaryChecks.clear();
        CHECK(noSummary.text() == bare.text());
    }

    // The spec's fixture (T011): one Bass note added in bar 1; findings bar 1 (Bass), bar 1 (Drums), bar 4.
    {
        NotePatch one;
        one.add = {NoteAdd{"Bass", 45, mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};  // bar 1 beat 3
        auto c1 = storePatch(song, sessions, sid, one).take();
        const std::vector<Finding> f3 = {{"Bass", 1, "a passing note"}, {"Drums", 1, "a tighter kick"}, {"", 4, "a new fill"}};
        CHECK(recordCandidateRationale(song, ids, {c1.recordHash, RationaleSource::Result, "Adds a passing note.", f3}, ws::UtcTime{1700000002000}).ok());
        const std::size_t e3 = events(store);
        auto d3 = proposalDetail(song, c1.recordHash).take();
        CHECK(events(store) == e3);
        CHECK(d3.summaryChecks.size() == 3 && d3.unsupportedFindings == 2 && d3.summarySupported);
        CHECK(d3.summaryChecks[0].supported);
        CHECK(!d3.summaryChecks[1].supported && d3.summaryChecks[1].reason == "no note changed on track Drums in bar 1");
        CHECK(!d3.summaryChecks[2].supported && d3.summaryChecks[2].reason == "no note changed in bar 4");
        CHECK(has(d3.text(), "Summary check: 2 of 3 finding(s) not supported by the changed notes"));
    }

    // A stored result that changes no note (T009): the whole summary and every finding are unsupported.
    {
        auto session = sessions.load(sid).take();
        const auto* task = session.task("bass@s01");
        CHECK(task != nullptr);
        auto head = song.snapshot("main").take();
        auto r0 = checkNotePatch(head.envelope.score, IngestScope::song(task->record.role), NotePatch{});
        if (r0.outcome != IngestOutcome::Accepted || !r0.candidate) {
            NoteModify same;  // a modification that leaves the note as it is
            same.id = head.envelope.score.tracks[0].notes[0].id;
            same.velocity = head.envelope.score.tracks[0].notes[0].velocity;
            NotePatch noop;
            noop.modify = {same};
            r0 = checkNotePatch(head.envelope.score, IngestScope::song(task->record.role), noop);
        }
        if (r0.outcome != IngestOutcome::Accepted) std::fprintf(stderr, "no-change result refused: %s\n", r0.issues.empty() ? "?" : r0.issues.front().code.c_str());
        CHECK(r0.outcome == IngestOutcome::Accepted);
        auto c0 = storeIngestedCandidate(song, ws::processIdGenerator(), task->record.id,
                                         CandidateProvenance{task->record.role, "offline", "scripted-fixture", true}, head, r0,
                                         ws::UtcTime{1700000003000});
        if (!c0.ok()) std::fprintf(stderr, "no-change result not stored: %s\n", c0.error().code.c_str());
        CHECK(c0.ok());
        const std::vector<Finding> f0 = {{"Bass", 1, "a passing note"}, {"", 2, "more space"}};
        CHECK(recordCandidateRationale(song, ids, {c0.value().recordHash, RationaleSource::Result, "Tidies the bass.", f0}, ws::UtcTime{1700000004000}).ok());
        auto dn = proposalDetail(song, c0.value().recordHash).take();
        CHECK(dn.changes.empty() && !dn.summarySupported && dn.unsupportedFindings == 2);
        for (const auto& k : dn.summaryChecks) CHECK(!k.supported);
        CHECK(has(dn.text(), "(The summary is not supported by the changed notes: no note changed in this result.)"));
    }

    // Planted faults.
    int caught = 0;
    {
        auto blind = d.summaryChecks;  // track-blind: a Drums finding counted by any changed note in its bar
        blind[3].supported = true;
        blind[3].reason.clear();
        const std::string v = judge(fs, blind, cells);
        std::printf("planted track-blind check -> %s\n", v.c_str());
        if (!v.empty()) ++caught;
    }
    {
        ProposalDetail reverted = d;  // MG-455 behaviour: no checks at all
        reverted.summaryChecks.clear();
        reverted.unsupportedFindings = 0;
        const std::string v = judge(fs, reverted.summaryChecks, cells);
        const bool unmarked = !has(reverted.text(), "not supported by the changed notes");
        std::printf("planted MG-455 reverted (no checks) -> %s%s\n", v.c_str(), unmarked ? "; text unmarked" : "");
        if (!v.empty() && unmarked) ++caught;
    }
    CHECK(caught == 2);

    std::printf("summary checks: 4 of 6 findings supported, 2 marked with reasons; reading wrote nothing; planted faults caught 2 of 2\n");
    std::printf("summary_support_check: OK\n");
    return 0;
}

MG_TEST_MAIN(summary_support_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
