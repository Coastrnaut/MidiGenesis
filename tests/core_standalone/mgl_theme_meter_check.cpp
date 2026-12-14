// MG-1400 Qt-free check mgl.theme.remeter_3_4: a THEME written in 4/4 (METER 4/4) and played in 3/4 gets one 3/4 bar for
// each written bar. The note starts are read from the compiled song. Without METER the theme keeps its own grouping, so
// the same plan without that item is the planted failing case.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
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

    // Planted: the theme without METER keeps the 4/4 grouping: the notes as written, one after the other, so its second written
    // bar starts on beat 2 of the second 3/4 bar (these values do not cross a 3/4 bar line; the halves below do).
    const auto plain = notes(plan(three, ""));
    const Events asWritten = {{0, kQ}, {kQ, kQ}, {2 * kQ, kQ}, {3 * kQ, kQ}, {4 * kQ, 2 * kQ}, {6 * kQ, 2 * kQ},
                            {8 * kQ, kQ}, {9 * kQ, kQ}, {10 * kQ, kQ}, {11 * kQ, kQ}};
    CHECK(plain && *plain == asWritten && *plain != expected);
    // Planted with values that cross: four halves in two written 4/4 bars. Without METER the second half (beats 3 and 4 of
    // the written bar) crosses the 3/4 bar line; with METER 4/4 every note keeps inside a 3/4 bar.
    const auto halves = [&](const std::string& item) {
        return notes("MGL 1\nPPQ 480\n" + three + "SECTION A 4 BARS\nTHEME MAIN { " + item +
                     "MOTIF C5 D5 E5 F5; RHYTHM 1/2 1/2 1/2 1/2 }\nTRACK LEAD { ROLE lead; THEME MAIN }\n");
    };
    const auto crossing = halves(""), regrouped = halves("METER 4/4; ");
    const Events halvesAsWritten = {{0, 2 * kQ}, {2 * kQ, 2 * kQ}, {4 * kQ, 2 * kQ}, {6 * kQ, 2 * kQ}, {8 * kQ, 2 * kQ}, {10 * kQ, 2 * kQ}};
    CHECK(crossing && *crossing == halvesAsWritten && !fitsBars(*crossing, 3 * kQ, 12 * kQ));
    CHECK(regrouped && fitsBars(*regrouped, 3 * kQ, 12 * kQ));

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

    // Every rest and every pitch stays, in order. A bar that starts with a rest has the rest on beat 1.
    const mgl::ThemeBars shorter{4 * kQ, {0, 3 * kQ, 6 * kQ}};
    const std::vector<mgl::ThemeItem> withRests = {{std::nullopt, kQ}, {60, kQ}, {std::nullopt, kQ}, {62, kQ}, {64, 2 * kQ}, {std::nullopt, 2 * kQ}};
    const auto fitted = mgl::regroupBars(withRests, shorter, 0);
    CHECK(fitted.size() == withRests.size());
    Tick place = 0;
    for (std::size_t i = 0; i < fitted.size(); ++i) {
        CHECK(fitted[i].first == withRests[i].first && fitted[i].second > 0);
        if (i == 4) CHECK(place == 3 * kQ);  // the second written bar starts on the second bar line
        place += fitted[i].second;
    }
    CHECK(place == 6 * kQ);
    const auto song = mgl::compile(*mgl::parseText(plan(three, "METER 4/4; ")).document);
    CHECK(song.composition);
    std::vector<int> pitches;
    for (const auto& n : song.composition->tracks[0].notes) pitches.push_back(n.pitch);
    CHECK(pitches == (std::vector<int>{72, 74, 76, 77, 79, 72, 72, 74, 76, 77, 79, 72}));

    // Two written bars fill a harmony of two 3/4 bars: the checks count the fitted length. Without METER they warn.
    const auto loopWarnings = [](const std::string& item) {
        const auto parsed = mgl::parseText(plan("METER 3/4\nHARMONY { C | G }\n", item));
        if (!parsed.document) return std::pair{-1, -1};
        const auto compiledPlan = mgl::compile(*parsed.document);
        const auto found = mgl::lintPlan(*parsed.document).findings;
        return std::pair{int(std::count_if(compiledPlan.diagnostics.begin(), compiledPlan.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.code == "mgl.compile.theme_loop"; })),
                         int(std::count_if(found.begin(), found.end(), [](const mgl::LintFinding& f) { return f.rule == "lint.theme.loop_length"; }))};
    };
    CHECK(loopWarnings("METER 4/4; ") == std::make_pair(0, 0));
    CHECK(loopWarnings("") == std::make_pair(1, 1));

    // The item survives the canonical text, a derived theme inherits it, and a bad value is refused.
    auto doc = mgl::parseText(plan(three, "METER 4/4; ") + "THEME B FROM MAIN { TRANSFORM TRANSPOSE 2 }\n");
    CHECK(doc.document && doc.document->themes[0].meter && doc.document->themes[0].meter->numerator == 4);
    CHECK(mgl::themeMeter(*doc.document, "B") != nullptr);
    const auto text = mgl::formatText(*doc.document);
    CHECK(text.ok() && text.text->find("THEME MAIN { METER 4/4; MOTIF") != std::string::npos);
    const auto json = mgl::fromJson(mgl::toJson(*doc.document));  // the JSON form
    CHECK(json.ok() && mgl::sameAst(*doc.document, *json.document));
    CHECK(json.document->themes[0].meter && json.document->themes[0].meter->numerator == 4 && json.document->themes[0].meter->denominator == 4);
    const std::string kept = *mgl::formatText(*mgl::parseText(plan(three, "METER 4/4; ")).document).text;  // the plan kept in a project
    const auto back = mgl::decompile(*song.composition, kept);
    CHECK(back.ok() && back.document->themes.size() == 1 && back.document->themes[0].meter && back.document->themes[0].meter->numerator == 4);
    CHECK(!notes(plan(three, "METER 4/5; ")) && !notes(plan(three, "METER 0/4; ")));
    std::printf("mgl_theme_meter_check: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(mgl_theme_meter_check) { return body(); }
