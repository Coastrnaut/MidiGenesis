// Qt-free undo check of the section operations (MG-1160): links only mg_core.
// Delete, duplicate and move are each one version in the workspace; undo gives back the exact content hash of the version
// before and redo the one after, one by one and as a chain of three. Refused operations (locked track, locked section,
// only section, song changed since the preview, version moved on) write nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using arrange::SectionEditRequest;
using arrange::SectionOp;
constexpr Tick kBar = 1920;

struct Head {
    std::string score, envelope;
    std::size_t versions = 0, undoDepth = 0;
    bool operator==(const Head&) const = default;
};

Head headOf(ws::WorkspaceService& s) {
    const auto h = s.snapshot("main").take();
    Head r;
    r.score = h.revision.scoreHash;
    r.envelope = h.revision.envelopeHash;
    r.versions = s.history("main", 1000).take().size();
    r.undoDepth = s.undoState("main").take().undoDepth;
    return r;
}
bool sameContent(const Head& a, const Head& b) { return a.score == b.score && a.envelope == b.envelope; }

// Intro, verse, chorus, bridge of two bars each, with notes, chords, pedal, bend, pressure, tempo and key changes.
Composition song() {
    Composition c;
    c.title = "section undo";
    const char* labels[] = {"intro", "verse", "chorus", "bridge"};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = labels[i];
        s.type = labels[i];
        s.startBar = 2 * i;
        s.bars = 2;
        c.sections.push_back(s);
        ChordEvent ch;
        ch.start = 2 * i * kBar;
        ch.duration = 2 * kBar;
        ch.symbol = "C";
        ch.roman = "I";
        ch.root = 0;
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    c.timeMap.setTempo(3 * kBar, 96.0);
    c.keyChanges.push_back({3, {7, "major"}});
    for (int t = 0; t < 2; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = t ? "Bass" : "Lead";
        track.role = t ? TrackRole::Bass : TrackRole::Lead;
        track.channel = t;
        for (int b = 0; b < 8; ++b) track.notes.push_back({c.allocateId(), b * kBar + 120, 960, (t ? 36 : 64) + b, 90});
        track.controls.push_back({2 * kBar, ControlType::ControlChange, 64, 127});
        track.controls.push_back({3 * kBar, ControlType::PitchBend, 0, 300});
        track.controls.push_back({4 * kBar, ControlType::ControlChange, 64, 0});
        track.controls.push_back({5 * kBar, ControlType::ChannelPressure, 0, 50});
        c.tracks.push_back(track);
    }
    return c;
}

// Preview and commit as the window does it: the person's edit of the version they see.
Result<ws::CommitResult> run(ws::DocumentBridge& person, const SectionEditRequest& r) {
    Composition edited = person.score();
    const std::string fingerprint = tl::songFingerprint(edited);
    const std::string label = arrange::sectionEditLabel(edited, r);
    if (auto st = arrange::commitSectionEdit(edited, r, fingerprint); !st.ok()) return st.error();
    return person.edit(std::move(edited), label);
}

int undoAndRedo() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Sections");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "song").ok());
    const Head start = headOf(s);
    const SectionEditRequest ops[] = {{SectionOp::Delete, 1, 0}, {SectionOp::Duplicate, 1, 0}, {SectionOp::Move, 3, 1}};
    for (const auto& op : ops) {
        const Head a = headOf(s);
        auto done = run(person, op);
        if (!done) std::fprintf(stderr, "%s: %s\n", done.error().code.c_str(), done.error().message.c_str());
        CHECK(done.ok());
        const Head b = headOf(s);
        CHECK(!sameContent(a, b) && b.versions == a.versions + 1 && b.undoDepth == a.undoDepth + 1);
        CHECK(person.undo().ok());
        CHECK(sameContent(headOf(s), a));
        CHECK(toJson(person.score()).dump() == toJson(s.snapshot("main").take().envelope.score).dump());
        CHECK(person.redo().ok());
        CHECK(sameContent(headOf(s), b));
        CHECK(person.undo().ok());
    }
    CHECK(sameContent(headOf(s), start));

    // Duplicate, move, delete in a row; three undos and three redos meet the same versions.
    const SectionEditRequest chain[] = {{SectionOp::Duplicate, 1, 0}, {SectionOp::Move, 4, 1}, {SectionOp::Delete, 2, 0}};
    std::vector<Head> seen;
    seen.push_back(start);
    for (const auto& op : chain) {
        CHECK(run(person, op).ok());
        seen.push_back(headOf(s));
    }
    for (std::size_t i = 3; i-- > 0;) {
        CHECK(person.undo().ok());
        CHECK(sameContent(headOf(s), seen[i]));
    }
    for (std::size_t i = 1; i <= 3; ++i) {
        CHECK(person.redo().ok());
        CHECK(sameContent(headOf(s), seen[i]));
    }
    // After a reopen the last step can still be undone.
    auto reopened = ws::WorkspaceService::open(store);
    CHECK(reopened.ok());
    auto again = ws::DocumentBridge::attach(reopened.value()).take();
    CHECK(again.undo().ok());
    CHECK(sameContent(headOf(reopened.value()), seen[2]));
    return 0;
}

int refusals() {
    struct Case {
        const char* code;
        void (*change)(Composition&);
    };
    const Case cases[] = {
        {"section.locked", [](Composition& c) { c.tracks[1].locked = true; }},
        {"section.locked", [](Composition& c) { c.sections[2].locked = true; }},
        {"section.last_section", [](Composition& c) { c.sections.erase(c.sections.begin() + 1, c.sections.end()); }},
    };
    for (const auto& k : cases) {
        ws::MemoryWorkspaceStore store;
        auto created = ws::WorkspaceService::create(store, "Refused");
        CHECK(created.ok());
        auto& s = created.value();
        auto person = ws::DocumentBridge::attach(s).take();
        Composition c = song();
        k.change(c);
        const bool several = c.sections.size() > 1;
        CHECK(person.edit(std::move(c), "song").ok());
        const Head a = headOf(s);
        std::vector<SectionEditRequest> ops;
        ops.push_back({SectionOp::Delete, several ? std::size_t{1} : std::size_t{0}, 0});
        if (several) {
            ops.push_back({SectionOp::Duplicate, 1, 0});
            ops.push_back({SectionOp::Move, 3, 1});
        }
        for (const auto& op : ops) {
            const auto r = run(person, op);
            CHECK(!r.ok());
            if (r.error().code != k.code) std::fprintf(stderr, "%s instead of %s\n", r.error().code.c_str(), k.code);
            CHECK(r.error().code == k.code);
            CHECK(headOf(s) == a);
        }
    }

    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Stale");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "song").ok());
    auto other = ws::DocumentBridge::attach(s).take();
    const SectionEditRequest del{SectionOp::Delete, 1, 0};
    const std::string previewed = tl::songFingerprint(person.score());
    Composition changed = person.score();
    changed.tracks[0].notes[0].velocity = 40;
    CHECK(other.edit(changed, "softer").ok());
    const Head a = headOf(s);
    // The preview was made for the older song.
    const auto st = arrange::commitSectionEdit(changed, del, previewed);
    CHECK(!st.ok() && st.error().code == "section.stale_preview");
    // The version moved on since this person read it.
    const auto r = run(person, del);
    CHECK(!r.ok());
    if (r.error().code != "ws.service.stale") std::fprintf(stderr, "code %s\n", r.error().code.c_str());
    CHECK(r.error().code == "ws.service.stale");
    CHECK(headOf(s) == a);
    return 0;
}

}  // namespace

MG_TEST_MAIN(section_ops_undo_check) {
    CHECK(undoAndRedo() == 0);
    CHECK(refusals() == 0);
    std::printf("section_ops_undo_check: OK\n");
    return 0;
}
