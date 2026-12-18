// MG-3688: the genre selection table in the core (analysis/genre_selection.h): the industrial record and the funk and
// unknown-genre refusals equal tests/fixtures/genre/selection-expected.json field by field (the file accept.py's
// select_genre also matches: C++/oracle parity), the keymap text is the pinned full5 map, and the table agrees with the
// product's profile versions.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/analysis/genre_selection.h"
#include "midigenesis/analysis/must_sound.h"

namespace {

#define GS_CHECK(x) do { if (!(x)) { std::printf("genre_selection_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

int parity(const std::string& expectedPath) {
    std::ifstream in(expectedPath, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto expected = mg::Json::parse(text);
    GS_CHECK(expected.ok());
    const auto industrial = mg::analysis::genreSelection("industrial");
    GS_CHECK(industrial.ok());
    const mg::Json& want = expected.value()["industrial"];
    GS_CHECK(industrial.value().asObject().size() == want.asObject().size());
    for (const auto& [key, value] : want.asObject()) {
        if (industrial.value()[key].dump() != value.dump()) std::printf("genre_selection_check: %s differs\n", key.c_str());
        GS_CHECK(industrial.value()[key].dump() == value.dump());
    }
    for (const char* g : {"funk", "techno"}) {
        const auto r = mg::analysis::genreSelection(g);
        GS_CHECK(!r.ok() && r.error().message == expected.value()[g]["error"].asString());
        GS_CHECK(r.error().code == (std::string(g) == "funk" ? "genre.no_keymap" : "genre.unknown"));
    }
    // The selected keymap is the pinned full5 map and reads as a key map.
    auto km = mg::analysis::sound::readKeymap(mg::analysis::selectionKeymapText(industrial.value()));
    GS_CHECK(km.ok() && km.value().sha256 == industrial.value()["keymap_sha256"].asString());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(genre_selection_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "parity" && argc > 2) failed = parity(argv[2]);
    if (failed == 0) std::printf("genre_selection_check %s: OK\n", wanted.c_str());
    return failed;
}
