// Qt-free auxiliary window check (MG-405): links only mg_core; runs in every preset.
// - registry: lowest free slot, at most kMaxAuxPerKind windows per kind, shell.aux.limit, shell.aux.unknown, slot reuse;
// - ids, labels, action ids and placement keys unique per kind/slot;
// - placement table (10 monitor layouts): kept on screen, kept on a second monitor, moved off a removed monitor onto
//   the primary, onto the most-overlapped monitor, shrunk to fit a smaller screen, clamped never below the minimum,
//   title strip under the screen edge moved back, empty screen list.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/aux_windows.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

static_assert(kMaxAuxPerKind == 2);
static_assert(kAuxKinds.size() == 2);

namespace {
bool inside(const AuxRect& r, const AuxRect& s) { return r.x >= s.x && r.y >= s.y && r.x + r.w <= s.x + s.w && r.y + r.h <= s.y + s.h; }
}  // namespace

MG_TEST_MAIN(shell_aux_windows_check) {
    // ---- registry ----
    AuxRegistry reg;
    for (AuxKind k : kAuxKinds) {
        CHECK(reg.open(k).value() == 0);
        CHECK(reg.open(k).value() == 1);
        const auto third = reg.open(k);
        CHECK(!third.ok() && third.error().code == "shell.aux.limit");
        CHECK(reg.count(k) == 2);
    }
    CHECK(reg.total() == 4);
    CHECK(reg.close(AuxKind::Editor, 0).ok());
    CHECK(!reg.close(AuxKind::Editor, 0).ok());
    CHECK(reg.close(AuxKind::Editor, 0).error().code == "shell.aux.unknown");
    CHECK(!reg.close(AuxKind::Editor, 7).ok());
    CHECK(reg.openSlots(AuxKind::Editor) == std::vector<int>{1});
    CHECK(reg.open(AuxKind::Editor).value() == 0);  // the lowest free slot again
    // ---- ids ----
    std::set<std::string> names;
    for (AuxKind k : kAuxKinds) {
        CHECK(names.insert(std::string(auxKindId(k))).second);
        CHECK(names.insert(std::string(auxActionId(k))).second);
        CHECK(!auxKindLabel(k).empty());
        for (int s = 0; s < kMaxAuxPerKind; ++s) {
            const auto key = auxGeometryKey(k, s);
            CHECK(key.rfind("shell/aux/", 0) == 0);
            CHECK(names.insert(key).second);
        }
    }
    CHECK(auxActionId(AuxKind::Editor) == "actionOpenEditorWindow");
    // ---- placement ----
    const AuxRect primary{0, 0, 1920, 1040}, second{1920, 0, 2560, 1400}, small{0, 0, 800, 560};
    int rows = 0;
    // 1 kept on the primary
    CHECK(placeOnScreens({100, 100, 900, 520}, {primary}).value() == (AuxRect{100, 100, 900, 520}));
    ++rows;
    // 2 kept on the second monitor
    CHECK(placeOnScreens({2200, 300, 900, 520}, {primary, second}).value() == (AuxRect{2200, 300, 900, 520}));
    ++rows;
    // 3 second monitor removed: moved onto the primary, size kept, inside it
    {
        const auto r = placeOnScreens({2200, 300, 900, 520}, {primary}).value();
        CHECK(inside(r, primary) && r.w == 900 && r.h == 520);
        ++rows;
    }
    // 4 straddling: the most-overlapped monitor wins
    {
        const auto r = placeOnScreens({1800, -100, 900, 520}, {primary, second}).value();  // title strip above both
        CHECK(inside(r, second) || inside(r, primary));
        CHECK(inside(r, second));  // 780 px wide on the second vs 120 on the primary
        ++rows;
    }
    // 5 too big for a small screen: shrunk to fit
    {
        const auto r = placeOnScreens({5000, 5000, 1600, 1200}, {small}).value();
        CHECK(inside(r, small) && r.w == 800 && r.h == 560);
        ++rows;
    }
    // 6 saved below the minimum size: grown to the minimum where the screen allows
    {
        const auto r = placeOnScreens({100, 100, 100, 80}, {primary}).value();
        CHECK(r.w >= 480 && r.h >= 320 && inside(r, primary));
        ++rows;
    }
    // 7 title strip left of every screen (only 40 px visible): moved back
    {
        const auto r = placeOnScreens({-860, 100, 900, 520}, {primary}).value();
        CHECK(inside(r, primary));
        ++rows;
    }
    // 8 title strip under the task bar region (below the available area): moved back
    {
        const auto r = placeOnScreens({100, 1030, 900, 520}, {primary}).value();
        CHECK(inside(r, primary));
        ++rows;
    }
    // 9 monitor to the left with negative coordinates is honoured
    {
        const AuxRect left{-1600, 0, 1600, 900};
        CHECK(placeOnScreens({-1500, 50, 900, 520}, {primary, left}).value() == (AuxRect{-1500, 50, 900, 520}));
        ++rows;
    }
    // 10 no screens
    CHECK(!placeOnScreens({0, 0, 900, 520}, {}).has_value());
    ++rows;
    std::printf("shell_aux_windows_check: OK (%d placement rows, %d slots per kind)\n", rows, kMaxAuxPerKind);
    return 0;
}
