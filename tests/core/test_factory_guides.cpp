// MG-3654 amendment 001 (owner decision 206): the legacy format guides. Each embedded guide matches its independent
// pinned fingerprint (taken from the copied files, never read from the manifest), holds no CR, no song, reply or
// prompt markers, becomes one chart-1 sheet whose format is the guide, validates, and assembles a prompt that carries
// the guide text. The fresh set is unchanged; "all" is fresh then legacy; an unknown set is refused. No network.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_prompt.h"

using namespace mg;
using namespace mg::factory;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_guides_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

struct Pin {
    const char* sheet;
    const char* sha;
};
// sha256 of the LF bytes of resources/factory/guides/<tag>.md (amendments/001.md lists the source files).
const Pin kPins[] = {
    {"funk-guide-1213@1", "842429852adb8f5f31a1907d4479acaed085ed991a9ed673421b203721f069bd"},
    {"funk-guide-1216@1", "3968cb1d44b987b193f39bf2b9c52eaebe4bb3e6ba60b25da73ae66235ecf609"},
    {"funk-guide-used-001-200@1", "8d6a0d9b6b55c00d3024e657046a39f75432e159909b4d13847588bf99255be0"},
    {"industrial-guide-1212@1", "0af58319eacb4e0ced3da958551c0bc8494f395fb18ce64e314986028e43bde9"},
    {"industrial-guide-1216@1", "659fe975b2febb4df6fbba02289d1baa86a16dda070d903961a73d9283932f69"},
    {"industrial-guide-used-09-14@1", "1cf39cca510fa8ea68d28ad4c13a3de179f533d1c898b58da1f33a147735a1bb"},
};

int run() {
    CHECK(legacyGuides().size() == 6 && legacyGuideSheets().size() == 6);
    for (std::size_t i = 0; i < 6; ++i) {
        const auto& g = legacyGuides()[i];
        const auto& s = legacyGuideSheets()[i];
        if (s.name() != kPins[i].sheet || g.sha256 != kPins[i].sha)
            std::printf("guide %zu: %s %s\n", i, s.name().c_str(), g.sha256.c_str());
        CHECK(s.name() == kPins[i].sheet);
        CHECK(g.sha256 == kPins[i].sha && sha256Hex(s.format) == kPins[i].sha);
        CHECK(g.text.find('\r') == std::string::npos);
        // Guides only: the format text, never a song, a reply or a prompt.
        CHECK(g.text.rfind("THE TEXT FORMAT\n", 0) == 0);
        CHECK(g.text.find("BEGIN CHART") == std::string::npos && g.text.find("<<") == std::string::npos);
        CHECK(s.chartVersion == 1 && s.dialect == g.dialect && validateSheet(s));
        auto found = findSheet(s.name());
        CHECK(found && sheetHash(found.value()) == sheetHash(s));
        const auto b = buildBrief(BriefRequest{s.dialect == "funk" ? "funk" : "industrial_metal", 20261217}).value();
        auto a = assemblePrompt(s, b);
        CHECK(a);
        CHECK((a.value().user + a.value().system).find(g.text) != std::string::npos);
    }
    // The fresh set is the six built-in sheets, unchanged; all = fresh then legacy.
    CHECK(sheetSet("fresh").value().size() == 6 && sheetSet("fresh").value()[0].name() == builtinSheets()[0].name());
    CHECK(sheetSet("legacy").value().size() == 6);
    const auto all = sheetSet("all").value();
    CHECK(all.size() == 12 && all[5].name() == "industrial-chart3@1" && all[6].name() == "funk-guide-1213@1");
    CHECK(!sheetSet("old") && sheetSet("old").error().code == "factory.sheet_set");
    std::printf("factory_guides_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_guides_check) { return run(); }
