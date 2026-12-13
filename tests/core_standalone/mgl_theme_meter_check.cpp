// MG-1400 Qt-free check mgl.theme.remeter_3_4: a THEME written in 4/4 (METER 4/4) and played in 3/4 gets one 3/4 bar for
// each written bar. The note starts are read from the compiled song. Without METER the theme keeps its own grouping, so
// the same plan without that item is the planted failing case.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Events = std::vector<std::pair<Tick, Tick>>;  // start, duration
constexpr Tick kQ = 480;

// Two written bars: four quarters, then two halves.
std::string plan(const std::string& meters, const std::string& item) {
    return "MGL 1\nPPQ 480\n" + meters + "SECTION A 4 BARS\nTHEME MAIN { " + item +
           "MOTIF C5 D5 E5 F5 G5 C5; RHYTHM 1/4 1/4 1/4 1/4 1/2 1/2 }\nTRACK LEAD { ROLE lead; THEME MAIN }\n";
}

std::optional<Events> notes(const std::string& text) {
    auto parsed = mgl::parseText(text);
    if (!parsed.document) return std::nullopt;
    auto song = mgl::compile(*parsed.document);
    if (!song.composition || song.composition->tracks.size() != 1) return std::nullopt;
    Events out;
    for (const auto& n : song.composition->tracks[0].notes) out.emplace_back(n.start, n.duration);
    return out;
}

// No note crosses a bar line of `bar` ticks and every bar has a note on beat 1.
bool fitsBars(const Events& events, Tick bar, Tick end) {
    std::vector<bool> downbeat(static_cast<std::size_t>(end / bar), false);
    for (const auto& [start, duration] : events) {
        if (start / bar != (start + duration - 1) / bar) return false;
        if (start % bar == 0) downbeat[static_cast<std::size_t>(start / bar)] = true;
    }
    for (const bool b : downbeat)
        if (!b) return false;
    return true;
}

int body() {
    const std::string three = "METER 3/4\n", four = "METER 4/4\n";
    const auto remetered = notes(plan(three, "METER 4/4; "));
    CHECK(remetered);
    // Bar 1: 1/4 1/4 1/8 1/8; bar 2: 1/2 1/4; then the theme again.
    const Events one = {{0, kQ}, {kQ, kQ}, {2 * kQ, kQ / 2}, {5 * kQ / 2, kQ / 2}, {3 * kQ, 2 * kQ}, {5 * kQ, kQ}};
    Events expected = one;
    for (const auto& [start, duration] : one) expected.emplace_back(start + 6 * kQ, duration);
    CHECK(*remetered == expected);
    CHECK(fitsBars(*remetered, 3 * kQ, 12 * kQ));

    // The list of theme statements says that the bars were fitted, and only then.
    const auto operation = [](const std::string& text) {
        const auto song = mgl::compile(*mgl::parseText(text).document);
        return song.motifOccurrences.empty() ? std::string() : song.motifOccurrences[0].operation;
    };
    CHECK(operation(plan(three, "METER 4/4; ")) == "as written, its bars fitted to the metre of the section");
    CHECK(operation(plan(four, "METER 4/4; ")) == "as written");

    // Planted: the theme without METER keeps the 4/4 grouping and crosses the bar lines.
    const auto plain = notes(plan(three, ""));
    CHECK(plain && !fitsBars(*plain, 3 * kQ, 12 * kQ));

    // In a section of its own meter the item changes nothing.
    const auto own = notes(plan(four, "METER 4/4; ")), ownPlain = notes(plan(four, ""));
    CHECK(own && ownPlain && *own == *ownPlain);

    // A meter change inside the section: 4/4 bars keep the written rhythm, 3/4 bars are regrouped.
    const auto mixed = notes(plan("METER 4/4\nMETER 3/4 AT BAR 2\n", "METER 4/4; "));
    CHECK(mixed && mixed->size() >= 6);
    CHECK((*mixed)[3] == std::make_pair(3 * kQ, kQ) && (*mixed)[4] == std::make_pair(4 * kQ, 2 * kQ) && (*mixed)[5] == std::make_pair(6 * kQ, kQ));

    // Longer bars: the last item of a 3/4 bar is held to the 4/4 bar line; an item over two written bars keeps two bars.
    const mgl::ThemeBars longer{3 * kQ, {0, 4 * kQ, 8 * kQ, 12 * kQ, 16 * kQ}};
    const std::vector<mgl::ThemeItem> written = {{60, 2 * kQ}, {62, kQ}, {64, 6 * kQ}, {65, 3 * kQ}};
    const std::vector<mgl::ThemeItem> held = {{60, 2 * kQ}, {62, 2 * kQ}, {64, 8 * kQ}, {65, 4 * kQ}};
    CHECK(mgl::regroupBars(written, longer, 0) == held);

    // The item survives the canonical text, a derived theme inherits it, and a bad value is refused.
    auto doc = mgl::parseText(plan(three, "METER 4/4; ") + "THEME B FROM MAIN { TRANSFORM TRANSPOSE 2 }\n");
    CHECK(doc.document && doc.document->themes[0].meter && doc.document->themes[0].meter->numerator == 4);
    CHECK(mgl::themeMeter(*doc.document, "B") != nullptr);
    const auto text = mgl::formatText(*doc.document);
    CHECK(text.ok() && text.text->find("THEME MAIN { METER 4/4; MOTIF") != std::string::npos);
    CHECK(!notes(plan(three, "METER 4/5; ")) && !notes(plan(three, "METER 0/4; ")));
    std::printf("mgl_theme_meter_check: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(mgl_theme_meter_check) { return body(); }
