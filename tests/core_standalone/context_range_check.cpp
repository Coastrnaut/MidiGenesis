// MG-1584 backlog.cap_0211.ac01_selected_range_carried_into_request: a bar range selected in the roll is carried into a
// contextual change request (MG-594) as the same musical range, also across a meter change, and the preview confirms it
// with one line naming the bars and the meter of each part. Song: 4/4 bars 1-4, 3/4 from bar 5 (480 ppq). Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

Composition song() {
    Composition c;
    c.title = "meter change";
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setMeter(4, 3, 4);
    Section a;
    a.label = "a";
    a.type = "verse";
    a.startBar = 0;
    a.bars = 4;
    Section b = a;
    b.label = "b";
    b.startBar = 4;
    b.bars = 4;
    c.sections = {a, b};
    Track tr;
    tr.id = c.allocateId();
    tr.name = "Keys";
    tr.role = TrackRole::Piano;
    for (int bar = 0; bar < 8; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(bar);
        n.duration = 240;
        n.pitch = 60 + bar;
        tr.notes.push_back(n);
    }
    c.tracks.push_back(tr);
    return c;
}

}  // namespace

MG_TEST_MAIN(context_range_check) {
    const Composition s = song();
    CHECK(s.timeMap.barToTick(4) == 4 * 1920 && s.timeMap.barToTick(6) == 4 * 1920 + 2 * 1440);
    auto built = tl::Timeline::build(s);
    CHECK(built.ok());

    // Bars 4-6 (0-based 3..5) across the change from 4/4 to 3/4 at bar 5.
    auto scope = tl::selectBars(built.value(), s, 3, 6);
    CHECK(scope.ok());
    tl::SharedSelection sel;
    CHECK(sel.setRange(scope.value()));
    const EditorContext ctx = editorContextFromSelection(sel, ContextSurface::LayeredRoll);
    CHECK(ctx.fromBar == 4 && ctx.toBar == 6 && !ctx.widened);
    auto target = resolveContextTarget(s, ctx, ContextTargetKind::Section);
    CHECK(target.ok());
    CHECK(target.value().fromBar == 4 && target.value().toBar == 6);
    const auto [from, to] = contextRangeTicks(s, target.value());
    CHECK(from == scope.value().begin && to == scope.value().end);  // SC-001: 2 of 2 ticks equal
    CHECK(from == 3 * 1920 && to == 4 * 1920 + 2 * 1440);
    const std::string line = contextRangeText(s, target.value(), ctx.widened);
    std::printf("%s\n", line.c_str());
    CHECK(line == "bars 4-6 (bar 4 in 4/4, bars 5-6 in 3/4), from bar 4 beat 1 to the end of bar 6");  // SC-002

    // The preview prints the line under its first line.
    ContextActionPreview p;
    p.target = target.value();
    p.rangeText = line;
    const std::string text = p.text();
    CHECK(text.find("\nRange: " + line + "\n") != std::string::npos);

    // SC-003: one meter; a mid-bar selection is widened to whole bars.
    auto one = tl::selectBars(built.value(), s, 5, 7);
    CHECK(one.ok());
    tl::SharedSelection sel1;
    CHECK(sel1.setRange(one.value()));
    const EditorContext c1 = editorContextFromSelection(sel1, ContextSurface::Timeline);
    auto t1 = resolveContextTarget(s, c1, ContextTargetKind::Section);
    CHECK(t1.ok() && contextRangeText(s, t1.value()) == "bars 6-7 in 3/4, from bar 6 beat 1 to the end of bar 7");
    auto mid = tl::selectTicks(built.value(), s, 3 * 1920 + 240, 4 * 1920 + 10);
    CHECK(mid.ok());
    tl::SharedSelection sel2;
    CHECK(sel2.setRange(mid.value()));
    const EditorContext c2 = editorContextFromSelection(sel2, ContextSurface::LayeredRoll);
    CHECK(c2.widened && c2.fromBar == 4 && c2.toBar == 5);
    auto t2 = resolveContextTarget(s, c2, ContextTargetKind::Section);
    CHECK(t2.ok());
    const std::string l2 = contextRangeText(s, t2.value(), c2.widened);
    std::printf("%s\n", l2.c_str());
    CHECK(l2.find("widened to whole bars") != std::string::npos && l2.find("bar 4 in 4/4, bar 5 in 3/4") != std::string::npos);
    std::printf("context_range_check: OK\n");
    return 0;
}
