// MG-2634 (backlog.r8_361, extends MG-669) Qt-free checks of the screen, part 2, through the person's way: `studio screen`
// in process (mg_studio_cli), on a song file and a references manifest written here (original synthetic material).
//   scope        AC-2: a 32-bar song with lead and bass tracks; the reference phrase sits in lead bars 9-12 only. Scope
//                "lead, bars 9-12" is a hit, "bass" and "bars 1-8" are clear, each report names its scope; malformed bars
//                and a first bar after the last are usage errors (exit 2, studio.usage.bars), bars outside the song and an
//                unknown track are validation errors (exit 5, as every studio.validation.* error) and screen nothing; without --bars no `scope` key. Planted:
//                a report that keeps a hit found outside its scope is rejected by the scope checker.
//   uncertainty  AC-5: with --uncertainty every published rate has a 95% Wilson interval; the combined mode's false hits
//                9/100 give 0.0481..0.1623 to 1e-3; every interval equals the formula to 1e-9; 0/n and n/n stay in [0, 1];
//                without it the error_rates block has no interval. Planted: an interval whose low end is above its rate is
//                rejected by the interval checker.
//   conflict     AC-1: with --compare-detectors each reference gets every subsystem's own verdict; an exact copy is a match
//                everywhere with no conflict; the same notes with a changed rhythm are a conflict (top-line screen and the
//                guard's 16-note run on the no-match side, the contour representation on the match side); unrelated music
//                has no match; an exact copy of an 8-note reference leaves the guard's run unknown, on neither side.
//   terms        AC-3: the studio command's summary and report, the score.screen description and report, and the bundle's
//                originality_screen.json carry the statement and detector (reports) or say near-literal and not a
//                judgement (descriptions), and none uses a claiming word; the studio page (originality_panel.cpp, read
//                as source text from the third argument) shows the report's statement and uses no claiming word.
//   planted      planted faults 1, 2, 4 and 5 (conflict dropped, unknown counted as no_match, statement removed, a
//                claiming word added), each rejected by its checker; 3 and 6 are in the scope and uncertainty modes.
// Usage: screen_part2_check scope|uncertainty|conflict|terms|planted WORKDIR ; prints "screen_part2_check <mode>: OK".
#include "mg_test_main.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/detector_comparison.h"
#include "midigenesis/analysis/originality_error_rates.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/tool_registry.h"
#include "../support/mcp_workspace_fixture.h"
#include "studio_core.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;
namespace st = mg::studio;

const std::vector<int> kPhrase = {60, 62, 64, 65, 67, 65, 64, 62, 60, 67, 72, 71, 69, 67, 65, 64};  // 16 quarter notes = 4 bars

Track trackOf(const std::string& name, TrackRole role, const std::vector<int>& pitches, StableId& id) {
    Track t;
    t.id = static_cast<int>(id++);  // track and note ids share one id space (score.duplicate_id)
    t.name = name;
    t.role = role;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = id++;
        n.start = static_cast<Tick>(i) * 480;
        n.duration = 480;
        n.pitch = pitches[i];
        t.notes.push_back(n);
    }
    return t;
}

bool saveSong(const fs::path& file) {
    std::vector<int> lead(128, 72);  // one held pitch: interval 0 only, never in the phrase
    for (std::size_t i = 0; i < kPhrase.size(); ++i) lead[32 + i] = kPhrase[i];  // bars 9-12
    std::vector<int> bass;
    for (int i = 0; i < 128; ++i) bass.push_back(i % 2 ? 43 : 36);  // +7 / -7 alternating
    Composition c;
    c.title = "scope";
    c.key = KeySignature{0, "major"};
    StableId id = 10;
    c.tracks.push_back(trackOf("lead", TrackRole::Lead, lead, id));
    c.tracks.push_back(trackOf("bass", TrackRole::Bass, bass, id));
    c.nextId = id;
    return saveProject(file.string(), c).ok();
}

bool saveReference(const fs::path& file) {
    Composition c;
    c.title = "phrase";
    StableId id = 10;
    c.tracks.push_back(trackOf("LINE", TrackRole::Lead, kPhrase, id));
    c.nextId = id;
    return saveProject(file.string(), c).ok();
}

void writeManifest(const fs::path& file) {
    Json src = Json(JsonObject{{"label", Json("phrase")}, {"provenance", Json("original")}, {"file", Json("phrase.mgproj")}});
    Json m = Json::object();
    m["schema"] = "midigenesis.screen_references/1";
    m["sources"] = Json(JsonArray{src});
    std::ofstream(file, std::ios::binary) << m.dump();
}

struct Reply {
    int code = -1;
    Json json;
};
Reply screen(const fs::path& dir, const std::vector<std::string>& extra) {
    std::vector<std::string> args = {"studio", "screen", "--references", (dir / "refs.json").string(), "--score", (dir / "song.mgproj").string(),
                                     "--clock", "2026-01-01T00:00:00Z", "--seed", "1", "--json"};
    args.insert(args.end(), extra.begin(), extra.end());
    std::ostringstream out, err;
    std::istringstream in;
    st::Host h;
    h.program = "screen_part2_check";
    Reply r;
    r.code = st::run(args, h, out, err, in, st::builtinRegistry());
    auto j = Json::parse(out.str());
    if (j.ok()) r.json = j.value();
    return r;
}

// The scope checker: the report names the scope asked for, and a hit is only reported when its matches lie inside it.
std::string scopeDefects(const Json& report, const std::string& tracks, int first, int last, const std::string& outcome) {
    if (report["outcome"].asString() != outcome) return "outcome " + report["outcome"].asString() + ", want " + outcome;
    const Json& s = report["scope"];
    if (!s.isObject()) return "no scope";
    if (s["bars"].dump() != "[" + std::to_string(first) + "," + std::to_string(last) + "]") return "bars " + s["bars"].dump();
    std::string named;
    for (const auto& t : s["tracks"].asArray()) named += (named.empty() ? "" : ",") + t.asString();
    if (named != tracks) return "tracks " + named;
    return "";
}

std::string errorCode(const Reply& r) { return r.json["error"]["code"].asString(); }

int scopeMode(const fs::path& dir) {
    CHECK(saveSong(dir / "song.mgproj") && saveReference(dir / "phrase.mgproj"));
    writeManifest(dir / "refs.json");
    const Reply whole = screen(dir, {});
    CHECK(whole.code == 0 && whole.json["result"]["outcome"].asString() == "hit");
    CHECK(!whole.json["result"].contains("scope"));  // FR-006: no key without the request
    const Reply lead = screen(dir, {"--tracks", "lead", "--bars", "9-12"});
    CHECK(lead.code == 0);
    std::string why = scopeDefects(lead.json["result"], "lead", 9, 12, "hit");
    if (!why.empty()) std::fprintf(stderr, "lead, bars 9-12: %s\n", why.c_str());
    CHECK(why.empty());
    const Reply bass = screen(dir, {"--tracks", "bass", "--bars", "1-32"});
    CHECK(bass.code == 0 && scopeDefects(bass.json["result"], "bass", 1, 32, "clear").empty());
    const Reply early = screen(dir, {"--bars", "1-8"});
    CHECK(early.code == 0 && scopeDefects(early.json["result"], "", 1, 8, "clear").empty());
    // Planted: the whole-song hit relabelled as the "bars 1-8" scope must be rejected.
    Json planted = whole.json["result"];
    planted["scope"] = early.json["result"]["scope"];
    CHECK(!scopeDefects(planted, "", 1, 8, "clear").empty());
    // Refusals, each screening nothing.
    for (const char* bad : {"9", "9-", "a-b", "0-4", "12-9"}) {
        const Reply r = screen(dir, {"--bars", bad});
        CHECK(r.code == 2 && errorCode(r) == "studio.usage.bars");
    }
    const Reply outside = screen(dir, {"--bars", "40-50"});
    CHECK(outside.code == 5 && errorCode(outside) == "studio.validation.source");
    CHECK(outside.json["error"]["message"].asString().find("[screen.scope]") != std::string::npos);
    const Reply nope = screen(dir, {"--tracks", "nope", "--bars", "1-4"});
    CHECK(nope.code == 5 && errorCode(nope) == "studio.validation.source");
    return 0;
}

const double kZ = 1.959963984540054;
bool wilsonMatches(const Json& rate) {
    const double n = rate["of"].asDouble(), k = rate["count"].asDouble();
    if (n <= 0) return false;
    const double p = k / n, z2 = kZ * kZ, d = 1 + z2 / n;
    const double centre = (p + z2 / (2 * n)) / d, half = kZ * std::sqrt(p * (1 - p) / n + z2 / (4 * n * n)) / d;
    return std::fabs(rate["rate"].asDouble() - p) < 1e-9 && std::fabs(rate["low"].asDouble() - (centre - half)) < 1e-9 &&
           std::fabs(rate["high"].asDouble() - (centre + half)) < 1e-9 && rate["level"].asDouble() == 0.95 && rate["rule"].asString() == "wilson";
}
// The interval checker: 0 <= low <= rate <= high <= 1 and the Wilson formula.
bool intervalOk(const Json& rate) {
    const double low = rate["low"].asDouble(), r = rate["rate"].asDouble(), high = rate["high"].asDouble();
    return 0.0 <= low && low <= r && r <= high && high <= 1.0 && wilsonMatches(rate);
}

int uncertaintyMode(const fs::path& dir) {
    using analysis::ScreenMode;
    for (ScreenMode m : {ScreenMode::Top, ScreenMode::AllVoice, ScreenMode::Combined}) {
        const Json plain = analysis::errorRatesJson(m, analysis::kScreenDefaultThreshold);
        CHECK(!plain["false_hits"].contains("low") && !plain["misses"].contains("rate"));
        const Json with = analysis::errorRatesJson(m, analysis::kScreenDefaultThreshold, true);
        CHECK(intervalOk(with["false_hits"]) && intervalOk(with["misses"]));
        // Apart from the interval fields the block is the same.
        Json stripped = with;
        for (const char* k : {"false_hits", "misses"})
            for (const char* f : {"rate", "low", "high", "level", "rule"}) stripped[k].mutObject().erase(f);
        CHECK(stripped.dump() == plain.dump());
    }
    const Json combined = analysis::errorRatesJson(ScreenMode::Combined, analysis::kScreenDefaultThreshold, true)["false_hits"];
    CHECK(combined["count"].asInt() == 9 && combined["of"].asInt() == 100);
    CHECK(std::fabs(combined["low"].asDouble() - 0.0481) < 1e-3 && std::fabs(combined["high"].asDouble() - 0.1623) < 1e-3);
    for (int k : {0, 100}) {
        const Json edge = analysis::wilsonIntervalJson(k, 100);
        if (!intervalOk(edge)) std::fprintf(stderr, "edge %d/100: %s\n", k, edge.dump().c_str());
        CHECK(intervalOk(edge));
    }
    Json planted = combined;
    planted["low"] = 0.2;  // low end above the rate
    CHECK(!intervalOk(planted));
    // The person's way: the CLI report carries the interval only on request.
    CHECK(saveSong(dir / "song.mgproj") && saveReference(dir / "phrase.mgproj"));
    writeManifest(dir / "refs.json");
    const Reply plain = screen(dir, {});
    const Reply with = screen(dir, {"--uncertainty"});
    CHECK(plain.code == 0 && with.code == 0);
    CHECK(!plain.json["result"]["error_rates"]["false_hits"].contains("low"));
    CHECK(intervalOk(with.json["result"]["error_rates"]["false_hits"]) && intervalOk(with.json["result"]["error_rates"]["misses"]));
    return 0;
}

// ---------------- AC-1: the detector comparison ----------------

// A one-track song of the given pitches; `lengths` (cycled) gives each note's length and the gap to the next onset.
bool saveLine(const fs::path& file, const std::string& title, const std::vector<int>& pitches, const std::vector<Tick>& lengths) {
    Composition c;
    c.title = title;
    c.key = KeySignature{0, "major"};
    StableId id = 10;
    Track t = trackOf("lead", TrackRole::Lead, pitches, id);
    Tick at = 0;
    for (std::size_t i = 0; i < t.notes.size(); ++i) {
        t.notes[i].start = at;
        t.notes[i].duration = lengths[i % lengths.size()];
        at += t.notes[i].duration;
    }
    c.tracks.push_back(std::move(t));
    c.nextId = id;
    return saveProject(file.string(), c).ok();
}

Reply screenOf(const fs::path& dir, const std::string& song, const std::string& refs, const std::vector<std::string>& extra) {
    std::vector<std::string> args = {"studio", "screen", "--references", (dir / refs).string(), "--score", (dir / song).string(),
                                     "--clock", "2026-01-01T00:00:00Z", "--seed", "1", "--json"};
    args.insert(args.end(), extra.begin(), extra.end());
    std::ostringstream out, err;
    std::istringstream in;
    st::Host h;
    h.program = "screen_part2_check";
    Reply r;
    r.code = st::run(args, h, out, err, in, st::builtinRegistry());
    auto j = Json::parse(out.str());
    if (j.ok()) r.json = j.value();
    return r;
}

void writeManifestOf(const fs::path& file, const std::string& refFile) {
    Json src = Json(JsonObject{{"label", Json("phrase")}, {"provenance", Json("original")}, {"file", Json(refFile)}});
    Json m = Json::object();
    m["schema"] = "midigenesis.screen_references/1";
    m["sources"] = Json(JsonArray{src});
    std::ofstream(file, std::ios::binary) << m.dump();
}

// The conflict checker: each entry's sides and conflict flag recomputed from its verdicts (unknown and not_applicable on
// neither side), the factory likeness not applicable, every verdict one of the four words. Empty = sound.
std::string comparisonDefects(const Json& block) {
    if (!block.isObject() || !block["entries"].isArray() || block["entries"].asArray().empty()) return "no entries";
    for (const auto& e : block["entries"].asArray()) {
        std::string ms, ns;
        bool factory = false;
        for (const auto& v : e["verdicts"].asArray()) {
            const std::string w = v["verdict"].asString(), s = v["subsystem"].asString();
            if (w != "match" && w != "no_match" && w != "unknown" && w != "not_applicable") return s + ": verdict " + w;
            if (w == "match") ms += s + ",";
            if (w == "no_match") ns += s + ",";
            if (s == "factory_likeness") factory = w == "not_applicable" && !v["reason"].asString().empty();
            if ((w == "unknown" || w == "not_applicable") && v["reason"].asString().empty()) return s + ": no reason";
        }
        if (!factory) return "factory likeness not listed as not applicable";
        std::string gotM, gotN;
        for (const auto& x : e["match_side"].asArray()) gotM += x.asString() + ",";
        for (const auto& x : e["no_match_side"].asArray()) gotN += x.asString() + ",";
        if (gotM != ms) return "match side " + gotM + ", verdicts say " + ms;
        if (gotN != ns) return "no-match side " + gotN + ", verdicts say " + ns;
        if (e["conflict"].asBool() != (!ms.empty() && !ns.empty())) return "conflict flag " + e["conflict"].dump();
    }
    return "";
}

std::string verdictOf(const Json& block, const std::string& subsystem) {
    for (const auto& v : block["entries"].asArray().front()["verdicts"].asArray())
        if (v["subsystem"].asString() == subsystem) return v["verdict"].asString();
    return "absent";
}

bool onSide(const Json& block, const char* side, const std::string& subsystem) {
    for (const auto& x : block["entries"].asArray().front()[side].asArray())
        if (x.asString() == subsystem) return true;
    return false;
}

int conflictMode(const fs::path& dir) {
    const std::vector<Tick> even = {480};
    const std::vector<Tick> swung = {720, 240};  // the same notes with a changed rhythm
    std::vector<int> unrelated;
    for (int i = 0; i < 16; ++i) unrelated.push_back(i % 2 ? 50 : 53);
    const std::vector<int> shortPhrase(kPhrase.begin(), kPhrase.begin() + 8);
    CHECK(saveLine(dir / "phrase.mgproj", "phrase", kPhrase, even) && saveLine(dir / "short.mgproj", "short", shortPhrase, even));
    CHECK(saveLine(dir / "exact.mgproj", "exact", kPhrase, even) && saveLine(dir / "swung.mgproj", "swung", kPhrase, swung));
    CHECK(saveLine(dir / "unrelated.mgproj", "unrelated", unrelated, even) && saveLine(dir / "short-copy.mgproj", "short copy", shortPhrase, even));
    writeManifestOf(dir / "refs.json", "phrase.mgproj");
    writeManifestOf(dir / "short-refs.json", "short.mgproj");

    // Without the request: no key (FR-006).
    const Reply plain = screenOf(dir, "exact.mgproj", "refs.json", {});
    CHECK(plain.code == 0 && !plain.json["result"].contains("detector_comparison"));
    auto compare = [&](const std::string& song, const std::string& refs) {
        const Reply r = screenOf(dir, song, refs, {"--compare-detectors"});
        if (r.code != 0) std::fprintf(stderr, "%s: exit %d %s\n", song.c_str(), r.code, r.json.dump().c_str());
        return r.json["result"]["detector_comparison"];
    };
    // 1. The exact copy: every compared subsystem says match, no conflict.
    const Json exact = compare("exact.mgproj", "refs.json");
    std::string why = comparisonDefects(exact);
    if (!why.empty()) std::fprintf(stderr, "exact: %s\n%s\n", why.c_str(), exact.dump().c_str());
    CHECK(why.empty());
    CHECK(!exact["entries"].asArray().front()["conflict"].asBool());
    CHECK(exact["entries"].asArray().front()["no_match_side"].asArray().empty());
    for (const char* s : {"near_literal_screen.top", "invariant_fingerprint", "representation.interval", "reference_guard.note_run"})
        CHECK(verdictOf(exact, s) == "match");
    // 2. The changed rhythm: a conflict, the top-line screen and the guard's run on the no-match side, the interval
    //    representation on the match side.
    const Json swungJ = compare("swung.mgproj", "refs.json");
    why = comparisonDefects(swungJ);
    if (!why.empty() || !swungJ["entries"].asArray().front()["conflict"].asBool())
        std::fprintf(stderr, "swung: %s\n%s\n", why.c_str(), swungJ.dump().c_str());
    CHECK(why.empty() && swungJ["entries"].asArray().front()["conflict"].asBool());
    CHECK(onSide(swungJ, "no_match_side", "near_literal_screen.top") && onSide(swungJ, "no_match_side", "reference_guard.note_run"));
    CHECK(onSide(swungJ, "match_side", "representation.contour"));  // the contour ignores rhythm; the interval steps do not
    // 3. Unrelated music: nothing says match, no conflict.
    const Json other = compare("unrelated.mgproj", "refs.json");
    why = comparisonDefects(other);
    if (!why.empty()) std::fprintf(stderr, "unrelated: %s\n%s\n", why.c_str(), other.dump().c_str());
    CHECK(why.empty() && !other["entries"].asArray().front()["conflict"].asBool());
    CHECK(other["entries"].asArray().front()["match_side"].asArray().empty());
    // 4. An exact copy of an 8-note reference: the guard's 16-note run is unknown and takes no side, so no conflict.
    const Json shortJ = compare("short-copy.mgproj", "short-refs.json");
    why = comparisonDefects(shortJ);
    if (!why.empty() || shortJ["entries"].asArray().front()["conflict"].asBool())
        std::fprintf(stderr, "short: %s\n%s\n", why.c_str(), shortJ.dump().c_str());
    CHECK(why.empty() && !shortJ["entries"].asArray().front()["conflict"].asBool());
    CHECK(verdictOf(shortJ, "reference_guard.note_run") == "unknown");
    std::printf("conflict: exact, changed rhythm (conflict), unrelated and short reference as expected\n");
    return 0;
}

// ---------------- AC-3: every surface says what the screen is and is not ----------------

const char* kClaimingWords[] = {"plagiarism-free", "plagiarism free", "safe to release", "legally", "cleared",
                                "guaranteed original", "copyright-free", "no infringement"};

std::string lowerOf(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

// The surface checker. A report or bundle file must carry kScreenStatement and name the detector; a description must
// say "near-literal" and "not a judgement"; none may use a claiming word. Empty = sound.
std::string surfaceDefects(const std::string& name, const std::string& text, bool report) {
    const std::string low = lowerOf(text);
    for (const char* w : kClaimingWords)
        if (low.find(w) != std::string::npos) return name + " uses the claiming words '" + w + "'";
    if (report) {
        if (text.find(analysis::kScreenStatement) == std::string::npos) return name + " lacks the screen statement";
        if (text.find(analysis::kScreenDetectorName) == std::string::npos) return name + " does not name the detector";
    } else {
        if (low.find("near-literal") == std::string::npos) return name + " does not say near-literal";
        if (low.find("not a judgement") == std::string::npos) return name + " does not say it is not a judgement";
    }
    return "";
}

struct Surface {
    std::string name;
    std::string text;
    bool report = false;
};

std::string readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

fs::path gSource;  // the source tree (third argument), for the studio page's text and the assistant's song

int collectSurfaces(const fs::path& dir, std::vector<Surface>& out) {
    fs::create_directories(dir);
    CHECK(saveSong(dir / "song.mgproj") && saveReference(dir / "phrase.mgproj"));
    writeManifest(dir / "refs.json");
    // The studio command's catalog entry and its report.
    for (const auto& row : st::builtinRegistry().rows())
        if (row.name == "screen") out.push_back({"studio screen summary", row.summary, false});
    const Reply r = screen(dir, {});
    CHECK(r.code == 0);
    out.push_back({"studio screen report", r.json["result"].dump(), true});
    // The assistant tool's description.
    const mcp::ToolRegistry registry = mcp::builtinRegistry();
    const auto* spec = registry.find("score.screen");
    CHECK(spec);
    out.push_back({"score.screen description", spec->description, false});
    // The bundle's file, written as the studio window's bundle does.
    const fs::path bundle = dir / "bundle";
    fs::create_directories(bundle);
    std::vector<std::string> args = {"studio", "export", "--input", (dir / "song.mgproj").string(), "--format", "package",
                                     "--originality-screen", "--out", bundle.string(), "--clock", "2026-01-01T00:00:00Z", "--json"};
    std::ostringstream o, e;
    std::istringstream in;
    st::Host h;
    h.program = "screen_part2_check";
    const int code = st::run(args, h, o, e, in, st::builtinRegistry());
    if (code != 0) std::fprintf(stderr, "export: exit %d %s %s\n", code, o.str().c_str(), e.str().c_str());
    CHECK(code == 0);
    std::string file;
    for (const auto& f : fs::recursive_directory_iterator(bundle))
        if (f.path().filename() == "originality_screen.json") file = readAll(f.path());
    CHECK(!file.empty());
    out.push_back({"bundle originality_screen.json", file, true});
    // The report that the assistant tool gives.
    mgtest::McpWorkspaceFixture tool({{"song.mgl", readAll(gSource / "tests/fixtures/r6_screen/song.mgl")}});
    const auto opened = tool.open("song.mgl");
    Json notes = Json::array();
    for (int i = 0; i < 8; ++i)
        notes.push(mgtest::args({{"pitch", Json(60 + i)}, {"start", Json(i * 480)}, {"duration", Json(480)}}));
    const auto answer = tool.call("score.screen",
                                  mgtest::args({{"session_id", Json(opened.session)}, {"project_id", Json(opened.project)},
                                                {"references", Json(JsonArray{mgtest::args({{"label", Json("scale")}, {"provenance", Json("original")}, {"notes", notes}})})}}));
    CHECK(!answer.isError && answer.structured["screen"].isObject());
    out.push_back({"score.screen report", answer.structured["screen"].dump(), true});
    return 0;
}

int termsMode(const fs::path& dir) {
    std::vector<Surface> surfaces;
    if (collectSurfaces(dir, surfaces) != 0) return 1;
    CHECK(surfaces.size() == 5);
    // The studio page (src/gui/originality_panel.cpp, read as text: no Qt linked) shows the report's statement and uses
    // no claiming word.
    const std::string panel = readAll(gSource / "src/gui/originality_panel.cpp");
    CHECK(!panel.empty() && panel.find("[\"statement\"]") != std::string::npos);
    for (const char* w : kClaimingWords) CHECK(lowerOf(panel).find(w) == std::string::npos);
    for (const auto& s : surfaces) {
        const std::string why = surfaceDefects(s.name, s.text, s.report);
        if (!why.empty()) std::fprintf(stderr, "%s\n", why.c_str());
        CHECK(why.empty());
    }
    std::printf("terms: %zu surfaces checked\n", surfaces.size());
    return 0;
}

// In-memory planted faults, each to be rejected by its checker.
int plantedMode(const fs::path& dir) {
    int rejected = 0;
    // The reports the faults start from.
    CHECK(saveLine(dir / "phrase.mgproj", "phrase", kPhrase, {480}) && saveLine(dir / "swung.mgproj", "swung", kPhrase, {720, 240}));
    CHECK(saveLine(dir / "short.mgproj", "short", std::vector<int>(kPhrase.begin(), kPhrase.begin() + 8), {480}));
    writeManifestOf(dir / "refs.json", "phrase.mgproj");
    writeManifestOf(dir / "short-refs.json", "short.mgproj");
    const Json swung = screenOf(dir, "swung.mgproj", "refs.json", {"--compare-detectors"}).json["result"]["detector_comparison"];
    const Json shortJ = screenOf(dir, "short.mgproj", "short-refs.json", {"--compare-detectors"}).json["result"]["detector_comparison"];
    CHECK(comparisonDefects(swung).empty() && comparisonDefects(shortJ).empty());
    // 1. The conflict flag dropped from a pair with one match and one no_match.
    Json p1 = swung;
    p1["entries"].mutArray().front()["conflict"] = false;
    if (!comparisonDefects(p1).empty()) ++rejected;
    // 2. An unknown verdict counted as no_match.
    Json p2 = shortJ;
    p2["entries"].mutArray().front()["no_match_side"].push(Json("reference_guard.note_run"));
    p2["entries"].mutArray().front()["conflict"] = true;
    if (!comparisonDefects(p2).empty()) ++rejected;
    // 4 and 5 on the surfaces.
    std::vector<Surface> surfaces;
    if (collectSurfaces(dir / "surfaces", surfaces) != 0) return 1;
    for (const auto& s : surfaces) CHECK(surfaceDefects(s.name, s.text, s.report).empty());
    Surface p4 = surfaces[1];
    const std::string stmt = analysis::kScreenStatement;
    p4.text.erase(p4.text.find(stmt), stmt.size());
    if (!surfaceDefects(p4.name, p4.text, p4.report).empty()) ++rejected;
    Surface p5 = surfaces[2];
    p5.text += " The song is plagiarism-free.";
    if (!surfaceDefects(p5.name, p5.text, p5.report).empty()) ++rejected;
    std::printf("planted: %d of 4 rejected\n", rejected);
    CHECK(rejected == 4);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(screen_part2_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: screen_part2_check scope|uncertainty|conflict|terms|planted WORKDIR\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path dir = fs::path(argv[2]);
    if (argc > 3) gSource = fs::path(argv[3]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    int rc = 2;
    if (mode == "scope") rc = scopeMode(dir);
    else if (mode == "conflict") rc = conflictMode(dir);
    else if (mode == "terms") rc = termsMode(dir);
    else if (mode == "planted") rc = plantedMode(dir);
    else if (mode == "uncertainty") rc = uncertaintyMode(dir);
    else std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    if (rc == 0) std::printf("screen_part2_check %s: OK\n", mode.c_str());
    return rc;
}
