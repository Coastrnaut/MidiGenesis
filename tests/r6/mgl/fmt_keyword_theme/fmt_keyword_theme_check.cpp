// MG-880 core.r6_mgl_fmt_keyword_theme: a theme name that is an MGL keyword (override `IN <SECTION> { THEME <name> }`
// and the track-level THEME) formats to canonical text, re-parses to an equal document (equal canonical JSON, P2),
// formats again byte-identically (P1) and its JSON form formats to the same text (P4), for every word of the lexer
// keyword list. Identifier-only positions (override ENGINE) still refuse a keyword with mgl.fmt.unrepresentable.
// mg_core only (Qt-free), offline, no files.
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void fail(const std::string& s) {
    ++failures;
    std::fprintf(stderr, "FAIL: %s\n", s.c_str());
}

std::string jsonText(const std::string& field, const std::string& value) {
    if (field == "override_theme")
        return R"({"mgl_version":1,"tracks":[{"name":"T","overrides":[{"section":"A","theme":")" + value + R"("}]}]})";
    if (field == "override_engine")
        return R"({"mgl_version":1,"tracks":[{"name":"T","overrides":[{"section":"A","engine":")" + value + R"("}]}]})";
    return R"({"mgl_version":1,"tracks":[{"name":"T","theme":")" + value + R"("}]})";
}

// P1, P2, P4 for one document given as JSON.
void roundtrip(const std::string& field, const std::string& word) {
    const std::string tag = field + " " + word;
    const auto loaded = mg::mgl::loadJson(jsonText(field, word));
    if (!loaded.ok()) { fail(tag + ": JSON does not load"); return; }
    const auto first = mg::mgl::formatText(*loaded.document);
    if (!first.ok()) {
        fail(tag + ": formatter refused: " + (first.diagnostics.empty() ? std::string("?") : first.diagnostics[0].code));
        return;
    }
    if (first.text->find("THEME " + word) == std::string::npos) fail(tag + ": canonical text lacks 'THEME " + word + "'");
    const auto parsed = mg::mgl::parseText(*first.text);
    if (!parsed.ok()) { fail(tag + ": canonical text does not parse: " + parsed.diagnostics[0].code); return; }
    if (mg::mgl::toJson(*parsed.document).dump() != mg::mgl::toJson(*loaded.document).dump()) fail(tag + ": P2 documents differ");
    const auto second = mg::mgl::formatText(*parsed.document);
    if (!second.ok() || *second.text != *first.text) fail(tag + ": P1 second format differs");
    const auto viaJson = mg::mgl::formatSource(mg::mgl::toJson(*parsed.document).dump(), mg::mgl::OutputForm::Text);
    if (!viaJson.ok() || *viaJson.text != *first.text) fail(tag + ": P4 JSON form formats differently");
}
}  // namespace

MG_TEST_MAIN(r6_mgl_fmt_keyword_theme) {
    const auto& words = mg::mgl::keywords();
    if (words.size() < 50) fail("keyword list unexpectedly short: " + std::to_string(words.size()));
    for (const std::string& w : words) {
        roundtrip("override_theme", w);
        roundtrip("track_theme", w);
    }
    // A keyword in another case is an ordinary identifier and keeps round-tripping.
    std::string lower = words.front();
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    roundtrip("override_theme", lower);
    // Identifier-only position: override ENGINE keeps refusing a keyword.
    const auto eng = mg::mgl::loadJson(jsonText("override_engine", "BEAT"));
    if (!eng.ok()) {
        fail("the override ENGINE BEAT probe does not load");
    } else {
        const auto r = mg::mgl::formatText(*eng.document);
        bool refused = false;
        for (const auto& d : r.diagnostics) refused = refused || d.code == "mgl.fmt.unrepresentable";
        if (r.ok() || !refused) fail("override ENGINE BEAT is no longer refused with mgl.fmt.unrepresentable");
    }
    if (failures) return 1;
    std::printf("r6_mgl_fmt_keyword_theme: OK keywords=%zu\n", words.size());
    return 0;
}
