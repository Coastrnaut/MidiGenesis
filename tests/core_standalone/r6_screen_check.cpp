// MG-669 (R6-008) core.r6_screen: Qt-free check of the near-literal screen report (midigenesis/analysis/
// originality_screen.h) on planted melodies built here: every report names the detector and its version, the threshold
// with its status and every source with its label and provenance; identical input is a hit with overlap 1, a +5
// transposed copy is a hit with overlap 1 (documented transposition rule), unrelated material is clear; no sources is
// not_screened; a caller threshold is caller_set; unapproved provenance, empty/duplicate/long labels, a bad threshold
// and more than 64 sources are refused; drum tracks and lines under 7 notes are not screened; the dump is
// deterministic; the bundle export writes originality_screen.json only when asked. Usage: r6_screen_check <work dir>.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/export/package.h"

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

const std::vector<int> kPitches = {72, 74, 76, 79, 81, 79, 76, 74, 72, 76, 74, 72};
const std::vector<Tick> kDurations = {240, 240, 480, 240, 240, 480, 480, 240, 240, 240, 240, 480};

Track lineTrack(const std::string& name, TrackRole role, const std::vector<int>& pitches, const std::vector<Tick>& durations, int shift = 0) {
    Track t;
    t.name = name;
    t.role = role;
    Tick at = 0;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = static_cast<StableId>(i + 1);
        n.start = at;
        n.duration = durations[i % durations.size()];
        n.pitch = pitches[i] + shift;
        t.notes.push_back(n);
        at += n.duration;
    }
    return t;
}

Composition song(int shift = 0) {
    Composition c;
    c.title = "screen";
    c.tracks.push_back(lineTrack("lead", TrackRole::Lead, kPitches, kDurations, shift));
    c.tracks.push_back(lineTrack("kit", TrackRole::Drums, kPitches, kDurations));  // never screened
    return c;
}

analysis::ScreenSource source(const std::string& label, const std::string& provenance, const Composition& c) {
    return {label, provenance, Json(), analysis::screenLinesOf(c), std::nullopt};
}

bool alwaysPresent(const Json& r) {
    if (r["schema"].asString() != analysis::kScreenSchema || r["kind"].asString() != "near_literal_screen") return false;
    if (r["detector"]["name"].asString() != "near_literal_ngram" || r["detector"]["version"].asString() != "mg-085/1") return false;
    if (!r["threshold"]["value"].isNumber() || r["threshold"]["status"].asString().empty()) return false;
    if (r["statement"].asString() != analysis::kScreenStatement || r["disclaimer"].asString().empty()) return false;
    if (r["detector"]["transposition"].asString() != "invariant" || r["detector"]["transposition_rule"].asString().empty()) return false;
    for (const auto& s : r["sources"].asArray())
        if (s["label"].asString().empty() || s["provenance"].asString().empty()) return false;
    return true;
}

int run(const fs::path& work) {
    const Composition c = song();
    // Line reduction: one pitched line (the drum track is skipped), 12 notes, 6 n-grams.
    const auto lines = analysis::screenLinesOf(c);
    CHECK(lines.size() == 1 && lines[0].track == "lead" && lines[0].melody.size() == 12);

    // Identical, transposed and unrelated sources in one screen.
    Composition unrelated;
    unrelated.tracks.push_back(lineTrack("lead", TrackRole::Lead, {60, 64, 67, 72, 67, 64, 60, 64, 67, 72, 67, 64}, {480}));
    std::vector<analysis::ScreenSource> sources = {source("self", "original", c), source("up a fourth", "approved:fixture", song(5)),
                                                   source("unrelated", "original", unrelated)};
    sources[0].identity = Json::object();
    sources[0].identity["file"] = "song.mgl";
    auto r = analysis::originalityScreenJson(c, sources);
    CHECK(r.ok());
    const Json& j = r.value();
    std::printf("%s\n", j.dump(1).c_str());
    CHECK(alwaysPresent(j));
    CHECK(j["outcome"].asString() == "hit" && j["max_overlap"].asDouble() == 1.0);
    CHECK(j["threshold"]["value"].asDouble() == 0.35 && j["threshold"]["status"].asString() == "uncalibrated");
    CHECK(j["sources"].size() == 3 && j["sources"].asArray()[0]["file"].asString() == "song.mgl");
    CHECK(j["sources"].asArray()[1]["label"].asString() == "up a fourth" && j["sources"].asArray()[1]["provenance"].asString() == "approved:fixture");
    CHECK(j["sources"].asArray()[0]["lines"].asArray()[0]["ngrams"].asInt() == 6);
    CHECK(j["song_lines"].size() == 1);
    // Matches: self and the transposed copy at overlap 1 (sorted by overlap, then label); unrelated has no match.
    CHECK(j["matches"].size() == 2);
    const auto& m0 = j["matches"].asArray()[0];
    const auto& m1 = j["matches"].asArray()[1];
    CHECK(m0["source"].asString() == "self" && m0["overlap"].asDouble() == 1.0 && m0["hit"].asBool() && m0["provenance"].asString() == "original");
    CHECK(m1["source"].asString() == "up a fourth" && m1["overlap"].asDouble() == 1.0 && m1["hit"].asBool());
    CHECK(m0["track"].asString() == "lead" && m0["reference_track"].asString() == "lead");

    // Transposed alone: hit per the transposition rule. Unrelated alone: clear, label still reported.
    auto rt = analysis::originalityScreenJson(c, {source("up a fourth", "original", song(5))});
    CHECK(rt.ok() && rt.value()["outcome"].asString() == "hit" && rt.value()["max_overlap"].asDouble() == 1.0);
    auto ru = analysis::originalityScreenJson(c, {source("unrelated", "original", unrelated)});
    CHECK(ru.ok() && ru.value()["outcome"].asString() == "clear" && ru.value()["max_overlap"].asDouble() < 0.35);
    CHECK(alwaysPresent(ru.value()) && ru.value()["sources"].asArray()[0]["label"].asString() == "unrelated");

    // Caller threshold: reported as caller_set and used for the verdict.
    auto rc = analysis::originalityScreenJson(c, {source("self", "original", c)}, 0.9, true);
    CHECK(rc.ok() && rc.value()["threshold"]["value"].asDouble() == 0.9 && rc.value()["threshold"]["status"].asString() == "caller_set");
    CHECK(rc.value()["outcome"].asString() == "hit");

    // Partial overlap: the first 9 notes only (3 of 6 reference n-grams shared) -> 0.5, clear at 0.9, hit at 0.35.
    Composition head;
    head.tracks.push_back(lineTrack("lead", TrackRole::Lead, std::vector<int>(kPitches.begin(), kPitches.begin() + 9), kDurations));
    auto rp = analysis::originalityScreenJson(head, {source("self", "original", c)}, 0.9, true);
    CHECK(rp.ok() && rp.value()["max_overlap"].asDouble() == 0.5 && rp.value()["outcome"].asString() == "clear");
    CHECK(!rp.value()["matches"].asArray()[0]["hit"].asBool(true));

    // No sources: not_screened, with detector and threshold still present.
    auto rn = analysis::originalityScreenJson(c, {});
    CHECK(rn.ok() && rn.value()["outcome"].asString() == "not_screened" && rn.value()["sources"].size() == 0 && alwaysPresent(rn.value()));

    // Short lines (< 7 notes) give no n-grams and no match. MG-5009: 6 notes over 3 beats fit no rule, so the pair was not compared.
    Composition shortLine;
    shortLine.tracks.push_back(lineTrack("lead", TrackRole::Lead, {72, 74, 76, 79, 81, 79}, kDurations));
    auto rs = analysis::originalityScreenJson(shortLine, {source("short", "original", shortLine)});
    CHECK(rs.ok() && rs.value()["outcome"].asString() == "not_compared" && rs.value()["matches"].size() == 0);
    CHECK(rs.value()["sources"].asArray()[0]["lines"].asArray()[0]["ngrams"].asInt() == 0);

    // Refusals.
    auto bad = analysis::originalityScreenJson(c, {source("scraped", "scraped", c)});
    CHECK(!bad.ok() && bad.error().code == "screen.provenance");
    Composition empty;
    auto badEmpty = analysis::originalityScreenJson(c, {source("nothing", "unknown", empty)});
    CHECK(!badEmpty.ok() && badEmpty.error().code == "screen.provenance");
    CHECK(analysis::originalityScreenJson(c, {source("", "original", c)}).error().code == "screen.label");
    CHECK(analysis::originalityScreenJson(c, {source(std::string(129, 'x'), "original", c)}).error().code == "screen.label");
    CHECK(analysis::originalityScreenJson(c, {source("a", "original", c), source("a", "original", c)}).error().code == "screen.label");
    CHECK(analysis::originalityScreenJson(c, {source("a", "original", c)}, 0.0, true).error().code == "screen.threshold");
    CHECK(analysis::originalityScreenJson(c, {source("a", "original", c)}, 1.5, true).error().code == "screen.threshold");
    std::vector<analysis::ScreenSource> many;
    for (int i = 0; i < 65; ++i) many.push_back(source("s" + std::to_string(i), "original", c));
    CHECK(analysis::originalityScreenJson(c, many).error().code == "screen.sources");

    // Deterministic.
    CHECK(analysis::originalityScreenJson(c, sources).value().dump(1) == j.dump(1));

    // Bundle export: originality_screen.json only when asked.
    { std::error_code ec; fs::remove_all(work, ec); }
    { std::error_code ec; fs::create_directories(work, ec); }
    exporter::BundleOptions opt;
    opt.renderAudio = false;
    opt.includeVariations = false;
    opt.includeMusicXml = false;
    auto plain = exporter::exportBundle(c, nullptr, work.string(), "plain", opt);
    CHECK(plain.ok());
    CHECK(!fs::exists(work / "plain" / "originality_screen.json"));
    opt.originalityScreen = true;
    auto gui = exporter::exportBundle(c, nullptr, work.string(), "gui", opt);
    CHECK(gui.ok());
    std::ifstream f(work / "gui" / "originality_screen.json", std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    f.close();
    auto doc = Json::parse(s.str());
    CHECK(doc.ok() && doc.value()["outcome"].asString() == "not_screened" && alwaysPresent(doc.value()));
    opt.screenSources = {source("self", "original", c)};
    auto withRefs = exporter::exportBundle(c, nullptr, work.string(), "refs", opt);
    CHECK(withRefs.ok());
    std::ifstream f2(work / "refs" / "originality_screen.json", std::ios::binary);
    std::ostringstream s2;
    s2 << f2.rdbuf();
    f2.close();
    auto doc2 = Json::parse(s2.str());
    CHECK(doc2.ok() && doc2.value()["outcome"].asString() == "hit");
    { std::error_code ec; fs::remove_all(work, ec); }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_screen_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_screen_check <work dir>\n");
        return 2;
    }
    if (int rc = run(fs::path(argv[1]))) return rc;
    std::printf("r6_screen_check: OK\n");
    return 0;
}
