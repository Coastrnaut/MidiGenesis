// Qt-free Settings window check (MG-601): links only mg_core; runs in every preset including core-only.
// - table: five sections AI, Audio and MIDI, Appearance, Keyboard, Advanced in this order; unique entry ids; every
//   entry has label, description (at most 200 characters), keywords and a target; validate() empty;
// - catalogue (argv[1]): every item homed in Settings is served by exactly one entry, in exactly the section the
//   catalogue names (no duplicate settings paths), and no entry serves an item that is not homed in Settings;
// - search: every entry is found by its label, by each keyword and by its section name; search is case-insensitive,
//   all words must match, an empty query finds nothing, an unknown word finds nothing.
#include "mg_test_main.h"
#include <cctype>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/shell/settings_catalog.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell::settings;

namespace {
std::string g_catalogue;

bool found(const std::vector<const Entry*>& r, const Entry& e) {
    for (const auto* x : r)
        if (x == &e) return true;
    return false;
}

int table() {
    const auto errors = validate();
    for (const auto& e : errors) std::fprintf(stderr, "table: %s\n", e.c_str());
    CHECK(errors.empty());
    const char* order[] = {"ai", "audio_midi", "appearance", "keyboard", "advanced"};
    CHECK(sections().size() == 5);
    for (int i = 0; i < 5; ++i) CHECK(sections()[std::size_t(i)].id == order[i]);
    std::set<std::string_view> ids;
    for (const auto& e : entries()) {
        CHECK(ids.insert(e.id).second);
        CHECK(findSection(e.section));
        CHECK(!e.label.empty() && !e.description.empty() && e.description.size() <= 200 && !e.keywords.empty());
        CHECK(!targetsOf(e).empty());
    }
    // The MG-591 AI settings page and the MG-588 provider parameters are pages of the AI section.
    CHECK(findEntry("ai.connection") && findEntry("ai.connection")->section == "ai" && findEntry("ai.connection")->kind == EntryKind::Page);
    CHECK(findEntry("ai.parameters") && findEntry("ai.parameters")->section == "ai");
    CHECK(findEntry("appearance.theme")->kind == EntryKind::Choice && targetsOf(*findEntry("appearance.theme")).size() == 4);
    return 0;
}

int catalogue() {
    std::ifstream in(g_catalogue, std::ios::binary);
    CHECK(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    auto parsed = mg::Json::parse(ss.str());
    CHECK(parsed.ok());
    const mg::Json doc = parsed.value();
    std::map<std::string, std::string> homes;  // item -> settings section
    for (const auto& item : doc["items"].asArray())
        if (item["home"]["type"].asString() == "settings") homes[item["id"].asString()] = item["home"]["target"].asString();
    CHECK(homes.size() == 28);
    std::map<std::string, int> perSection;
    for (const auto& [id, section] : homes) {
        const Entry* e = entryForItem(id);
        if (!e) std::fprintf(stderr, "no entry: %s\n", id.c_str());
        CHECK(e != nullptr);
        if (e->section != section) std::fprintf(stderr, "wrong section: %s in %.*s, catalogue %s\n", id.c_str(), int(e->section.size()), e->section.data(), section.c_str());
        CHECK(e->section == section);
        int serving = 0;
        for (const auto& x : entries())
            for (auto i : x.items) serving += i == id ? 1 : 0;
        CHECK(serving == 1);
        ++perSection[section];
    }
    for (const auto& e : entries())
        for (auto i : e.items) {
            if (!homes.count(std::string(i))) std::fprintf(stderr, "not homed in Settings: %.*s\n", int(i.size()), i.data());
            CHECK(homes.count(std::string(i)) == 1);
        }
    CHECK(perSection["ai"] == 10 && perSection["audio_midi"] == 5 && perSection["appearance"] == 6 && perSection["keyboard"] == 2 &&
          perSection["advanced"] == 5);
    std::printf("catalogue: 28 Settings items, each served by exactly one entry in its catalogue section\n");
    return 0;
}

int searching() {
    for (const auto& e : entries()) {
        CHECK(found(search(e.label), e));
        CHECK(found(search(findSection(e.section)->label), e));
        std::string upper(e.label);
        for (auto& c : upper) c = char(std::toupper(static_cast<unsigned char>(c)));
        CHECK(found(search(upper), e));
        std::string_view k = e.keywords;
        while (!k.empty()) {
            const auto sp = k.find(' ');
            const std::string word(k.substr(0, sp));
            if (!found(search(word), e)) std::fprintf(stderr, "keyword not found: %s for %.*s\n", word.c_str(), int(e.id.size()), e.id.data());
            CHECK(found(search(word), e));
            if (sp == std::string_view::npos) break;
            k.remove_prefix(sp + 1);
        }
    }
    CHECK(search("").empty());
    CHECK(search("   ").empty());
    CHECK(search("zzqx").empty());
    CHECK(search("dark theme").size() == 1 && search("dark theme").front()->id == "appearance.theme");
    CHECK(search("midi devices").front()->id == "audio.devices");
    CHECK(search("theme zzqx").empty());  // every word must match
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(shell_settings_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: shell_settings_check <ia-catalogue.json>\n");
        return 2;
    }
    g_catalogue = argv[1];
    struct Part { const char* name; int (*fn)(); };
    const Part parts[] = {{"table", table}, {"catalogue", catalogue}, {"search", searching}};
    int failed = 0;
    for (const auto& p : parts) {
        const int rc = p.fn();
        std::printf("[%s] %s\n", rc ? "FAIL" : "ok", p.name);
        failed += rc;
    }
    if (failed) {
        std::printf("shell_settings_check: FAILED (%d parts)\n", failed);
        return 1;
    }
    std::printf("shell_settings_check: OK (3 parts)\n");
    return 0;
}
