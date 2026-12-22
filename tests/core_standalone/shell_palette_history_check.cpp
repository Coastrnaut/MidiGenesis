// Qt-free palette history check (MG-2789, backlog.r8_516.ac01_core): links only mg_core.
// - an empty history gives exactly the MG-401 order;
// - empty query: available first, then recent order, then use count, then menu order;
// - non-empty query: use count only breaks ties after the text score (never lifts a weaker match);
// - caps (10 recent, 9999 uses, 200 ids), unusable ids ignored, encode/decode round trip, corrupt text decodes empty.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/shell/palette.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
PaletteEntry entry(const char* id, const char* label, std::size_t order, bool available = true) {
    PaletteEntry e;
    e.id = id;
    e.label = label;
    e.menuPath = std::string("Menu > ") + label;
    e.order = order;
    e.available = available;
    if (!available) e.reason = "Not available now";
    return e;
}

std::vector<std::string> ids(const std::vector<PaletteEntry>& es, const std::vector<PaletteMatch>& ms) {
    std::vector<std::string> out;
    for (const auto& m : ms) out.push_back(es[m.index].id);
    return out;
}

const std::vector<PaletteEntry> kEntries = {
    entry("actionUndo", "Undo", 0),       entry("actionRedo", "Redo", 1, false), entry("actionSaveLayout", "Save layout", 2),
    entry("actionSave", "Save", 3),       entry("actionSaveAs", "Save as", 4),   entry("dock:trackMixerDock", "Track mixer", 5),
};

int emptyHistoryIsMg401Order() {
    const PaletteHistory none;
    for (const char* q : {"", "save", "s", "mixer", "zzz"})
        CHECK(ids(kEntries, searchPalette(kEntries, q, none)) == ids(kEntries, searchPalette(kEntries, q)));
    return 0;
}

int recentFirstForEmptyQuery() {
    PaletteHistory h;
    recordPaletteUse(h, "actionSave");
    recordPaletteUse(h, "dock:trackMixerDock");
    recordPaletteUse(h, "actionRedo");  // unavailable entries never lead
    const auto got = ids(kEntries, searchPalette(kEntries, "", h));
    CHECK(got.size() == kEntries.size());
    CHECK(got[0] == "dock:trackMixerDock");
    CHECK(got[1] == "actionSave");
    CHECK(got[2] == "actionUndo");  // never run: menu order
    CHECK(got.back() == "actionRedo");
    return 0;
}

int useCountOnlyBreaksTies() {
    // "save layout" and "save as" both score as word prefixes for "save a"? use a query giving equal scores:
    // "sav" is a label prefix of Save, Save layout and Save as (equal score), so uses decide among them.
    PaletteHistory h;
    for (int i = 0; i < 3; ++i) recordPaletteUse(h, "actionSaveAs");
    recordPaletteUse(h, "actionSaveLayout");
    const auto base = searchPalette(kEntries, "sav");
    const auto got = searchPalette(kEntries, "sav", h);
    CHECK(got.size() == base.size());
    CHECK(kEntries[got[0].index].id == "actionSaveAs");
    CHECK(kEntries[got[1].index].id == "actionSaveLayout");
    CHECK(kEntries[got[2].index].id == "actionSave");
    // an exact match ("save") still beats a more used prefix match
    const auto exact = searchPalette(kEntries, "save", h);
    CHECK(kEntries[exact[0].index].id == "actionSave");
    for (std::size_t i = 1; i < exact.size(); ++i) CHECK(exact[i - 1].score >= exact[i].score || !kEntries[exact[i].index].available);
    return 0;
}

int capsAndIds() {
    PaletteHistory h;
    for (int i = 0; i < 15; ++i) recordPaletteUse(h, "id" + std::to_string(i));
    CHECK(h.recent.size() == kPaletteRecentCap);
    CHECK(h.recent.front() == "id14");
    CHECK(h.uses.at("id0") == 1);  // dropped from recent, count kept
    recordPaletteUse(h, "id3");
    CHECK(h.recent.front() == "id3" && h.recent.size() == kPaletteRecentCap);
    PaletteHistory c;
    for (int i = 0; i < kPaletteUseCap + 5; ++i) recordPaletteUse(c, "x");
    CHECK(c.uses.at("x") == kPaletteUseCap);
    PaletteHistory many;
    for (std::size_t i = 0; i < kPaletteUseIdCap + 20; ++i) recordPaletteUse(many, "k" + std::to_string(i));
    CHECK(many.uses.size() <= kPaletteUseIdCap);
    PaletteHistory bad;
    recordPaletteUse(bad, "");
    recordPaletteUse(bad, "has space");
    recordPaletteUse(bad, "semi;colon");
    recordPaletteUse(bad, "comma,id");
    CHECK(bad.recent.empty() && bad.uses.empty());
    CHECK(isPaletteHistoryId("tab:dockComposer/approvals") && isPaletteHistoryId("action.x-y_1"));
    return 0;
}

int roundTripAndCorrupt() {
    PaletteHistory h;
    recordPaletteUse(h, "actionSave");
    recordPaletteUse(h, "tab:dockComposer/approvals");
    recordPaletteUse(h, "actionSave");
    const std::string text = encodePaletteHistory(h);
    CHECK(text == "v1;r=actionSave,tab:dockComposer/approvals;u=actionSave:2,tab:dockComposer/approvals:1");
    const PaletteHistory back = decodePaletteHistory(text);
    CHECK(back.recent == h.recent && back.uses == h.uses);
    CHECK(encodePaletteHistory(decodePaletteHistory("v1;r=;u=")) == "v1;r=;u=");
    for (const char* t : {"", "garbage", "v2;r=a;u=a:1", "v1;r=a;u=a:0", "v1;r=a;u=a:x", "v1;r=a,a;u=", "v1;r=a b;u=",
                          "v1;r=a;u=a:1;extra", "v1;u=a:1;r=a", "v1;r=a;u=a:12345", "v1;r=a;u=a:1,a:2", "v1;r=a;u=:1"}) {
        const PaletteHistory d = decodePaletteHistory(t);
        CHECK(d.recent.empty() && d.uses.empty());
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_palette_history_check) {
    if (emptyHistoryIsMg401Order() || recentFirstForEmptyQuery() || useCountOnlyBreaksTies() || capsAndIds() || roundTripAndCorrupt())
        return 1;
    std::printf("shell_palette_history_check: OK\n");
    return 0;
}
