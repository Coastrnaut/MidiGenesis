// MG-4575: the warnings of a chart name lane, section, bar and song bar: controls that are never played, bends that fall back
// under a ringing note, mutes that silence a lane they do not name (mgl/chart_places.h). Every chart here is made up.
// Cases: control_place, bend_falls_back, mute_more_lanes.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_places.h"

using namespace mg;

#define PC_CHECK(x) do { if (!(x)) { std::printf("mg4575_chart_places_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Built {
    bool ok = false;
    chart::CompileOutput out;
    std::vector<chart::ChartWarning> warnings;  // bends and mutes
    std::vector<chart::Diagnostic> dead;        // unplayed controls
    std::string dump() const {
        std::string s;
        for (const auto& w : warnings) s += "  " + chart::warningLine(w) + "\n";
        for (const auto& d : dead) s += "  " + d.code + " " + d.message + "\n";
        return s;
    }
    bool silent() const {
        if (!warnings.empty() || !dead.empty()) std::printf("%s", dump().c_str());
        return ok && warnings.empty() && dead.empty();
    }
    bool line(std::size_t i, const std::string& want) const {
        if (i < warnings.size() && chart::warningLine(warnings[i]) == want) return true;
        std::printf("  wanted: %s\n%s", want.c_str(), dump().c_str());
        return false;
    }
};
Built build(const std::string& text, chart::Dialect d = chart::Dialect::Funk) {
    Built b;
    auto out = chart::compileChart(text, d);
    if (!out.ok()) {
        std::printf("the chart does not compile: %s\n", out.error().message.c_str());
        return b;
    }
    b.out = std::move(out).take();
    for (const auto& p : b.out.doc.problems)
        if (p.severity == chart::Severity::Error) {
            std::printf("%s\n", p.text().c_str());
            return b;
        }
    b.ok = true;
    b.warnings = chart::chartWarnings(b.out.song, b.out.doc);
    b.dead = chart::unplayedControls(chart::readerDiagnostics(b.out.doc));
    return b;
}
std::string head(const std::string& extra = {}, const std::string& version = {}) {
    return version + "SONG \"made up\"\nTEMPO 120\nMETRE 4/4\nKEY C D E F G A B\n" + extra;
}
const std::string kEnd = "END OF SONG\n";
const std::string kThree = "CHART 3\n";

// ---------------- unplayed controls ----------------

std::string placeOf(const Built& b, std::size_t i = 0) {
    return i < b.dead.size() ? chart::patternPlaceText(chart::patternPlace(b.out.song, b.out.doc, b.dead[i].span.line)) : "none";
}

int controlPlace() {
    const std::string late = "PAT a LEAD\nM A4 16\nBEND 1 0 > 1 2\n";  // after the pattern's last notes
    // Two sections with two passes each; the first is bar 2 of the second section.
    const std::string text = head() + late + "PAT r LEAD\nN 1:4:C5:90\nSECTION \"I\" bars=2\n1-2 r\nSECTION \"V\" bars=3\n1 r\n2-3 a\nSECTION \"W\" bars=2\n1-2 a\n" + kEnd;
    auto b = build(text);
    PC_CHECK(b.ok && b.dead.size() == 1 && b.dead[0].code == "chart.control.outside" && b.warnings.empty());
    PC_CHECK(placeOf(b) == "LEAD, pattern used at section \"V\" bar 2 (song bar 4), 4 places");
    const auto place = chart::patternPlace(b.out.song, b.out.doc, b.dead[0].span.line);
    const Json j = chart::placeJson(place);
    PC_CHECK(j["lane"].asString() == "LEAD" && j["section"].asString() == "V" && j["section_bar"].asInt() == 2 && j["song_bar"].asInt() == 4 &&
             j["places"].asInt() == 4 && !j.contains("bar"));
    // The stored text stays as it was: it begins with its line and has no place in it.
    PC_CHECK(b.dead[0].message.rfind("line 7: BEND is never played: it comes after the last notes of pattern 'a' (it would start in bar 2,", 0) == 0);
    PC_CHECK(b.dead[0].message.find("section") == std::string::npos && b.dead[0].message.find("song bar") == std::string::npos);
    // One place, and none.
    b = build(head() + late + "SECTION \"A\" bars=1\n1 a\n" + kEnd);
    PC_CHECK(placeOf(b) == "LEAD, pattern used at section \"A\" bar 1 (song bar 1)");
    b = build(head() + late + "PAT r LEAD\nN 1:4:C5:90\nSECTION \"A\" bars=1\n1 r\n" + kEnd);
    PC_CHECK(b.ok && placeOf(b) == "LEAD, not used in any section");
    PC_CHECK(chart::placeJson(chart::patternPlace(b.out.song, b.out.doc, b.dead[0].span.line))["places"].asInt() == 0);
    // With `loop`, only a pass that starts inside the use is a place, also when the section goes on after it.
    b = build(head() + late + "SECTION \"A\" bars=4\n1-2 a loop\n" + kEnd);
    PC_CHECK(placeOf(b) == "LEAD, pattern used at section \"A\" bar 1 (song bar 1), 2 places");
    // A pattern of two bars plays twice in four bars; skipped bars are no place.
    b = build(head() + "PAT a LEAD\nM A4 16\nM C5 16\nBEND 1 0 > 1 2\nSECTION \"A\" bars=4\n1-4 a\n" + kEnd);
    PC_CHECK(placeOf(b) == "LEAD, pattern used at section \"A\" bar 1 (song bar 1), 2 places");
    b = build(head() + late + "SECTION \"A\" bars=4\n1-4 a skip=1\n" + kEnd);
    PC_CHECK(placeOf(b) == "LEAD, pattern used at section \"A\" bar 2 (song bar 2), 3 places");
    // A copy plays the control of its base too.
    b = build(head() + late + "PAT c = a\nSECTION \"A\" bars=2\n2 c\n" + kEnd);
    PC_CHECK(b.ok && b.dead.size() == 1 && placeOf(b) == "LEAD, pattern used at section \"A\" bar 2 (song bar 2)");
    // A pickup, a change of metre, empty bars and two sections of one name: the song bar counts them all.
    const std::string verse = "SECTION \"V\" bars=2\nMETRE 2 3/4\n1 a\n2 t\n";
    b = build(head() + late + "PAT q LEAD metre=1/4\nN 1:4:C5:90\nPAT t LEAD metre=3/4\nN 1:12:C5:90\nSECTION \"P\" bars=1 metre=1/4\n1 q\n" + verse +
              "SECTION \"S\" bars=2\n" + verse + kEnd);
    PC_CHECK(b.ok && b.dead.size() == 1 && placeOf(b) == "LEAD, pattern used at section \"V\" bar 1 (song bar 2), 2 places");
    // The other kinds: a ramp past the end, a loudness that is not carried, a loudness on a rest, a short mark without effect.
    b = build(head() + "PAT a LEAD\nBEND 13 0 > 1 8\nM A4 16\nSECTION \"A\" bars=2\n2 a\n" + kEnd);
    PC_CHECK(b.ok && b.dead.size() == 1 && b.dead[0].code == "chart.control.ramp_past_end");
    PC_CHECK(placeOf(b) == "LEAD, pattern used at section \"A\" bar 2 (song bar 2)");
    struct Kind {
        std::string pattern, code, lane;
    };
    for (const Kind& k : {Kind{"PAT a LEAD\nM @60 A4 8 C5 8\nM A4 8 C5 8\n", "chart.velocity.not_carried", "LEAD"},
                          Kind{"PAT a LEAD\nM @60 r 16\nM A4 8 C5 8\n", "chart.velocity.rest_only", "LEAD"},
                          Kind{"PAT a BASS\nG x...x...x...x... : E1 E1' E1 E1\n", "chart.mark.short_ignored", "BASS"}}) {
        b = build(head() + k.pattern + "SECTION \"A\" bars=3\n2 a\n3 a\n" + kEnd);  // two uses, so 2 places for a pattern of one bar or of two
        PC_CHECK(b.ok);
        if (b.dead.size() != 1 || b.dead[0].code != k.code) std::printf("  wanted: %s\n%s", k.code.c_str(), b.dump().c_str());
        PC_CHECK(b.dead.size() == 1 && b.dead[0].code == k.code);
        PC_CHECK(placeOf(b) == k.lane + ", pattern used at section \"A\" bar 2 (song bar 2), 2 places");
    }
    // A control above its notes, and one after a BAR line of its own: no warning.
    PC_CHECK(build(head() + "PAT a LEAD\nBARS 2\nSWELL 1 40 > 90 8\nM A4 16\nBAR 2\nSWELL 1 90 > 40 8\nM C5 16\nSECTION \"A\" bars=2\n1-2 a\n" + kEnd).silent());
    return 0;
}

// ---------------- bends ----------------

struct Bend {
    std::string options, lines, notes;
    int bars = 1;
    std::string version, header, metre = "4/4";
};
std::string bendChart(const Bend& x, const std::string& repair = {}) {
    std::string added = repair;
    if (const auto at = added.find(": BEND"); at != std::string::npos)  // "after a line BAR 2: BEND ..."
        added = "BAR 2\n" + added.substr(at + 2) + "\nBAR 1";
    std::string top = head(x.header, x.version);
    top.replace(top.find("4/4"), 3, x.metre);
    return top + "PAT a LEAD" + x.options + "\n" + (x.bars > 1 ? "BARS " + std::to_string(x.bars) + "\n" : "") + x.lines + "\n" +
           (added.empty() ? "" : added + "\n") + "N " + x.notes + "\nSECTION \"A\" bars=" + std::to_string(x.bars) + "\n1-" + std::to_string(x.bars) +
           " a\n" + kEnd;
}
// The warning's suggestion, "" without one; `ok` false when there is not exactly one warning on a bend.
std::string suggested(const Bend& x, bool& ok) {
    const auto b = build(bendChart(x));
    ok = b.ok && b.dead.empty() && b.warnings.size() == 1 && b.warnings[0].code == "chart.bend.falls_back";
    if (!ok) std::printf("%s", b.dump().c_str());
    return ok && b.warnings[0].extra.contains("suggested") ? b.warnings[0].extra["suggested"].asString() : "";
}

int bendFallsBack() {
    const std::string bend = "BEND 9 0 > -2 4", whole = "1:16:A4:90";
    auto b = build(bendChart({"", bend, whole, 1, kThree, ""}));
    PC_CHECK(b.ok && b.warnings.size() == 1);
    PC_CHECK(b.line(0, "warning chart.bend.falls_back: LEAD, section \"A\" bar 1 (song bar 1), line 7: the bend to -2 falls back to 0 at step 13, but A4 "
                       "rings to step 17. To hold it, add BEND 13 -2 > -2 3.7"));
    const Json j = chart::warningJson(b.warnings[0]);
    PC_CHECK(j["line"].asInt() == 7 && j["place"]["lane"].asString() == "LEAD" && j["place"]["song_bar"].asInt() == 1 && j["severity"].asString() == "warning" &&
             j["suggested"].asString() == "BEND 13 -2 > -2 3.7");
    // Held by a second bend (3.7 as suggested, 3.5 too) or by a DIP that starts where the bend ends.
    for (const char* held : {"BEND 13 -2 > -2 3.7", "BEND 13 -2 > -2 3.5", "DIP 13 -1 2"}) PC_CHECK(build(bendChart({"", bend, whole}, held)).silent());
    // A bend that ends at 0; a note that ends, or a next note that starts, with the bend.
    PC_CHECK(build(bendChart({"", "BEND 9 -2 > 0 4", whole})).silent());
    PC_CHECK(build(bendChart({"", bend, "1:12:A4:90"})).silent());
    for (int seed = 1; seed <= 5; ++seed)  // the random shift must not make a warning
        PC_CHECK(build(bendChart({"", bend, "1:12:A4:90 13:4:C5:90", 1, "", "SEED " + std::to_string(seed) + "\n"})).silent());
    // The pitch falls back a quarter of a step after the bend; 60 ticks of the note after that are named, 59 are not.
    PC_CHECK(build(bendChart({"", bend, "1:12.75:A4:90"})).warnings.size() == 1);
    PC_CHECK(build(bendChart({"", bend, "1:12.742:A4:90"})).silent());
    // A chord: the note that rings longest is named. Notes that another pattern took away ring no more.
    b = build(bendChart({"", bend, "1:14:A4:90 1:16:C5:90"}));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.find("but C5 rings to step 17.") != std::string::npos);
    b = build(head() + "PAT a LEAD\n" + bend + "\nN " + whole + "\nPAT o LEAD\nN 1:2:C5:90\nSECTION \"A\" bars=1\n1 a\n1 o over\n" + kEnd);
    PC_CHECK(b.silent());
    // The second section, played in two bars: the first place and how many.
    b = build(head() + "PAT a LEAD\n" + bend + "\nN " + whole + "\nPAT r LEAD\nN 1:4:C5:90\nSECTION \"I\" bars=1\n1 r\nSECTION \"V\" bars=3\n1 r\n2-3 a\n" + kEnd);
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].where == "LEAD, section \"V\" bar 2 (song bar 3), 2 places, line 6");

    // The suggestion is worked out for each note, and the chart with it is silent.
    struct Case {
        Bend chart;
        std::string want;  // "" when only the repaired chart counts
    };
    const std::vector<Case> cases = {
        {{"", bend, whole}, "BEND 13 -2 > -2 3.7"},
        {{"", "BEND 5 0 > 1 2", "1:8:A4:90"}, "BEND 7 1 > 1 1.7"},
        {{"", bend, "1:16:A4:90 15:2:C5:90"}, "BEND 13 -2 > -2 1.7"},                                         // the next note begins at step 15
        {{" late=50", bend, whole}, "BEND 13 -2 > -2 4"},                                                     // no further than the pattern
        {{" late=50", "BEND 5 0 > 1 2", "1:8:A4:90"}, "BEND 7 1 > 1 2.2"},                                    // half a step later
        {{" unit=2", "BEND 5 0 > -2 2", "1:8:A4:90"}, "BEND 7 -2 > -2 1.85"},                                 // steps of the pattern; 0.3 is of a sixteenth
        {{" unit=4", "BEND 3 0 > -2 1", "1:4:A4:90"}, "BEND 4 -2 > -2 0.92"},
        {{" unit=6", "BEND 1 0 > 1 1", "1:2:A4:90", 1, "", "", "6/8"}, "BEND 2 1 > 1 0.95"},
        {{" late=50", "BEND 5 0 > -2 4", "1:12:A4:90", 1, "", "", "6/8"}, "BEND 9 -2 > -2 4"},
        {{" late=50", "BEND 9 0 > -2 2", "1:12:A4:90"}, "BEND 11 -2 > -2 2.2"},
        {{"", "BEND 5 0 > 1 2", "2:8:A4:90", 1, "", "SWING 66\n"}, "BEND 7 1 > 1 3.01"},                         // the off-beat note comes 158 ticks after the beat, 0.317 of a step late
        {{"", "BEND 13 0 > -2 4", "13:8:A4:90", 2, kThree, ""}, "BEND 2:1 -2 > -2 3.7"},                      // the bend ends on the bar line
        {{"", "BEND 13 0 > -2 4", "13:8:A4:90", 2, "", ""}, "after a line BAR 2: BEND 1 -2 > -2 3.7"},
    };
    for (const auto& c : cases) {
        bool ok = false;
        const std::string got = suggested(c.chart, ok);
        PC_CHECK(ok);
        if (got != c.want) std::printf("  suggested '%s', wanted '%s'\n", got.c_str(), c.want.c_str());
        PC_CHECK(got == c.want);
        PC_CHECK(build(bendChart(c.chart, got)).silent());
    }
    b = build(bendChart({"", "BEND 13 0 > -2 4", "13:8:A4:90", 2, kThree, ""}));
    PC_CHECK(b.line(0, "warning chart.bend.falls_back: LEAD, section \"A\" bar 2 (song bar 2), line 8: the bend to -2 falls back to 0 at step 1 of the "
                       "pattern's bar 2, but A4 rings to step 5 of the pattern's bar 2. To hold it, add BEND 2:1 -2 > -2 3.7"));
    // Every step in the message is a step of the pattern, as in the BEND line.
    b = build(bendChart({" unit=4", "BEND 3 0 > -2 1", "1:4:A4:90"}));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.find("falls back to 0 at step 4, but A4 rings to step 5. To hold it, add BEND 4 -2 > -2 0.92") != std::string::npos);
    // A note that rings past its pattern: no bend of the pattern can hold it, so no bend is suggested, and the text says what helps.
    b = build(bendChart({"", bend, "1:20:A4:90"}));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.find(" No bend in this pattern can hold it. End the note with the pattern, or make the pattern "
                                                                 "longer.") != std::string::npos && b.warnings[0].message.find("add BEND") == std::string::npos);
    bool ok = false;
    const Bend longer{"", bend, "1:20:A4:90", 2};  // the text's second advice: in a pattern of two bars there is a bend that holds it
    const std::string held = suggested(longer, ok);
    PC_CHECK(ok && held == "BEND 13 -2 > -2 7.7" && build(bendChart(longer, held)).silent());
    PC_CHECK(suggested({"", bend, "1:20:A4:90"}, ok).empty() && ok);
    PC_CHECK(suggested({"", "BEND 13 0 > -2 4", "1:20:A4:90"}, ok).empty() && ok);
    return 0;
}

// ---------------- mutes ----------------

int muteMoreLanes() {
    const std::string kit = "PAT k KIT\nkick x...x...x...x...\n", shaker = "PAT s PERC\nshaker x.x.x.x.x.x.x.x.\n";
    const auto chartOf = [&](const std::string& patterns, const std::string& uses, const std::string& mute) {
        return head() + patterns + "SECTION \"A\" bars=2\n1-2 " + uses + "\n" + mute + "\n" + kEnd;
    };
    auto b = build(chartOf(kit + shaker, "k, s", "2 mute KIT"));
    PC_CHECK(b.ok && b.warnings.size() == 1);
    PC_CHECK(b.line(0, "warning chart.mute.more_lanes: section \"A\" bar 2 (song bar 2), line 11: mute KIT also silences PERC (8 notes). To keep them, name "
                       "the drum lanes in place of KIT"));
    const Json j = chart::warningJson(b.warnings[0]);
    PC_CHECK(j["line"].asInt() == 11 && j["place"]["lane"].asString() == "PERC" && j["place"]["section_bar"].asInt() == 2 && j["place"]["places"].asInt() == 1 &&
             j["lanes"].asArray().size() == 1 && j["lanes"].asArray()[0]["lane"].asString() == "PERC" && j["lanes"].asArray()[0]["notes"].asInt() == 8);
    // Meant: the lane is named, everything is muted, only named lanes are.
    for (const char* mute : {"2 mute KIT PERC", "2 mute ALL", "2 mute KICK SNARE", "2 mute PERC"}) PC_CHECK(build(chartOf(kit + shaker, "k, s", mute)).silent());
    // No shaker in the muted steps; no shaker at all.
    PC_CHECK(build(chartOf(kit + "PAT s PERC\nshaker x...............\n", "k, s", "2:5-16 mute KIT")).silent());
    PC_CHECK(build(chartOf(kit, "k", "2 mute KIT")).silent());
    // A conga in the KIT pattern belongs to it; one with a pattern of its own does not.
    PC_CHECK(build(chartOf("PAT k KIT\nkick x...x...x...x...\nconga ..x...x...x...x.\n", "k", "2 mute KIT")).silent());
    b = build(chartOf(kit + "PAT c CONGA\nconga ..x...x...x...x.\n", "k, c", "2 mute KIT"));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.find("silences CONGA (4 notes)") != std::string::npos);
    // Each note of a chord counts.
    b = build(chartOf(kit + "PAT e EP\nN 1:4:[C4 E4 G4]:90\n", "k, e", "1-2 PERC from EP\n2 mute KIT"));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.find("silences PERC (3 notes)") != std::string::npos);
    // Two mutes of one bar: a note counts for the first that takes it, so the second line says nothing.
    b = build(chartOf(kit + shaker, "k, s", "2 mute KIT\n2 mute KIT"));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].place.line == 11);
    b = build(chartOf(kit + shaker, "k, s", "2:1-8 mute KIT\n2 mute KIT"));
    PC_CHECK(b.warnings.size() == 2 && b.warnings[0].message.find("PERC (4 notes)") != std::string::npos && b.warnings[1].message.find("PERC (4 notes)") != std::string::npos);
    // Two lanes, in track order.
    b = build(chartOf(kit + shaker + "PAT c CONGA\nconga ..x...x...x...x.\n", "k, s, c", "2 mute KIT"));
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.rfind("mute KIT also silences CONGA (4 notes), PERC (8 notes). To keep them,", 0) == 0);
    // A TAKE on the lane plays all the same, so the lane is not among the silenced.
    PC_CHECK(build(chartOf(kit + shaker, "k, s", "2 mute KIT\nTAKE PERC 1920 120 70 90")).silent());
    // Industrial: toms with a pattern of their own.
    b = build(chartOf(kit + "PAT t TOMS\ntom1 x...x...........\n", "k, t", "2 mute KIT"), chart::Dialect::Industrial);
    PC_CHECK(b.warnings.size() == 1 && b.warnings[0].message.find("silences TOMS (2 notes)") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4575_chart_places_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (wanted == "control_place") failed = controlPlace();
    else if (wanted == "bend_falls_back") failed = bendFallsBack();
    else if (wanted == "mute_more_lanes") failed = muteMoreLanes();
    else std::printf("mg4575_chart_places_check: unknown case '%s'\n", wanted.c_str());
    if (failed == 0) std::printf("mg4575_chart_places_check %s: OK\n", wanted.c_str());
    return failed;
}
