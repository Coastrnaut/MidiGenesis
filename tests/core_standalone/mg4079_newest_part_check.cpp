// MG-4079: the part of the selection that the person chose last decides what an AI action works on. Qt-free, nothing is sent.
//   part     which part is newest after each step; a part that is only derived again never is
//   target   bars, tracks, menu order, toolbar, stored request; a locked choice is not replaced by another target
//   inspect  the inspector describes the newest part
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/shell/inspector.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/timeline/selection_carry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;
using tl::SelectionCause;
using tl::SelectionPart;

namespace {

constexpr Tick kBar = 1920;

// 24 bars of 4/4. Bass plays in every bar, Keys in bars 5-8 only, Lead never.
Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.7, 0.6, false}, {"outro", "outro", 8, 16, 0.4, 0.4, false}};
    const auto track = [&](const char* name, TrackRole role, int firstBar, int endBar, int pitch) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        for (int bar = firstBar; bar < endBar; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * kBar;
            n.duration = kBar / 2;
            n.pitch = pitch;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    };
    track("Bass", TrackRole::Bass, 0, 24, 40);
    track("Keys", TrackRole::Piano, 4, 8, 64);
    track("Lead", TrackRole::Lead, 0, 0, 72);
    return c;
}

tl::RangeScope bars(const Composition& c, int first, int last, std::vector<StableId> tracks = {}) {  // 1-based, inclusive
    const auto timeline = tl::Timeline::build(c);
    return tl::selectBars(timeline.value(), c, first - 1, last, std::move(tracks)).value();
}

int part() {
    const Composition c = song();
    const StableId x = c.tracks[0].notes[19].id;  // bar 20
    const tl::RangeScope range = bars(c, 4, 6);
    tl::RangeScope again = range;
    again.fingerprint = "after an edit";
    int calls = 0;
    tl::SharedSelection s;
    s.subscribe([&](const tl::SharedSelection&) { ++calls; });
    CHECK(s.newest() == SelectionPart::None && s.gesture() == 0);

    CHECK(s.setNotes({x}) && s.newest() == SelectionPart::Notes && s.gesture() == 1);
    CHECK(s.setRange(range) && s.newest() == SelectionPart::Range && s.gesture() == 2);
    CHECK(s.notes() == std::vector<StableId>{x});  // the notes are not written

    // The same note, then the same bars: a choice, although nothing else changes. One notification each.
    calls = 0;
    CHECK(s.setNotes({x}) && s.newest() == SelectionPart::Notes && calls == 1);
    CHECK(!s.setNotes({x}) && calls == 1);
    CHECK(s.setRange(range) && s.newest() == SelectionPart::Range && calls == 2);
    CHECK(!s.setRange(range) && calls == 2);

    // Derived again after an edit of the note: no choice.
    CHECK(s.setNotes({x}));
    const std::uint64_t before = s.gesture();
    CHECK(s.setRange(again, SelectionCause::Derived) && s.newest() == SelectionPart::Notes && s.gesture() == before);
    CHECK(s.setRange(range) && s.newest() == SelectionPart::Range);
    CHECK(s.setNotes({x, x + 1}, SelectionCause::Derived) && s.newest() == SelectionPart::Range);

    // An empty part is never newest.
    CHECK(s.clearRange() && s.newest() == SelectionPart::Notes);
    CHECK(s.clearNotes() && s.newest() == SelectionPart::None);
    CHECK(s.setRange(range) && s.setNotes({x}) && s.clearNotes() && s.newest() == SelectionPart::Range);

    // Another branch: both parts are carried over, and the newest one stays that.
    for (const bool notesLast : {false, true}) {
        tl::SharedSelection t;
        if (notesLast) CHECK(t.setRange(range) && t.setNotes({x}));
        else CHECK(t.setNotes({x}) && t.setRange(range));
        Composition other = c;
        other.tracks[0].notes[4].pitch += 2;
        tl::applyCarried(t, tl::carrySelection(tl::selectionStateOf(t), other));
        CHECK(t.newest() == (notesLast ? SelectionPart::Notes : SelectionPart::Range));
    }
    return 0;
}

int target() {
    Composition c = song();
    const StableId bass = c.tracks[0].id, keys = c.tracks[1].id;
    const StableId x = c.tracks[0].notes[19].id;
    tl::SharedSelection s;
    CHECK(s.selectTrack(bass) && s.setNotes({x}) && s.setRange(bars(c, 4, 6)));
    EditorContext ctx = editorContextFromSelection(s, ContextSurface::Timeline);
    auto offers = contextTargets(c, ctx);
    CHECK(offers.size() == 3 && offers[0].kind == ContextTargetKind::Section && offers[1].kind == ContextTargetKind::Selection);
    CHECK(offers[0].chosen && offers[0].bars == "bars 4-6" && !offers[1].chosen && offers[1].bars == "bar 20");
    CHECK(toolbarTarget(offers) == ContextTargetKind::Section);
    auto t = resolveContextTarget(c, ctx, ContextTargetKind::Section);
    CHECK(t.ok() && t.value().fromBar == 4 && t.value().toBar == 6);
    CHECK((t.value().tracks == std::vector<std::string>{"Bass", "Keys"}));  // not the Bass lane only, and not the empty Lead

    // The stored request names the range's tracks and has no new key.
    const auto request = contextActionRequest(ctx, ContextActionKind::Regenerate, ContextTargetKind::Section, 7);
    CHECK(request.context.tracks == bars(c, 4, 6).tracks);
    const Json stored = contextRequestToJson(request);
    CHECK(stored["context"].asObject().size() == 6);
    CHECK(stored.dump().find("newest") == std::string::npos && stored.dump().find("rangeTracks") == std::string::npos);

    // A range of its own tracks, and one in which nothing plays.
    CHECK(s.setRange(bars(c, 5, 8, {keys})));
    t = resolveContextTarget(c, editorContextFromSelection(s, ContextSurface::Timeline), ContextTargetKind::Section);
    CHECK(t.ok() && t.value().tracks == std::vector<std::string>{"Keys"});
    CHECK(s.setRange(bars(c, 1, 2, {keys, c.tracks[2].id})));
    t = resolveContextTarget(c, editorContextFromSelection(s, ContextSurface::Timeline), ContextTargetKind::Section);
    CHECK((t.ok() && t.value().tracks == std::vector<std::string>{"Keys", "Lead"}));

    // The notes chosen last: they are the target, and the section works as before, on the selected lanes.
    CHECK(s.setRange(bars(c, 4, 6)) && s.setNotes({x}));
    ctx = editorContextFromSelection(s, ContextSurface::Timeline);
    offers = contextTargets(c, ctx);
    CHECK(offers[0].kind == ContextTargetKind::Selection && toolbarTarget(offers) == ContextTargetKind::Selection);
    t = resolveContextTarget(c, ctx, ContextTargetKind::Section);
    CHECK(t.ok() && t.value().tracks == std::vector<std::string>{"Bass"});

    // Every playing track of the bars is locked, the old note isn't: the toolbar takes nothing.
    Composition locked = c;
    locked.tracks[1].locked = true;
    CHECK(s.setRange(bars(locked, 5, 8, {keys})));
    offers = contextTargets(locked, editorContextFromSelection(s, ContextSurface::Timeline));
    CHECK(!offers[0].available && offers[0].code == "ctx.locked" && offers[1].available);
    CHECK(offers[0].reason.find("Keys") != std::string::npos);
    CHECK(!toolbarTarget(offers).has_value());
    // The notes that were newest are deleted from the song: the next target, as before.
    tl::SharedSelection gone;
    CHECK(gone.selectTrack(bass) && gone.setNotes({999999}));
    CHECK(toolbarTarget(contextTargets(c, editorContextFromSelection(gone, ContextSurface::Timeline))) == ContextTargetKind::Track);
    return 0;
}

int inspect() {
    const Composition c = song();
    shell::InspectorSelection sel;
    sel.notes = {c.tracks[0].notes[19].id};
    sel.range = bars(c, 5, 8);
    CHECK(shell::inspect(c, sel).title == "1 note in 1 track");
    sel.barsFirst = true;
    const shell::Inspection in = shell::inspect(c, sel);
    CHECK(in.title == "Bars 5-8" && in.notes.empty() && !in.canEditNotes);
    std::string tracks;
    for (const auto& r : in.rows)
        if (r.id == "tracks") tracks = r.value;
    std::printf("tracks: %s\n", tracks.c_str());
    CHECK(tracks == "3 (notes in Bass, Keys)");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4079_newest_part_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    const int rc = mode == "part" ? part() : mode == "target" ? target() : mode == "inspect" ? inspect() : 2;
    if (rc == 0) std::printf("mg4079_newest_part_check %s: OK\n", mode.c_str());
    return rc;
}
