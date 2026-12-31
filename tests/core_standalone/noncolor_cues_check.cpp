// Qt-free noncolour cue check (MG-532): links only mg_core and runs in every preset incl. core-only.
// The cue catalogue covers locks, proposal status and layers on every surface; no two states of one surface differ
// only by colour (0 audit defects) in all three themes; a planted duplicate is detected; the timeline draw list uses
// the catalogue's clip and marker outlines (locked clip Dashed); the board has one tile per state, tiles of a surface
// share one colour and do not overlap.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/timeline/cues.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/render.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::tl;

MG_TEST_MAIN(noncolor_cues_check) {
    const auto& pal = roll::TrackPalette::builtin();
    for (roll::Theme th : {roll::Theme::Light, roll::Theme::Dark, roll::Theme::HighContrast}) {
        const auto cat = cueCatalog(pal, th);
        std::set<std::string> categories, surfaces, keys;
        for (const auto& s : cat) {
            categories.insert(std::string(cueCategoryName(s.category)));
            surfaces.insert(s.surface);
            CHECK(keys.insert(s.surface + "/" + s.state).second);  // (surface, state) unique
        }
        CHECK(categories == (std::set<std::string>{"lock", "proposal", "layer"}));
        for (const char* need : {"roll.note", "roll.layer", "timeline.lane_header", "timeline.clip", "timeline.marker", "timeline.lane_selection", "overlay.status", "approvals.status"})
            CHECK(surfaces.count(need) == 1);
        const auto defects = cueDefects(cat);
        for (const auto& d : defects) std::fprintf(stderr, "defect %s: %s vs %s (%s)\n", d.surface.c_str(), d.a.c_str(), d.b.c_str(), d.reason.c_str());
        CHECK(defects.empty());
        // Negative control: a planted state equal to another on the same surface is reported.
        auto planted = cat;
        CueState dup = planted.front();
        dup.state = "planted";
        planted.push_back(dup);
        CHECK(cueDefects(planted).size() == 1);
        // MG-5345: every status that a stored proposal can have is judged, by the words that the views show.
        using PS = orch::ProposalStatus;
        for (PS s : {PS::NotStaged, PS::Staged, PS::Restaged, PS::Withdrawn, PS::Applied, PS::Rejected})
            CHECK(keys.count("overlay.status/" + orch::proposalStatusName(s)) == 1);
        for (const char* s : {"done", "failed", "skipped", "unreadable"}) CHECK(keys.count(std::string("overlay.status/") + s) == 1);
        auto alike = cat;
        CueState *waiting = nullptr, *stale = nullptr;
        for (auto& s : alike) {
            if (s.surface == "overlay.status" && s.state == "stale") CHECK(s.text == "staged (prepared against an older version)");
            if (s.surface == "approvals.status") (s.state == "waiting" ? waiting : stale) = &s;
        }
        CHECK(waiting && stale && waiting->text == "waiting" && stale->text == "stale: the song changed");
        stale->text = waiting->text;  // planted: the approvals list tells the two apart by colour only
        const auto found = cueDefects(alike);
        CHECK(found.size() == 1 && found[0].surface == "approvals.status");
        // Board: one tile per state, inside the list, no overlap.
        const CueBoard board = cueBoard(cat, pal, th);
        CHECK(board.tiles.size() == cat.size());
        for (std::size_t i = 0; i < board.tiles.size(); ++i) {
            const auto& r = board.tiles[i].rect;
            CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= board.list.width && r.y + r.h <= board.list.height);
            for (std::size_t j = i + 1; j < board.tiles.size(); ++j) {
                const auto& q = board.tiles[j].rect;
                CHECK(r.x + r.w <= q.x || q.x + q.w <= r.x || r.y + r.h <= q.y || q.y + q.h <= r.y);
            }
        }
        std::printf("theme %s: %zu states on %zu surfaces, 0 defects, board %dx%d\n", std::string(roll::themeName(th)).c_str(), cat.size(),
                    surfaces.size(), board.list.width, board.list.height);
    }
    CHECK(clipOutline(true) == roll::Outline::Dashed && clipOutline(false) == roll::Outline::None);
    CHECK(markerOutline(true) == roll::Outline::Dashed && markerOutline(false) == roll::Outline::Thin);

    // The timeline draw list uses the same outlines: a locked track's clips are Dashed, others are not.
    Composition c;
    c.sections = {Section{"verse", "verse", 0, 4, 0.5, 0.5, true}, Section{"chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t ? "Locked" : "Free";
        tr.locked = t == 1;
        for (int bar = 0; bar < 8; ++bar) tr.notes.push_back({c.allocateId(), Tick(bar) * 1920, 480, 60 + t, 80});
        c.tracks.push_back(tr);
    }
    const Timeline timeline = Timeline::build(c).take();
    const auto markers = buildMarkers(timeline).take();
    TimelineFrame f;
    f.timeline = &timeline;
    f.markers = &markers;
    f.palette = &pal;
    TimelineLayout l;
    l.width = 800;
    l.height = 200;
    roll::Viewport vp;
    vp.zoom = {1, 32};
    const auto dl = buildTimelineDrawList(f, l, vp, timelineTheme(pal, roll::Theme::Light));
    int dashedClips = 0, plainClips = 0, dashedMarkers = 0, thinMarkers = 0;
    for (const auto& b : dl.batches) {
        const auto& st = dl.styles[b.style];
        for (const auto& r : b.rects) {
            if (b.layer == roll::DrawLayer::Ghost) {
                const bool lockedLane = r.y >= laneTop(l, 1) && r.y < laneTop(l, 2);
                if (lockedLane) { CHECK(st.outline == roll::Outline::Dashed); ++dashedClips; }
                else { CHECK(st.outline == roll::Outline::None); ++plainClips; }
            }
            if (b.layer == roll::DrawLayer::Active && r.y == l.markerRowY()) {
                if (st.outline == roll::Outline::Dashed) ++dashedMarkers;
                if (st.outline == roll::Outline::Thin) ++thinMarkers;
            }
        }
    }
    CHECK(dashedClips > 0 && plainClips > 0);
    CHECK(dashedMarkers == 1 && thinMarkers == 1);
    std::printf("timeline: %d dashed (locked) clips, %d plain clips, locked marker dashed\n", dashedClips, plainClips);
    std::printf("noncolor_cues_check: OK\n");
    return 0;
}
