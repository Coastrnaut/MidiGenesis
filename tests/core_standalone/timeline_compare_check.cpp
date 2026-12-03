// Qt-free timeline comparison check (MG-445): links only mg_core and runs in every preset incl. core-only.
// Hand-computed differences between two versions (sections swapped, notes changed/added/removed, a track added and one
// removed, chord, key, tempo and metre changes), identical versions, different lengths, and the workspace path: versions
// read by branch name and by version id give the same comparison and reading writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/arrange/timeline_compare.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;

Composition base() {
    Composition c;
    const char* labels[] = {"a", "b", "c", "d"};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = labels[i];
        s.type = "verse";
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    const char* names[] = {"lead", "bass", "perc"};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.channel = t;
        const int count = t == 2 ? 2 : 16;
        for (int bar = 0; bar < count; ++bar) tr.notes.push_back({c.allocateId(), bar * B, 480, 50 + bar + 5 * t, 80});
        c.tracks.push_back(tr);
    }
    for (int i = 0; i < 4; ++i) {
        ChordEvent ch;
        ch.start = i * 4 * B;
        ch.duration = 4 * B;
        ch.symbol = "C";
        c.chords.push_back(ch);
    }
    return c;
}

const CompareCell* cellOf(const TimelineComparison& r, const std::string& track, const std::string& label) {
    for (const auto& c : r.cells)
        if (r.tracks[c.track].name == track && c.label == label) return &c;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(timeline_compare_check) {
    const Composition before = base();
    Composition after = before;
    after.sections[1].startBar = 8;  // b moves after c
    after.sections[2].startBar = 4;
    std::swap(after.sections[1], after.sections[2]);  // sections stay in start-bar order (score validation)
    for (int bar = 12; bar < 15; ++bar) after.tracks[0].notes[static_cast<std::size_t>(bar)].pitch += 1;  // 3 lead notes in d
    after.tracks[1].notes.erase(after.tracks[1].notes.begin() + 5);                                        // bass bar 6 removed
    for (int k = 0; k < 2; ++k) after.tracks[1].notes.push_back({after.allocateId(), B + 240 * (k + 1), 120, 30, 70});  // bar 2
    after.tracks[1].sortEvents();
    after.tracks.erase(after.tracks.begin() + 2);  // perc removed
    Track pad;
    pad.id = after.allocateId();
    pad.name = "pad";
    pad.notes.push_back({after.allocateId(), 0, 960, 64, 60});
    after.tracks.push_back(pad);
    after.chords[3].symbol = "Am";
    after.keyChanges.push_back(KeyChange{12, KeySignature{9, "minor"}});
    after.timeMap.setTempo(8 * B, 90);
    after.timeMap.setMeter(14, 3, 4);

    const auto r = compareTimelines(before, after, "main @ w1-2-x", "template/pop-2 @ w1-3-y");
    CHECK(!r.identical());
    // tracks: lead, bass, perc (before order), then pad (after only)
    CHECK(r.tracks.size() == 4);
    CHECK(r.tracks[0].name == "lead" && r.tracks[0].changed == 3 && r.tracks[0].added == 0 && r.tracks[0].removed == 0 && r.tracks[0].unchanged == 13);
    CHECK(r.tracks[1].name == "bass" && r.tracks[1].added == 2 && r.tracks[1].removed == 1 && r.tracks[1].changed == 0);
    CHECK(r.tracks[2].presence == TrackPresence::BeforeOnly && r.tracks[2].removed == 2);
    CHECK(r.tracks[3].presence == TrackPresence::AfterOnly && r.tracks[3].added == 1);
    // cells over the after version's sections (a 0-4, c 4-8, b 8-12, d 12-16)
    const auto* leadD = cellOf(r, "lead", "d");
    CHECK(leadD && leadD->startBar == 12 && leadD->endBar == 16 && leadD->changed == 3);
    const auto* bassA = cellOf(r, "bass", "a");
    CHECK(bassA && bassA->added == 2);
    const auto* bassC = cellOf(r, "bass", "c");  // removed note at old bar 6 lies in after-section c (bars 5-8)
    CHECK(bassC && bassC->removed == 1 && bassC->startBar == 4);
    CHECK(cellOf(r, "perc", "a") && cellOf(r, "perc", "a")->removed == 2);
    CHECK(cellOf(r, "pad", "a") && cellOf(r, "pad", "a")->added == 1);
    CHECK(cellOf(r, "lead", "a") == nullptr);
    // sections
    bool movedB = false, movedC = false;
    for (const auto& s : r.sections) {
        movedB = movedB || (s.label == "b" && s.what == "moved bars 5-8 -> bars 9-12");
        movedC = movedC || (s.label == "c" && s.what == "moved bars 9-12 -> bars 5-8");
    }
    CHECK(movedB && movedC);
    CHECK(r.chordsAdded == 1 && r.chordsRemoved == 1);
    CHECK(r.keyChanged && r.tempoChanged && r.meterChanged);
    const std::string t = r.text();
    CHECK(t.find("Before: main @ w1-2-x") != std::string::npos && t.find("After: template/pop-2 @ w1-3-y") != std::string::npos);
    CHECK(t.find("only before (removed)") != std::string::npos && t.find("only after (added)") != std::string::npos);
    // identical
    {
        auto same = compareTimelines(before, before);
        CHECK(same.identical() && same.cells.empty() && same.text().find("identical") != std::string::npos);
    }
    // different lengths: an extra bar beyond the after sections is a trailing range
    {
        Composition longer = before;
        longer.tracks[0].notes.push_back({longer.allocateId(), 18 * B, 480, 90, 80});
        auto lr = compareTimelines(before, longer);
        CHECK(lr.afterBars == 19 && lr.beforeBars == 16);
        const auto* tail = cellOf(lr, "lead", "bars 17-19");
        CHECK(tail && tail->added == 1);
    }

    // workspace: versions read without writing
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        auto person = ws::DocumentBridge::attach(svc).take();
        CHECK(person.edit(before, "seed").ok());
        auto head = svc.snapshot("main").take();
        auto alt = svc.createBranch("template/pop-2", ws::BranchKind::Alternative, head.revision.id.str(), ws::Actor::user()).take();
        ws::ChangeRequest req;
        req.branch = alt.name;
        req.baseToken = head.token.str();
        auto env = ws::envelopeWithScore(head.envelope, after, "alternative");
        if (!env.ok()) { std::fprintf(stderr, "%s: %s\n", env.error().code.c_str(), env.error().message.c_str()); return 1; }
        req.proposed = env.value();
        req.kind = ws::ChangeKind::ManualEdit;
        auto cm = svc.commit(req, ws::Actor::user());
        if (!cm.ok()) { std::fprintf(stderr, "%s: %s\n", cm.error().code.c_str(), cm.error().message.c_str()); return 1; }
        auto heads = [&] {
            std::vector<std::string> v;
            auto all = svc.branches().take(); for (const auto& b : all) v.push_back(b.name + "=" + (b.head ? b.head->str() : ""));
            return v;
        };
        const auto h0 = heads();
        CHECK(h0.size() == 2);
        const auto n0 = svc.history("main", 1000).value().size();
        const auto c0 = svc.latestCheckpoint("main").value();
        auto w = compareVersions(svc, "main", "template/pop-2");
        CHECK(w.ok());
        CHECK(w->tracks.size() == 4 && w->tracks[0].changed == 3);
        CHECK(w->beforeLabel.rfind("main @ w1-", 0) == 0 && w->afterLabel.rfind("template/pop-2 @ w1-", 0) == 0);
        auto byId = compareVersions(svc, head.revision.id.str(), "template/pop-2");
        CHECK(byId.ok() && byId->beforeFingerprint == w->beforeFingerprint && byId->beforeLabel.rfind("version rev_", 0) == 0);
        CHECK(!compareVersions(svc, "no-such-branch", "main").ok());
        CHECK(heads() == h0);
        CHECK(svc.history("main", 1000).value().size() == n0);
        CHECK(svc.latestCheckpoint("main").value().has_value() == c0.has_value());
    }

    std::printf("timeline_compare_check: OK\n");
    return 0;
}
