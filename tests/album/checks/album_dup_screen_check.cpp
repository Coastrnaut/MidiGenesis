// MG-695 (R6-056) core.r6_album_dup_screen: the cross-track duplication screen queries the shared detector library
// (MG-743 `interval`, n 6, all voices) for every pair of produced tracks and flags pairs at or above a stated
// threshold. Album of frozen R6-004 songs main-01..main-04 plus a copy of main-01 transposed up 2 semitones (pitched
// tracks only): the copy pair is flagged at the provisional 0.5 threshold and no unrelated pair is (SC-003); a caller
// threshold is reported caller_set; thresholds 0, -0.1 and 1.5 are refused with ws.album.dup_threshold; fewer than 2
// produced tracks is not_applicable; tracks without a song version are listed as not measured; the JSON names the
// representation, n, version and the threshold with its status, identical on rerun.
// Usage: album_dup_screen_check <tests/fixtures>.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::album;
namespace fs = std::filesystem;

namespace {

std::optional<Composition> compileSong(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    auto r = mgl::parseAny(ss.str());
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = 20261203;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

Album albumOf(const std::vector<std::string>& ids) {
    Album a;
    a.title = "Duplication screen";
    a.bible.keys = {"C major"};
    for (const auto& id : ids) {
        album::Track t;
        t.id = id;
        t.title = id;
        t.key = "C major";
        a.tracks.push_back(t);
    }
    return a;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_dup_screen_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_dup_screen_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path songs = fs::path(argv[1]) / "r6" / "main" / "songs";
    std::vector<Composition> s;
    for (const char* name : {"main-01", "main-02", "main-03", "main-04"}) {
        auto c = compileSong(songs / (std::string(name) + ".mgl"));
        CHECK_MSG(c.has_value(), name);
        s.push_back(*c);
    }
    Composition copy = s[0];
    for (auto& t : copy.tracks)
        if (t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9)
            for (auto& n : t.notes) n.pitch += 2;

    const Album a = albumOf({"main-01", "main-02", "main-03", "main-04", "copy-01", "planned"});
    const std::vector<const Composition*> scores = {&s[0], &s[1], &s[2], &s[3], &copy, nullptr};
    auto d = duplicationScreen(a, scores);
    CHECK(d.ok());
    CHECK(d->thresholdStatus == "provisional" && d->threshold == kDupThresholdDefault && d->pairs.size() == 10);
    CHECK(d->notMeasured == std::vector<std::string>{"planned"} && d->outcome == "flagged");
    int flagged = 0;
    for (const auto& p : d->pairs) {
        std::printf("%-8s %-8s known %d resemblance %.4f containment %.4f / %.4f%s\n", p.a.c_str(), p.b.c_str(), p.known ? 1 : 0,
                    p.resemblance, p.containmentAinB, p.containmentBinA, p.flagged ? "  FLAGGED" : "");
        CHECK(p.known);
        const bool copyPair = p.a == "main-01" && p.b == "copy-01";
        CHECK_MSG(p.flagged == copyPair, p.a + " " + p.b);
        if (copyPair) CHECK(p.resemblance == 1.0);
        flagged += p.flagged ? 1 : 0;
    }
    CHECK(flagged == 1);

    const Json j = duplicationScreenToJson(d.value());
    CHECK(j["representation"].asString() == "interval" && j["n"].asInt() == 6 && j["version"].asString() == "mg-743/1");
    CHECK(j["threshold"]["status"].asString() == "provisional" && j["threshold"]["value"].asDouble() == 0.5);
    CHECK(j["outcome"].asString() == "flagged" && j["pairs"].asArray().size() == 10 && j["not_measured"].asArray().size() == 1);
    CHECK(j.dump() == duplicationScreenToJson(duplicationScreen(a, scores).value()).dump());

    // Caller threshold: a strict threshold still flags the identical-interval copy; status caller_set.
    auto strict = duplicationScreen(a, scores, 1.0);
    CHECK(strict.ok() && strict->thresholdStatus == "caller_set" && strict->threshold == 1.0 && strict->outcome == "flagged");
    CHECK(duplicationScreenToJson(strict.value())["threshold"]["status"].asString() == "caller_set");
    for (double bad : {0.0, -0.1, 1.5})
        CHECK(duplicationScreen(a, scores, bad).error().code == "ws.album.dup_threshold");
    // Without the copy nothing is flagged.
    {
        const Album b = albumOf({"main-01", "main-02", "main-03", "main-04"});
        auto r = duplicationScreen(b, {&s[0], &s[1], &s[2], &s[3]});
        CHECK(r.ok() && r->outcome == "clear" && r->pairs.size() == 6);
    }
    // Fewer than two produced tracks; sizes.
    {
        const Album b = albumOf({"main-01", "planned"});
        auto r = duplicationScreen(b, {&s[0], nullptr});
        CHECK(r.ok() && r->outcome == "not_applicable" && r->pairs.empty());
        CHECK(duplicationScreen(b, {&s[0]}).error().code == "ws.album.metrics");
    }
    std::printf("album_dup_screen_check: OK\n");
    return 0;
}
