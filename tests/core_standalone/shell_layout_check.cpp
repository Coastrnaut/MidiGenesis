// Qt-free workspace layout check (MG-395): links only mg_core; runs in every preset.
// Acceptance: all advanced existing functions available; no new project on mode switch.
// - catalog: the 16 classic docks (object names as in the classic studio) plus the shell's 5 arrangement docks and
//   the MG-398 Inspector, unique;
// - every default layout names only catalog docks, without duplicates;
// - Simple layout of each workspace is a subset of its Professional layout;
// - the union of the Professional layouts is the whole catalog (every panel has a professional home);
// - Professional exposes track manager, arrangement (timeline page + arrangement docks), piano roll (Edit page),
//   inspector and analysis panels;
// - layout keys are distinct per workspace x level and are view preferences (shell/ prefix).
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/layout.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

static_assert(kLayoutVersion == 392);

int main() {
    const char* classic[] = {"dockTracks", "dockChords", "dockQuality", "dockVariations", "dockJobs", "dockModels",
                             "dockEvaluation", "dockLibrary", "dockMgl", "dockGenerators", "dockComposerSession",
                             "dockProviderStudio", "instrumentPreviewDock", "instrumentBrowserDock", "trackMixerDock",
                             "dockComposerWorkbench"};
    std::set<std::string> all;
    for (const auto& p : panelCatalog()) {
        CHECK(all.insert(std::string(p.dock)).second);
        CHECK(!p.label.empty());
        CHECK(findPanel(p.dock) == &p);
    }
    CHECK(all.size() == 22);
    CHECK(findPanel("dockInspector") && findPanel("dockInspector")->shellOnly);
    int classicCount = 0;
    for (const char* c : classic) {
        const PanelInfo* p = findPanel(c);
        CHECK(p && !p->shellOnly);
        ++classicCount;
    }
    CHECK(classicCount == 16);
    CHECK(!findPanel("dockNope"));
    std::set<std::string> proUnion, pages, keys;
    for (Workspace w : kWorkspaces) {
        CHECK(pages.insert(std::string(centralPage(w))).second);
        std::set<std::string> simple, pro;
        for (auto d : defaultPanels(w, Level::Simple)) {
            CHECK(findPanel(d));
            CHECK(simple.insert(std::string(d)).second);
        }
        for (auto d : defaultPanels(w, Level::Professional)) {
            CHECK(findPanel(d));
            CHECK(pro.insert(std::string(d)).second);
            proUnion.insert(std::string(d));
        }
        for (const auto& d : simple) CHECK(pro.count(d) == 1);  // Simple is a subset of Professional
        CHECK(pro.size() > simple.size());                       // Professional adds panels in every workspace
        for (Level l : {Level::Simple, Level::Professional}) {
            const std::string k = layoutSettingKey(w, l);
            CHECK(k.rfind("shell/layout/", 0) == 0);
            CHECK(keys.insert(k).second);
        }
    }
    CHECK(proUnion == all);  // every existing panel has a professional home
    // the professional layout exposes the named function groups
    auto has = [](Workspace w, const char* d) {
        for (auto x : defaultPanels(w, Level::Professional))
            if (x == d) return true;
        return false;
    };
    CHECK(has(Workspace::Edit, "dockTrackManager") && has(Workspace::Arrange, "dockTrackManager"));    // track manager
    CHECK(has(Workspace::Arrange, "dockSectionEdit") && has(Workspace::Arrange, "dockHarmonyLane"));   // arrangement
    CHECK(has(Workspace::Edit, "dockChords") && has(Workspace::Edit, "dockSectionEdit"));             // inspector
    CHECK(has(Workspace::Edit, "dockInspector") && has(Workspace::Arrange, "dockInspector"));         // MG-398
    CHECK(has(Workspace::Analyze, "dockQuality") && has(Workspace::Analyze, "dockEvaluation"));       // analysis
    CHECK(centralPage(Workspace::Edit) == "editPage" && centralPage(Workspace::Arrange) == "arrangePage");  // roll, timeline
    CHECK(showsProfessionalParts(Level::Professional) && !showsProfessionalParts(Level::Simple));
    CHECK(defaultPanels(Workspace::Compose, Level::Simple).empty());  // AI-first: the Compose page alone
    std::printf("shell_layout_check: OK (%zu panels, %zu professional)\n", all.size(), proUnion.size());
    return 0;
}
