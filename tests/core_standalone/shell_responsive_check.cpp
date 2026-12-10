// Qt-free responsive layout check (MG-402): links only mg_core; runs in every preset.
// Acceptance: no inaccessible critical controls at 1280x720 (100/150/200%); this check covers the policy half:
// - constants (static_assert): 1280x720 viewport, 640x300 centre minimum;
// - fold text: fixed example, round trip of 200 random states, malformed / other-version / foreign-dock text refused;
// - planner: fixed table plus 1,000 random windows against a brute-force reference (fold bottom, right, left until
//   the centre fits; unfold only automatic folds in reverse order when they fit; musician folds never touched);
// - critical table: header controls in every workspace plus the page's own controls, no duplicates;
// - fold commands: four, unique ids and keys, none of them a reserved or existing window key.
#include "mg_test_main.h"
#include <cstdio>
#include <random>
#include <algorithm>
#include <set>
#include <string>

#include "midigenesis/shell/responsive.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

static_assert(kMinViewportWidth == 1280 && kMinViewportHeight == 720);
static_assert(kCentreMinWidth == 960 && kCentreMinHeight == 420);
static_assert(kCentreMinWidth < kMinViewportWidth && kCentreMinHeight < kMinViewportHeight);

namespace {

std::size_t ix(PanelArea a) { return static_cast<std::size_t>(a); }

// Reference: simulate one area at a time with explicit arithmetic.
bool refFits(const FitInput& in, bool l, bool r, bool b) {
    const int w = in.windowWidth - (l ? in.areas[0].extent : 0) - (r ? in.areas[1].extent : 0);
    const int h = in.windowHeight - in.chromeHeight - (b ? in.areas[2].extent : 0);
    return w >= 960 && h >= 420;
}

std::vector<PanelArea> refFold(const FitInput& in, const FoldState& s) {
    bool sh[3];
    for (int i = 0; i < 3; ++i) sh[i] = in.areas[i].visible && s.areas[i].mode == FoldMode::None;
    std::vector<PanelArea> out;
    const PanelArea order[3] = {PanelArea::Bottom, PanelArea::Right, PanelArea::Left};
    for (PanelArea a : order) {
        const int w = in.windowWidth - (sh[0] ? in.areas[0].extent : 0) - (sh[1] ? in.areas[1].extent : 0);
        const int h = in.windowHeight - in.chromeHeight - (sh[2] ? in.areas[2].extent : 0);
        const bool shortDim = a == PanelArea::Bottom ? h < 420 : w < 960;
        if (shortDim && sh[ix(a)] && !in.areas[ix(a)].pinned) {
            sh[ix(a)] = false;
            out.push_back(a);
        }
    }
    return out;
}

std::vector<PanelArea> refUnfold(const FitInput& in, const FoldState& s) {
    bool sh[3];
    for (int i = 0; i < 3; ++i) sh[i] = in.areas[i].visible && s.areas[i].mode == FoldMode::None;
    std::vector<PanelArea> out;
    const PanelArea order[3] = {PanelArea::Left, PanelArea::Right, PanelArea::Bottom};
    for (PanelArea a : order) {
        if (s.areas[ix(a)].mode != FoldMode::Automatic) continue;
        bool t[3] = {sh[0], sh[1], sh[2]};
        t[ix(a)] = true;
        if (refFits(in, t[0], t[1], t[2])) {
            sh[ix(a)] = true;
            out.push_back(a);
        }
    }
    return out;
}

std::vector<std::string> docksOf(PanelArea a) {
    std::vector<std::string> out;
    for (const auto& p : panelCatalog())
        if (p.area == a) out.emplace_back(p.dock);
    return out;
}

}  // namespace

MG_TEST_MAIN(shell_responsive_check) {
    // ---- fold text ----
    FoldState ex;
    ex.at(PanelArea::Left) = {FoldMode::User, {"dockTracks"}, {"dockTracks"}};
    ex.at(PanelArea::Bottom) = {FoldMode::Automatic, {"dockQuality"}, {"dockQuality"}};
    const std::string exText = encodeFoldState(ex);
    CHECK(exText == "v1;left=u:dockTracks/dockTracks;right=;bottom=a:dockQuality/dockQuality");
    const auto exBack = decodeFoldState(exText);
    CHECK(exBack && *exBack == ex);
    CHECK(decodeFoldState("v1;left=;right=;bottom=") && !decodeFoldState("v1;left=;right=;bottom=")->anyFolded());
    CHECK(ex.anyFolded() && ex.folded(PanelArea::Left) && !ex.folded(PanelArea::Right));
    for (const char* bad : {"", "v2;left=;right=;bottom=", "v1;left=;right=", "v1;left=;left=;bottom=",
                            "v1;left=x:dockTracks/;right=;bottom=", "v1;left=u:dockNope/;right=;bottom=",
                            "v1;left=u:dockTracks/dockChords;right=;bottom=",  // front not among the visible
                            "v1;left=u:dockTracks;right=;bottom=", "v1;left=u:dockTracks//;right=;bottom=",
                            "v1;left=u:dockTracks,dockTracks/;right=;bottom=", "v1;middle=;right=;bottom=",
                            "v1;left=u:,/;right=;bottom="})
        CHECK(!decodeFoldState(bad));
    std::mt19937 rng(402);
    for (int i = 0; i < 200; ++i) {
        FoldState s;
        for (PanelArea a : kPanelAreas) {
            const int m = static_cast<int>(rng() % 3);
            if (m == 0) continue;
            AreaFold& f = s.at(a);
            f.mode = m == 1 ? FoldMode::User : FoldMode::Automatic;
            for (const auto& d : docksOf(a))
                if (rng() % 2) f.panels.push_back(d);
            for (const auto& d : f.panels)
                if (rng() % 2) f.front.push_back(d);
        }
        const std::string t = encodeFoldState(s);
        const auto back = decodeFoldState(t);
        CHECK(back && *back == s);
        CHECK(encodeFoldState(*back) == t);
    }
    // keys: distinct per workspace x level, view preferences
    std::set<std::string> keys;
    for (Workspace w : kWorkspaces)
        for (Level l : {Level::Simple, Level::Professional}) {
            const auto k = foldSettingKey(w, l);
            CHECK(k.rfind("shell/fold/", 0) == 0);
            CHECK(keys.insert(k).second);
            CHECK(k != layoutSettingKey(w, l));
        }
    CHECK(editSplitterSettingKey(Level::Simple) == "shell/editSplitter/simple");
    CHECK(editSplitterSettingKey(Level::Professional) == "shell/editSplitter/professional");

    // ---- planner: fixed table ----
    FitInput in;
    in.windowWidth = 1600;
    in.windowHeight = 800;
    in.chromeHeight = 120;
    in.areas = {AreaExtent{true, 260, false}, AreaExtent{true, 320, false}, AreaExtent{true, 200, false}};
    FoldState none;
    CHECK(autoFoldPlan(in, none).empty());  // 1600-580=1020 >= 960, 680-200=480 >= 420
    in.windowWidth = 1280;
    in.windowHeight = 760;
    {
        const auto p = autoFoldPlan(in, none);  // width 700 -> fold right (960); the height (440) fits, bottom stays
        CHECK(p.size() == 1 && p[0] == PanelArea::Right);
    }
    in.windowWidth = 1000;
    in.windowHeight = 600;
    {
        const auto p = autoFoldPlan(in, none);  // h 280 -> bottom; w 420 -> right (680) -> left (1000)
        CHECK(p.size() == 3 && p[0] == PanelArea::Bottom && p[1] == PanelArea::Right && p[2] == PanelArea::Left);
    }
    FoldState userLeft;
    userLeft.at(PanelArea::Left).mode = FoldMode::User;
    {
        const auto p = autoFoldPlan(in, userLeft);  // left already folded by the musician: 680 -> right (1000)
        CHECK(p.size() == 2 && p[0] == PanelArea::Bottom && p[1] == PanelArea::Right);
    }
    {
        FitInput pinnedRight = in;
        pinnedRight.areas[1].pinned = true;  // the musician brought the right area back: only the others fold
        const auto p = autoFoldPlan(pinnedRight, none);
        CHECK(p.size() == 2 && p[0] == PanelArea::Bottom && p[1] == PanelArea::Left);
    }
    FoldState autoBR;
    autoBR.at(PanelArea::Bottom).mode = FoldMode::Automatic;
    autoBR.at(PanelArea::Right).mode = FoldMode::Automatic;
    autoBR.at(PanelArea::Left).mode = FoldMode::User;
    in.windowWidth = 1600;
    in.windowHeight = 900;
    {
        const auto p = autoUnfoldPlan(in, autoBR);  // right then bottom; left stays (musician)
        CHECK(p.size() == 2 && p[0] == PanelArea::Right && p[1] == PanelArea::Bottom);
    }
    in.windowWidth = 900;
    in.windowHeight = 500;
    CHECK(autoUnfoldPlan(in, autoBR).empty());
    // ---- planner: random vs reference ----
    for (int i = 0; i < 1000; ++i) {
        FitInput r;
        r.windowWidth = 600 + static_cast<int>(rng() % 1800);
        r.windowHeight = 400 + static_cast<int>(rng() % 1000);
        r.chromeHeight = 60 + static_cast<int>(rng() % 120);
        for (auto& a : r.areas) a = AreaExtent{rng() % 4 != 0, 100 + static_cast<int>(rng() % 400), rng() % 5 == 0};
        FoldState s;
        for (auto& f : s.areas) f.mode = static_cast<FoldMode>(rng() % 3);
        CHECK(autoFoldPlan(r, s) == refFold(r, s));
        CHECK(autoUnfoldPlan(r, s) == refUnfold(r, s));
        for (PanelArea a : autoFoldPlan(r, s)) CHECK(s.at(a).mode == FoldMode::None);
        for (PanelArea a : autoUnfoldPlan(r, s)) CHECK(s.at(a).mode == FoldMode::Automatic);
    }

    // ---- critical controls ----
    for (Workspace w : kWorkspaces) {
        const auto c = criticalControls(w);
        std::set<std::string_view> u(c.begin(), c.end());
        CHECK(u.size() == c.size());
        CHECK(c.size() > headerCriticalControls().size());
        for (auto h : headerCriticalControls()) CHECK(u.count(h) == 1);
    }
    {  // MG-1076: Compose also lists the Develop idea entry controls, after the header controls
        const auto c = criticalControls(Workspace::Compose);
        const auto pos = [&](std::string_view n) { return std::find(c.begin(), c.end(), n) - c.begin(); };
        const auto header = static_cast<std::ptrdiff_t>(headerCriticalControls().size());
        CHECK(pos("developImport") < static_cast<std::ptrdiff_t>(c.size()) && pos("developImport") >= header);
        CHECK(pos("developAccompany") < static_cast<std::ptrdiff_t>(c.size()) && pos("developAccompany") >= header);
        const auto s = stateCriticalControls(Workspace::Compose);
        CHECK(s.size() == 3);
        CHECK(s[0].control == "simpleExportMidi" && s[0].state == "song_created");
        CHECK(s[1].control == "developLockHook" && s[1].state == "idea_imported");
        CHECK(s[2].control == "developAccept" && s[2].state == "proposal_pending");
        for (Workspace w : kWorkspaces)
            if (w != Workspace::Compose) CHECK(stateCriticalControls(w).empty());
    }

    // ---- fold commands ----
    const auto& cmds = foldCommands();
    CHECK(cmds.size() == 4);
    std::set<std::string_view> ids, ks;
    const std::set<std::string_view> taken{"Tab", "Shift+Tab", "Esc", "F6", "Shift+F6", "F10", "Alt+F4", "Ctrl+Tab",
                                           "Ctrl+Shift+Tab", "Ctrl+N", "Ctrl+O", "Ctrl+S", "Ctrl+Q", "Ctrl+Z", "Ctrl+Y",
                                           "Ctrl+G", "Ctrl+R", "Space", ".", "Ctrl+Home", "Ctrl+Shift+Space",
                                           "Ctrl+Shift+R", "Ctrl+1", "Ctrl+2", "Ctrl+3", "Ctrl+4", "Ctrl+5", "Ctrl+L",
                                           "Ctrl+Shift+L", "Ctrl+K"};
    int areaCmds = 0;
    for (const auto& c : cmds) {
        CHECK(ids.insert(c.id).second && ks.insert(c.keys).second);
        CHECK(taken.count(c.keys) == 0);
        CHECK(!c.label.empty());
        if (c.area) ++areaCmds;
    }
    CHECK(areaCmds == 3);
    std::printf("shell_responsive_check: OK (200 fold states, 1000 planner windows)\n");
    return 0;
}
