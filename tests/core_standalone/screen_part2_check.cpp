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
// Usage: screen_part2_check scope|uncertainty WORKDIR ; prints "screen_part2_check <mode>: OK" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_error_rates.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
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
}  // namespace

MG_TEST_MAIN_ARGS(screen_part2_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: screen_part2_check scope|uncertainty WORKDIR\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path dir = fs::path(argv[2]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    int rc = 2;
    if (mode == "scope") rc = scopeMode(dir);
    else if (mode == "uncertainty") rc = uncertaintyMode(dir);
    else std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
    if (rc == 0) std::printf("screen_part2_check %s: OK\n", mode.c_str());
    return rc;
}
