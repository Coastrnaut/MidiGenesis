// Qt-free Simple and Professional levels check (MG-602): links only mg_core; runs in every preset including core-only.
// - rule: overrides first, Settings homes always Simple, primary or new-user items Simple, everything else
//   Professional; Professional shows everything;
// - catalogue (argv[1]): the run-time tables (simpleItems, catalogueItems) equal the rule applied to every catalogue
//   item, in both directions; every override names a catalogue item;
// - no hidden data: every item hidden at Simple keeps a second way in (a Panels group, a menu route, the palette or a
//   Settings home; a page area is revealed by the level switch, which is shown at both levels), and every primary item
//   is shown at Simple;
// - MG-395 layouts: every default Simple dock of every workspace is shown at Simple; the Simple layout is a subset of
//   the Professional one (unchanged MG-395 rule).
#include "mg_test_main.h"
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/levels.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;
using namespace mg::shell::levels;

namespace {
std::string g_catalogue;
mg::Json g_doc;

bool load() {
    std::ifstream in(g_catalogue, std::ios::binary);
    if (!in.good()) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    auto parsed = mg::Json::parse(ss.str());
    if (!parsed.ok()) return false;
    g_doc = parsed.value();
    return true;
}

ItemFacts facts(const mg::Json& item, std::string& id, std::string& home) {
    id = item["id"].asString();
    home = item["home"]["type"].asString();
    bool newUser = false;
    for (const auto& u : item["users"].asArray()) newUser = newUser || u.asString() == "new_user";
    return ItemFacts{id, item["primary"].asBool(), newUser, home};
}

int rule() {
    CHECK(minimumLevel({"x:a", true, false, "contextual"}) == Level::Simple);
    CHECK(minimumLevel({"x:b", false, true, "studio"}) == Level::Simple);
    CHECK(minimumLevel({"x:c", false, false, "settings"}) == Level::Simple);
    CHECK(minimumLevel({"x:d", false, false, "panels"}) == Level::Professional);
    CHECK(minimumLevel({"area:levelToggle", false, false, "contextual"}) == Level::Simple);
    CHECK(visibleAt({"x:d", false, false, "panels"}, Level::Professional));
    CHECK(!visibleAt({"x:d", false, false, "panels"}, Level::Simple));
    CHECK(itemVisibleAt("not:catalogued", Level::Simple));  // live objects the catalogue does not list stay shown
    for (const auto& o : overrides()) CHECK(!o.reason.empty());
    return 0;
}

int catalogue() {
    CHECK(load());
    std::set<std::string> want, all;
    int simple = 0, pro = 0;
    for (const auto& item : g_doc["items"].asArray()) {
        std::string id, home;
        const ItemFacts f = facts(item, id, home);
        if (home == "retire") continue;
        all.insert(id);
        if (minimumLevel(f) == Level::Simple) want.insert(id), ++simple;
        else ++pro;
        CHECK(itemVisibleAt(id, Level::Simple) == (minimumLevel(f) == Level::Simple));
        CHECK(itemVisibleAt(id, Level::Professional));
        if (item["primary"].asBool()) CHECK(itemVisibleAt(id, Level::Simple));
        // No hidden data: a Professional item keeps a second way in.
        if (minimumLevel(f) == Level::Professional) {
            const bool second = !item["panels_group"].isNull() || !item["routes"].asArray().empty() || home == "palette" ||
                                home == "panels" || home == "settings" || item["kind"].asString() == "dialog" ||
                                item["kind"].asString() == "menu" || item["kind"].asString() == "action" ||
                                item["kind"].asString() == "area";  // part of a page: the always-shown level switch reveals it
            if (!second) std::fprintf(stderr, "no second way in: %s\n", id.c_str());
            CHECK(second);
        }
    }
    std::set<std::string> table(simpleItems().begin(), simpleItems().end());
    std::set<std::string> cat(catalogueItems().begin(), catalogueItems().end());
    for (const auto& id : want)
        if (!table.count(id)) std::fprintf(stderr, "missing in simpleItems: %s\n", id.c_str());
    for (const auto& id : table)
        if (!want.count(id)) std::fprintf(stderr, "extra in simpleItems: %s\n", id.c_str());
    CHECK(table == want);
    CHECK(cat == all);
    for (const auto& o : overrides()) CHECK(all.count(std::string(o.id)) == 1);
    std::printf("catalogue: %zu items, %d at Simple, %d Professional only\n", all.size(), simple, pro);
    return 0;
}

int layouts() {
    for (Workspace w : {Workspace::Compose, Workspace::Edit, Workspace::Arrange, Workspace::Analyze, Workspace::History}) {
        const auto simpleDocks = defaultPanels(w, Level::Simple);
        const auto proDocks = defaultPanels(w, Level::Professional);
        for (auto d : simpleDocks) {
            const std::string id = "dock:" + std::string(d);
            if (!itemVisibleAt(id, Level::Simple)) std::fprintf(stderr, "default Simple dock hidden at Simple: %s\n", id.c_str());
            CHECK(itemVisibleAt(id, Level::Simple));
            bool inPro = false;
            for (auto p : proDocks) inPro = inPro || p == d;
            CHECK(inPro);
        }
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(shell_levels_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: shell_levels_check <ia-catalogue.json>\n");
        return 2;
    }
    g_catalogue = argv[1];
    struct Part { const char* name; int (*fn)(); };
    const Part parts[] = {{"rule", rule}, {"catalogue", catalogue}, {"layouts", layouts}};
    int failed = 0;
    for (const auto& p : parts) {
        const int rc = p.fn();
        std::printf("[%s] %s\n", rc ? "FAIL" : "ok", p.name);
        failed += rc;
    }
    if (failed) {
        std::printf("shell_levels_check: FAILED (%d parts)\n", failed);
        return 1;
    }
    std::printf("shell_levels_check: OK (3 parts)\n");
    return 0;
}
