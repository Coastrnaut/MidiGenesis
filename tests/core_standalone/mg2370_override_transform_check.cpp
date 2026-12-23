// MG-2370 (extends MG-205/MG-617) backlog.r8_097.ac01: `IN CHORUS { THEME MAIN TRANSPOSE 5 }` plays the theme five
// semitones up in CHORUS only. The verse is unchanged, the motif keeps its identity, the text and MGL JSON forms round
// trip, a plan without transforms is written and compiled as before, a FRAGMENT outside the theme is refused at its
// path, JSON theme_transforms without theme is refused, and the cell origin names the transform (PF-1..PF-4).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::mgl;

namespace {
int g_failures = 0;
void check(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}

// C major, 4/4, VERSE and CHORUS of 2 bars; MAIN is exactly 2 bars (8 quarters). No FOLLOW HARMONY: exact pitches.
std::string plan(const std::string& chorus) {
    std::string s =
        "MGL 1\n"
        "COMPOSITION \"MG-2370 override transforms\"\n"
        "PPQ 96\n"
        "TEMPO 100\n"
        "KEY C_MAJOR\n"
        "METER 4/4\n"
        "SECTION VERSE 2 BARS\n"
        "SECTION CHORUS 2 BARS\n"
        "HARMONY { C | F | G | C }\n"
        "THEME MAIN { MOTIF C5 D5 E5 F5 G5 A5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 }\n"
        "TRACK LEAD { ROLE lead; THEME MAIN";
    if (!chorus.empty()) s += "; IN CHORUS { " + chorus + " }";
    return s + " }\n";
}

std::optional<Document> parse(const std::string& text, std::vector<Diagnostic>* ds = nullptr) {
    auto r = parseAny(text);
    if (ds) *ds = r.diagnostics;
    return r.document;
}

CompileResult build(const std::string& text) {
    auto d = parse(text);
    if (!d) {
        CompileResult none;
        none.diagnostics.push_back(Diagnostic{});
        return none;
    }
    return compile(*d, CompileOptions{});
}

std::vector<Note> notesIn(const Composition& c, Tick from, Tick to) {
    std::vector<Note> v;
    for (const auto& t : c.tracks)
        if (t.name == "LEAD")
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) v.push_back(n);
    std::sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return v;
}

std::string smf(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

bool hasCodeAt(const std::vector<Diagnostic>& ds, const std::string& code, const std::string& path) {
    return std::any_of(ds.begin(), ds.end(), [&](const Diagnostic& d) { return d.code == code && (path.empty() || d.path == path); });
}
}  // namespace

MG_TEST_MAIN(mg2370_override_transform_check) {
    const std::string varied = plan("THEME MAIN TRANSPOSE 5");
    const auto plain = build(plan(""));
    const auto up = build(varied);
    check(plain.ok() && up.ok(), "both plans compile");
    if (!plain.ok() || !up.ok()) return 1;
    const Composition& a = *plain.composition;
    const Composition& b = *up.composition;
    const Tick bar = 4 * 96;

    // PF-1: the chorus is the verse + 5, note for note; PF-2: the verse is unchanged.
    const auto verseA = notesIn(a, 0, 2 * bar), verseB = notesIn(b, 0, 2 * bar), chorusB = notesIn(b, 2 * bar, 4 * bar);
    check(verseA.size() == 8 && verseB.size() == 8 && chorusB.size() == 8, "8 notes in each section");
    bool shifted = chorusB.size() == verseB.size();
    for (std::size_t i = 0; shifted && i < chorusB.size(); ++i)
        shifted = chorusB[i].pitch == verseB[i].pitch + 5 && chorusB[i].duration == verseB[i].duration &&
                  chorusB[i].start == verseB[i].start + 2 * bar && chorusB[i].motifId == "MAIN";
    check(shifted, "the chorus plays MAIN five semitones up, note for note (PF-1)");
    bool verseSame = verseA.size() == verseB.size();
    for (std::size_t i = 0; verseSame && i < verseA.size(); ++i)
        verseSame = verseA[i].pitch == verseB[i].pitch && verseA[i].start == verseB[i].start && verseA[i].duration == verseB[i].duration;
    check(verseSame, "the verse equals the plan without the override (PF-2)");
    check(a.motifs == b.motifs && b.motifs.size() == 1 && b.motifs[0].id == "MAIN", "one motif MAIN, with its base identity");
    check(plain.motifOccurrences.size() == up.motifOccurrences.size(), "the same number of theme statements");

    // The cell origin names the transform.
    bool origin = false;
    for (const auto& e : up.sourceMap.entries)
        if (e.section == "CHORUS" && e.origin == "theme:MAIN TRANSPOSE 5") origin = true;
    check(origin, "the CHORUS cell origin reads theme:MAIN TRANSPOSE 5");

    // PF-3: text and JSON round trips.
    const auto text1 = formatSource(varied, OutputForm::Text);
    check(text1.ok() && text1.text->find("THEME MAIN TRANSPOSE 5") != std::string::npos, "the formatter writes the transform");
    if (text1.ok()) {
        const auto text2 = formatSource(*text1.text, OutputForm::Text);
        check(text2.ok() && *text2.text == *text1.text, "format -> parse -> format is stable");
    }
    const auto json1 = formatSource(varied, OutputForm::Json);
    check(json1.ok() && json1.text->find("\"theme_transforms\"") != std::string::npos, "MGL JSON writes theme_transforms");
    if (json1.ok()) {
        const auto json2 = formatSource(*json1.text, OutputForm::Json);
        check(json2.ok() && *json2.text == *json1.text, "MGL JSON write -> read -> write is stable");
        const auto fromJson = build(*json1.text);
        check(fromJson.ok() && smf(*fromJson.composition) == smf(b), "the JSON form compiles to the same song");

        // theme_transforms without theme is refused.
        auto j = Json::parse(*json1.text);
        check(j.ok(), "the JSON form parses as JSON");
        if (j.ok()) {
            Json doc = j.value();
            Json& ov = doc["tracks"].mutArray()[0]["overrides"].mutArray()[0];
            ov.mutObject().erase("theme");
            std::vector<Diagnostic> ds;
            check(!parse(doc.dump(2), &ds) && hasCodeAt(ds, "mgl.schema.type", "/tracks/0/overrides/0/theme_transforms"),
                  "theme_transforms without theme is refused with mgl.schema.type");
        }
    }

    // PF-4: a plain MG-617 override writes no theme_transforms and compiles as before.
    const std::string same = plan("THEME MAIN");
    const auto jsonSame = formatSource(same, OutputForm::Json);
    check(jsonSame.ok() && jsonSame.text->find("theme_transforms") == std::string::npos, "no theme_transforms when unset (PF-4)");
    const auto textSame = formatSource(same, OutputForm::Text);
    check(textSame.ok() && textSame.text->find("IN CHORUS { THEME MAIN }") != std::string::npos, "a plain override is written as before");
    const auto sameSong = build(same);
    check(sameSong.ok() && smf(*sameSong.composition) == smf(a), "a plain override compiles to the plan without it");

    // A FRAGMENT outside the 8-note theme is refused at the transform's path.
    const auto bad = build(plan("THEME MAIN FRAGMENT 9..12"));
    check(!bad.ok() && hasCodeAt(bad.diagnostics, "mgl.motif.fragment_range", "/tracks/0/overrides/0/theme_transforms/0"),
          "FRAGMENT 9..12 is refused with mgl.motif.fragment_range at /tracks/0/overrides/0/theme_transforms/0");

    if (g_failures) {
        std::fprintf(stderr, "mg2370_override_transform_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2370_override_transform_check: OK\n");
    return 0;
}
