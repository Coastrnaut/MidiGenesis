// MG-3485 (backlog.mg3485.ac01..ac02): the comparison of two revisions has three lists (notes, notation, expression),
// and an edit of one kind shows in its own list only. ac01: an identical pair gives three empty lists. ac02: seven planted
// edits (pitch, key, metre with ties, velocity, controller, small timing, a quarter-note move), each in its own list
// only. Qt-free (mg_core only), offline, synthetic fixture. Usage: mg3485_three_list_check ac01|ac02.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/workspace/three_list_diff.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

constexpr Tick B = 1920;  // a 4/4 bar at 480 per quarter

Composition song() {
    Composition c;
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "bass" : "keys";
        for (int bar = 0; bar < 4; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = B;  // whole bars: a 3/4 metre makes some cross a bar line
            n.pitch = 40 + 24 * t + bar;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

int ac01() {
    const Composition c = song();
    const auto d = ws::compareThreeLists(c, c);
    CHECK(d.empty() && d.notes.empty() && d.notation.empty() && d.expression.empty());
    CHECK(d.summary() == "notes 0, notation 0, expression 0");
    CHECK(ws::smallTimingTolerance(c) == 30);
    return 0;
}

enum class Want { Notes, Notation, Expression };

// The edit shows in `want` only, and that list holds exactly `fields` (in order).
bool only(const ws::ThreeListDiff& d, Want want, const std::vector<std::string>& fields) {
    const auto& mine = want == Want::Notes ? d.notes : want == Want::Notation ? d.notation : d.expression;
    const std::size_t others = d.notes.size() + d.notation.size() + d.expression.size() - mine.size();
    if (others != 0 || mine.size() != fields.size()) {
        std::fprintf(stderr, "lists: %s\n", d.summary().c_str());
        return false;
    }
    for (std::size_t i = 0; i < fields.size(); ++i)
        if (mine[i].field != fields[i]) {
            std::fprintf(stderr, "field %zu: %s\n", i, mine[i].field.c_str());
            return false;
        }
    return true;
}

int ac02() {
    const Composition base = song();
    const StableId keysTrack = base.tracks[1].id;
    const StableId firstKey = base.tracks[1].notes[0].id;
    auto edited = [&base](const std::function<void(Composition&)>& edit) {
        Composition c = base;
        edit(c);
        return ws::compareThreeLists(base, c);
    };
    // Notes: a pitch.
    const auto pitch = edited([](Composition& c) { c.tracks[1].notes[0].pitch += 2; });
    CHECK(only(pitch, Want::Notes, {"pitch"}) && pitch.notes[0].note == firstKey && pitch.notes[0].text == "64 -> 66");
    // Notes: a quarter-note move is a real move, not timing; its tie change is not listed again.
    const auto moved = edited([](Composition& c) { c.tracks[1].notes[0].start += 480; });
    CHECK(only(moved, Want::Notes, {"start"}));
    // Notation: spelling (the key).
    const auto key = edited([](Composition& c) { c.key.tonic = 3; });
    CHECK(only(key, Want::Notation, {"key"}));
    // Notation: metre 3/4 from bar 3 (index 2); the whole-bar notes of bars 3 and 4 now cross a bar line, on both tracks.
    // Song-level entries (note 0) sort first.
    const auto metre = edited([](Composition& c) { c.timeMap.setMeter(2, 3, 4); });
    CHECK(only(metre, Want::Notation, {"meters", "ties", "ties", "ties", "ties"}));
    CHECK(metre.notation[1].text == "0 -> 1");
    // Expression: a velocity.
    const auto velocity = edited([](Composition& c) { c.tracks[1].notes[1].velocity = 40; });
    CHECK(only(velocity, Want::Expression, {"velocity"}));
    // Expression: a controller on the keys track.
    const auto controller = edited([](Composition& c) {
        ControlEvent e;
        e.tick = B;
        e.a = 64;
        e.b = 127;
        c.tracks[1].controls.push_back(e);
    });
    CHECK(only(controller, Want::Expression, {"controllers"}) && controller.expression[0].track == keysTrack);
    // Expression: small timing, 10 ticks and exactly the tolerance; one tick more is a move.
    const auto nudge = edited([](Composition& c) { c.tracks[1].notes[2].start += 10; });
    CHECK(only(nudge, Want::Expression, {"timing_start"}));
    const auto edge = edited([](Composition& c) { c.tracks[1].notes[2].start += 30; });
    CHECK(only(edge, Want::Expression, {"timing_start"}));
    const auto past = edited([](Composition& c) { c.tracks[1].notes[2].start += 31; });
    CHECK(only(past, Want::Notes, {"start"}));
    // Added and removed notes are notes entries only.
    const auto removed = edited([](Composition& c) { c.tracks[0].notes.pop_back(); });
    CHECK(only(removed, Want::Notes, {"removed"}));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg3485_three_list_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = ac01();
    else if (which == "ac02") rc = ac02();
    else std::fprintf(stderr, "usage: mg3485_three_list_check ac01|ac02\n");
    if (rc == 0) std::printf("mg3485_three_list_check %s: OK\n", which.c_str());
    return rc;
}
