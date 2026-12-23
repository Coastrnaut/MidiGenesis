// Qt-free MG-2211 view history check: back and forward over visited places, a new place drops the later ones, a repeated
// place adds nothing, at most 50 places, return to the chosen place after the view drifted, settle and clear.
#include "mg_test_main.h"
#include <cstdio>
#include <vector>

#include "midigenesis/shell/view_history.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

MG_TEST_MAIN(view_history_check) {
    auto place = [](int k) { return ViewPlace{static_cast<mg::StableId>(k + 1), 1, 4 + k, 8, 100 * k, 10 * k}; };
    ViewHistory h;
    CHECK(!h.back(place(0)) && !h.forward());
    h.visit(place(0));
    h.visit(place(0));
    CHECK(h.size() == 1 && !h.back(place(0)) && !h.forward());
    h.visit(place(1));
    h.visit(place(2));
    CHECK(h.back(place(2)) == place(1) && h.back(place(1)) == place(0) && !h.back(place(0)));
    CHECK(h.forward() == place(1) && h.forward() == place(2) && !h.forward());
    // playback scrolled away: back returns to the chosen place first, then goes on
    CHECK(h.back(place(9)) == place(2) && h.back(place(2)) == place(1));
    // a new place after going back drops the later ones
    h.visit(place(3));
    CHECK(!h.forward() && h.size() == 3 && h.back(place(3)) == place(1));
    // the screen shows the place a little differently (clamped): that is the current place now
    ViewPlace clamped = place(1);
    clamped.scrollX = 90;
    h.settle(clamped);
    CHECK(h.back(clamped) == place(0) && h.forward() == clamped);
    const int last = 9 + 2 * static_cast<int>(kViewHistoryMax);
    for (int k = 10; k <= last; ++k) h.visit(place(k));
    CHECK(h.size() == kViewHistoryMax);
    int k = last;
    while (auto p = h.back(place(k))) CHECK(*p == place(--k));
    CHECK(last - k == static_cast<int>(kViewHistoryMax) - 1);  // the oldest places were dropped
    h.clear();
    CHECK(h.size() == 0 && !h.back(place(0)) && !h.forward());
    // MG-4127: the notes selected when a finding was opened travel with the place, and are not part of its identity
    ViewPlace opened = place(1);
    opened.keptNotes = {7, 8};
    CHECK(opened == place(1));
    h.visit(place(1));
    h.visit(opened);  // the person had rested here: the same place takes the notes
    CHECK(h.size() == 1);
    h.visit(place(2));  // the finding's place
    auto backTo = h.back(place(2));
    CHECK(backTo && *backTo == place(1) && backTo->keptNotes == std::vector<mg::StableId>({7, 8}));
    ViewPlace shown = place(1);
    shown.scrollX = 95;  // clamped by the screen
    h.settle(shown);
    auto again = h.forward();
    CHECK(again && *again == place(2) && again->keptNotes.empty());  // rested places remember no notes
    backTo = h.back(place(2));
    CHECK(backTo && backTo->scrollX == 95 && backTo->keptNotes == std::vector<mg::StableId>({7, 8}));  // settle kept them
    h.visit(place(3));  // a place visited without notes leaves the earlier notes alone
    CHECK(h.back(place(3)) == shown && h.forward() == place(3));
    // MG-4127 (reader W): a finding opened again from the same place with nothing selected: no notes come back there
    h.clear();
    h.visit(opened, true);  // two notes selected, a finding opened
    h.visit(place(2));
    backTo = h.back(place(2));
    CHECK(backTo && backTo->keptNotes == std::vector<mg::StableId>({7, 8}));
    h.visit(place(1), true);  // back at place 1, the notes deselected, the finding opened again
    h.visit(place(2));
    backTo = h.back(place(2));
    CHECK(backTo && *backTo == place(1) && backTo->keptNotes.empty());
    // MG-4127 edge case 3: the place shown now names the notes a step to it brought back
    h.clear();
    CHECK(h.keptHere().empty());
    h.visit(opened, true);
    CHECK(h.keptHere() == std::vector<mg::StableId>({7, 8}));
    h.visit(place(2));
    CHECK(h.keptHere().empty());
    (void)h.back(place(2));
    CHECK(h.keptHere() == std::vector<mg::StableId>({7, 8}));
    std::printf("view_history_check: OK\n");
    return 0;
}
