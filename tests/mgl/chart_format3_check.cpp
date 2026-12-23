// MG-3620 step 2 (owner decision 126): CHART 3. Argument 1 is the fixture root (tests/fixtures). For each of the eight
// answers a version-3 fixture under chart_diag/v3/ shows the new meaning, and its twin without the `CHART 3` line keeps
// the version-1 meaning. Also: an edited lane-27 (FX) note keeps its key through chart-write and export. Reads only.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_writer.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_format3_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string twin(std::string text) {  // the same chart as version 1
    const auto at = text.find("CHART 3\n");
    if (at != std::string::npos) text.erase(at, 8);
    return text;
}

const BuiltLane* laneOf(const BuiltSong& s, const char* code) {
    for (const auto& l : s.lanes)
        if (l.info.code == code) return &l;
    return nullptr;
}

std::vector<int> ccTicks(const BuiltLane& l, int number) {
    std::vector<int> out;
    for (const auto& e : l.events)
        if (e.bytes.size() == 3 && (e.bytes[0] & 0xF0) == 0xB0 && e.bytes[1] == number) out.push_back(e.tick);
    return out;
}

bool hasCode(const ChartCheck& c, const char* code) {
    return std::any_of(c.findings.begin(), c.findings.end(), [&](const Diagnostic& d) { return d.code == code; });
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_format3_check, int argc, char** argv) {
    CK(argc >= 2);
    const fs::path dir = fs::path(argv[1]) / "chart_diag" / "v3";
    const auto load = [&](const char* name) { return slurp(dir / name); };

    // 1. controls name their place (bar:step)
    {
        const std::string t = load("funk.r1_place.mgchart");
        auto a = compileChart(t, Dialect::Funk);
        CK(a.ok() && a.value().doc.version == 3);
        CK(ccTicks(*laneOf(a.value().song, "EP"), 11).size() == 17);
        std::string plain = twin(t);
        plain.replace(plain.find("SWELL 1:1"), 9, "SWELL 1");
        auto b = compileChart(plain, Dialect::Funk);  // version 1: after the notes, never played
        CK(b.ok() && ccTicks(*laneOf(b.value().song, "EP"), 11).empty());
        CK(hasCode(checkChart(plain, Dialect::Funk), "chart.control.outside"));
    }
    // 2. @ lasts until the next @ in the pattern
    {
        const std::string t = load("funk.r2_velocity.mgchart");
        const ChartDocument a = readChart(t, Dialect::Funk), b = readChart(twin(t), Dialect::Funk);
        CK(a.patterns.size() == 1 && a.patterns[0].events.size() == 4 && b.patterns[0].events.size() == 4);
        CK(a.patterns[0].events[2].vel == 60 && a.patterns[0].events[3].vel == 60);
        CK(b.patterns[0].events[2].vel == 100 && b.patterns[0].events[3].vel == 100);
        CK(!hasCode(checkChart(t, Dialect::Funk), "chart.velocity.not_carried"));
        CK(hasCode(checkChart(twin(t), Dialect::Funk), "chart.velocity.not_carried"));
    }
    // 3. ' is honoured on G and S lines
    for (const char* name : {"funk.r3_short_g.mgchart", "funk.r3_short_s.mgchart"}) {
        const std::string t = load(name);
        const ChartDocument a = readChart(t, Dialect::Funk), b = readChart(twin(t), Dialect::Funk);
        int shortened = 0, kept = 0;
        for (const auto& e : a.patterns[0].events) (e.marks.find('\'') != std::string::npos ? shortened : kept) += 1;
        CK(shortened == 4 && kept == 4);
        for (const auto& e : a.patterns[0].events)
            if (e.marks.find('\'') != std::string::npos) CK(std::abs(e.length - 0.4) < 1e-9);
            else CK(std::abs(e.length - a.patterns[0].length) < 1e-9);
        for (const auto& e : b.patterns[0].events) CK(std::abs(e.length - b.patterns[0].length) < 1e-9);
        CK(compileChart(t, Dialect::Funk).value().smf != compileChart(twin(t), Dialect::Funk).value().smf);
    }
    // 4. ramps are cut at the pattern end
    {
        const std::string t = load("funk.r4_ramp.mgchart");
        auto a = compileChart(t, Dialect::Funk), b = compileChart(twin(t), Dialect::Funk);
        CK(a.ok() && b.ok());
        const auto ta = ccTicks(*laneOf(a.value().song, "LEAD"), 11), tb = ccTicks(*laneOf(b.value().song, "LEAD"), 11);
        CK(!ta.empty() && *std::max_element(ta.begin(), ta.end()) <= 3 * 1920);
        CK(*std::max_element(tb.begin(), tb.end()) > 3 * 1920);
        CK(a.value().song.timingRules == std::string(kTimingRulesV3) && b.value().song.timingRules == std::string(kTimingRules));
    }
    // 5. CLEAR keeps "to bar end", with a warning
    {
        const std::string t = load("funk.r5_clear.mgchart");
        const ChartCheck a = checkChart(t, Dialect::Funk), b = checkChart(twin(t), Dialect::Funk);
        CK(a.accepted && hasCode(a, "chart.clear.open_end") && !hasCode(b, "chart.clear.open_end"));
        CK(readChart(t, Dialect::Funk).patterns[1].events.size() == readChart(twin(t), Dialect::Funk).patterns[1].events.size());
    }
    // 6. one grammar: the funk-only forms work in industrial CHART 3 charts
    for (const char* name : {"industrial.r6_drum.mgchart", "industrial.r6_n.mgchart", "industrial.r6_mark.mgchart"}) {
        const std::string t = load(name);
        const ChartCheck a = checkChart(t, Dialect::Industrial), b = checkChart(twin(t), Dialect::Industrial);
        if (!a.accepted) std::printf("chart_format3_check: %s %s\n", name, firstErrorText(a).c_str());
        CK(a.accepted && !b.accepted && hasCode(b, "chart.dialect.funk_only"));
    }
    {
        const ChartDocument d = readChart(load("industrial.r6_drum.mgchart"), Dialect::Industrial);
        CK(d.patterns[0].events.size() == 4 && d.patterns[0].events[1].vel == dialectInfo(Dialect::Funk).drumLoud.at('O'));
        CK(readChart(load("industrial.r6_n.mgchart"), Dialect::Industrial).patterns[0].events[0].pitches.size() == 3);
    }
    // 7. a leading + is accepted everywhere
    {
        const std::string t = load("funk.r7_plus.mgchart");
        CK(checkChart(t, Dialect::Funk).accepted);
        const ChartCheck b = checkChart(twin(t), Dialect::Funk);
        CK(!b.accepted && hasCode(b, "chart.number.plus_sign"));
    }
    // 8. warnings never hold delivery; only errors do
    {
        const std::string t = load("funk.r8_warnings.mgchart");
        const ChartCheck c = checkChart(t, Dialect::Funk);
        CK(c.accepted && c.warnings > 0 && c.errors == 0 && hasCode(c, "chart.control.outside"));
        auto out = compileChart(t, Dialect::Funk);
        CK(out.ok() && !out.value().smf.empty());
        const Json j = checkJson(c);
        CK(j["rules"].asString() == kCheckRulesV3 && j["dialect_version"].asInt() == 3 && j["timing"].asString() == kTimingRulesV3);
    }
    // Lane 27 (funk FX) keeps its written key through chart-write and export (Music report, 2026-12-16).
    {
        const std::string base =
            "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT a FX\nM C4 4 r 12\nSECTION \"A\" bars=1\n1-1 a\nEND OF SONG\n";
        Json notes = Json::array();
        notes.push(Json(JsonObject{{"start", 0}, {"duration", 462}, {"pitch", 60}, {"velocity", 80}}));
        notes.push(Json(JsonObject{{"start", 960}, {"duration", 200}, {"pitch", 60}, {"velocity", 90}}));
        const Json request(JsonObject{{"dialect", "funk"}, {"lane", "FX"}, {"source", base}, {"source_sha256", sha256Hex(base)},
                                      {"section", 1}, {"notes", notes}});
        auto written = writeChart(request);
        if (!written.ok()) std::printf("chart_format3_check: chart-write %s\n", written.error().message.c_str());
        CK(written.ok());
        auto out = compileChart(written.value()["source"].asString(), Dialect::Funk);
        CK(out.ok());
        const BuiltLane* fx = laneOf(out.value().song, "FX");
        CK(fx && fx->notes.size() == 2 && fx->notes[0].pitch == 60 && fx->notes[1].pitch == 60);
    }
    // A same-pitch note that rings into the next section: an unchanged write of that section is the identity (Music
    // report, 107 BASS 6, 2026-12-16), and a TAKE note that a later note would cut is still refused.
    {
        const std::string base = "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT a BASS\nN 13:8:E1:100\n"
                                 "PAT b BASS\nN 1:2:E1:90 9:2:G1:90\nSECTION \"A\" bars=1\n1 a\nSECTION \"B\" bars=1\n1 b\nEND OF SONG\n";
        auto orig = compileChart(base, Dialect::Funk);
        CK(orig.ok());
        const Composition score = toComposition(orig.value().song, orig.value().doc);
        const auto lane = static_cast<std::size_t>(dialectInfo(Dialect::Funk).laneIndex("BASS"));
        Json notes = Json::array();
        bool rings = false;
        for (const auto& n : score.tracks[lane].notes) {
            if (n.start < 1920) {
                rings = rings || n.pitch == 28;
                continue;
            }
            notes.push(Json(JsonObject{{"start", static_cast<std::int64_t>(n.start - 1920)}, {"duration", static_cast<std::int64_t>(n.duration)},
                                       {"pitch", n.pitch}, {"velocity", n.velocity}}));
        }
        const auto& built = laneOf(orig.value().song, "BASS")->notes;
        CK(rings && built.front().start + built.front().length > 1920);  // the built note rings past the boundary
        const Json request(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", base}, {"source_sha256", sha256Hex(base)},
                                      {"section", 2}, {"notes", notes}});
        auto written = writeChart(request);
        if (!written.ok()) std::printf("chart_format3_check: round trip %s\n", written.error().message.c_str());
        CK(written.ok());
        auto again = compileChart(written.value()["source"].asString(), Dialect::Funk);
        CK(again.ok() && again.value().smf == orig.value().smf);
        // a real edit that lets the ringing neighbour sound longer (B's E1 moved later) changes section A and is refused
        Json moved = notes;
        Json shifted = Json::array();
        bool first = true;
        for (const auto& n : moved.asArray()) {
            Json m = n;
            if (first && n["pitch"].asInt() == 28) m["start"] = n["start"].asInt() + 280, first = false;
            shifted.push(m);
        }
        Json edit = request;
        edit["notes"] = shifted;
        CK(!writeChart(edit).ok());
        // The same chart from section A's side (014 BASS 3/7, 107 BASS 6): A's E1 is built past the boundary, so
        // preserve keeps it, but B's E1 trims it inside A, so extract lists it as editable. Unchanged extract and
        // write must not sound it twice.
        const Json ask(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", base}, {"section", 1},
                                  {"boundary_policy", "preserve"}});
        auto extracted = extractChart(ask);
        if (!extracted.ok()) std::printf("chart_format3_check: extract %s\n", extracted.error().message.c_str());
        CK(extracted.ok());
        Json edge = extracted.value()["request"];
        CK(edge["locked_notes"].asArray().empty() && edge["notes"].asArray().size() == 1);
        edge["source"] = base;
        auto edgeWritten = writeChart(edge);
        if (!edgeWritten.ok()) std::printf("chart_format3_check: edge round trip %s\n", edgeWritten.error().message.c_str());
        CK(edgeWritten.ok());
        auto edgeAgain = compileChart(edgeWritten.value()["source"].asString(), Dialect::Funk);
        CK(edgeAgain.ok() && edgeAgain.value().smf == orig.value().smf);
    }
    // MG-3695: CHART 3 warns on a SOUND or PROGRAM line (no MIDI effect); CHART 2 is unchanged; the MIDI never changes.
    {
        auto chartOf = [](const char* version, bool sound, bool program, const char* soundLine) {
            std::string t = "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nKEY C D E F G A B\n";
            t += std::string("CHART ") + version + "\n";
            if (sound) t += std::string(soundLine) + "\n";
            t += "PAT a EP\n";
            if (program) t += "PROGRAM 30\n";
            t += "M [C4 E4 G4] 16\nSECTION \"A\" bars=1\n1-1 a\nEND OF SONG\n";
            return t;
        };
        auto lines = [](const ChartCheck& c) {
            std::vector<int> v;
            for (const auto& d : c.findings)
                if (d.code == "chart.directive.no_effect") v.push_back(d.severity == Severity::Warning ? d.span.line : -1);
            return v;
        };
        const ChartCheck c3 = checkChart(chartOf("3", true, true, "SOUND EP 5 vol=100"), Dialect::Funk);
        CK(c3.accepted && c3.errors == 0 && (lines(c3) == std::vector<int>{6, 8}) && hasCode(c3, "chart.note.program"));
        CK(checkJson(c3)["rules"].asString() == std::string("mgchart-check/12"));
        const ChartCheck bad3 = checkChart(chartOf("3", true, false, "SOUND EP 200"), Dialect::Funk);
        CK(hasCode(bad3, "chart.range.value") && lines(bad3).empty());
        const ChartCheck c2 = checkChart(chartOf("2", true, true, "SOUND EP 5 vol=100"), Dialect::Funk);
        CK(c2.accepted && lines(c2).empty() && hasCode(c2, "chart.note.program"));
        CK(checkJson(c2)["rules"].asString() == std::string("mgchart-check/11"));
        for (const char* v : {"2", "3"}) {
            auto with = compileChart(chartOf(v, true, true, "SOUND EP 5 vol=100"), Dialect::Funk);
            auto without = compileChart(chartOf(v, false, false, ""), Dialect::Funk);
            CK(with.ok() && without.ok() && !with.value().smf.empty() && with.value().smf == without.value().smf);
        }
    }
    std::printf("chart_format3_check: OK\n");
    return 0;
}
