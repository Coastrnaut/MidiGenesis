// MG-695 (R6-056) core.r6_album_palette: the declared palette and harmonic signature are checked on the realised tracks.
// Album of frozen R6-004 songs (compiled with seed 20261203) whose palette holds every program of their pitched parts:
// no violation (no false flag); a planted program outside the palette on one pitched part is reported with album track,
// song part and program; the same program on a drum part is never reported; an empty palette is not_applicable; a
// track without a song version is not_measured. Signature: three merged numerals taken from a song's chords are found
// with the bar of their first chord (romans read from chord root and quality against the key); a copy without chords
// fails; an empty signature is not_applicable.
// Canonical JSON is identical on a second run. Usage: album_palette_check <tests/fixtures>.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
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

bool pitched(const mg::Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9; }

Album albumOf(std::size_t n) {
    Album a;
    a.title = "Palette check";
    a.bible.keys = {"C major"};
    for (std::size_t i = 0; i < n; ++i) {
        album::Track t;
        t.id = "t" + std::to_string(i + 1);
        t.title = "Track " + std::to_string(i + 1);
        t.key = "C major";
        a.tracks.push_back(t);
    }
    return a;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_palette_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_palette_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path songs = fs::path(argv[1]) / "r6" / "main" / "songs";
    std::vector<Composition> s;
    for (const char* name : {"main-01", "main-02", "main-03"}) {
        auto c = compileSong(songs / (std::string(name) + ".mgl"));
        CHECK_MSG(c.has_value(), name);
        s.push_back(*c);
    }

    // Numeral reduction.
    CHECK(romanNumeral("bVII7") == "bVII" && romanNumeral("ii6/5") == "ii" && romanNumeral("viio7") == "viio");
    CHECK(romanNumeral("V/V") == "V" && romanNumeral("I") == "I" && romanNumeral("III+") == "III+" && romanNumeral("N6").empty());

    // ---- palette ----
    std::set<int> programs;
    for (const auto& c : s)
        for (const auto& t : c.tracks)
            if (pitched(t)) programs.insert(t.program);
    int unused = 0;
    while (programs.count(unused)) ++unused;
    Album a = albumOf(4);
    int partNo = 0;
    for (int p : programs) a.bible.palette.push_back({"part" + std::to_string(partNo++), p});
    std::vector<const Composition*> scores = {&s[0], &s[1], &s[2], nullptr};
    {
        auto clean = checkAlbumConstraints(a, scores);
        CHECK(clean.ok());
        CHECK(clean->violations.empty() && clean->paletteOutcome == "pass");
        CHECK(clean->paletteTracks[0].outcome == "pass" && clean->paletteTracks[3].outcome == "not_measured");
    }
    Composition planted = s[1];
    std::string plantedPart;
    for (auto& t : planted.tracks)
        if (pitched(t)) {
            t.program = unused;
            plantedPart = t.name;
            break;
        }
    CHECK(!plantedPart.empty());
    Composition drums = s[2];
    bool hasDrums = false;
    for (auto& t : drums.tracks)
        if (!pitched(t)) {
            t.program = unused;
            hasDrums = true;
        }
    CHECK(hasDrums);
    scores = {&s[0], &planted, &drums, nullptr};
    auto found = checkAlbumConstraints(a, scores);
    CHECK(found.ok());
    CHECK_MSG(found->violations.size() == 1, albumChecksToJson(found.value()).dump());
    CHECK(found->violations[0].track == "t2" && found->violations[0].part == plantedPart && found->violations[0].program == unused);
    CHECK(found->paletteOutcome == "fail" && found->paletteTracks[1].outcome == "fail" && found->paletteTracks[2].outcome == "pass");
    std::printf("palette: %zu programs, planted program %d on t2 part %s reported; drum part with the same program not reported\n",
                programs.size(), unused, plantedPart.c_str());
    {
        Album empty = a;
        empty.bible.palette.clear();
        auto r = checkAlbumConstraints(empty, scores);
        CHECK(r.ok() && r->paletteOutcome == "not_applicable" && r->violations.empty() && r->paletteTracks[1].outcome == "not_applicable");
    }

    // ---- signature ----
    std::vector<std::pair<std::string, Tick>> seq;
    for (const auto& [roman, start] : realisedRomans(s[0])) {
        const std::string r = romanNumeral(roman);
        if (!r.empty() && (seq.empty() || seq.back().first != r)) seq.emplace_back(r, start);
    }
    CHECK_MSG(seq.size() >= 4, "main-01 has fewer than 4 merged numerals");
    const std::string signature = seq[1].first + "-" + seq[2].first + "-" + seq[3].first;
    const int expectedBar = s[0].timeMap.tickToBar(seq[1].second).bar + 1;
    Composition broken = s[0];
    broken.chords.clear();  // no realised chord sequence
    Album sa = albumOf(4);
    sa.bible.harmonicSignature = signature;
    std::vector<const Composition*> sigScores = {&s[0], &s[0], &broken, nullptr};
    auto sig = checkAlbumConstraints(sa, sigScores);
    CHECK(sig.ok());
    CHECK_MSG(sig->signatureTracks[0].outcome == "pass" && sig->signatureTracks[0].bar == expectedBar, albumChecksToJson(sig.value()).dump());
    CHECK(sig->signatureTracks[1].outcome == "pass" && sig->signatureTracks[2].outcome == "fail" && !sig->signatureTracks[2].bar);
    CHECK(sig->signatureTracks[3].outcome == "not_measured" && sig->signatureOutcome == "fail");
    CHECK(sig->paletteOutcome == "not_applicable");
    std::printf("signature %s: found at bar %d on t1 and t2, miss on t3 reported, t4 not measured\n", signature.c_str(), expectedBar);
    {
        Album none = sa;
        none.bible.harmonicSignature.clear();
        auto r = checkAlbumConstraints(none, sigScores);
        CHECK(r.ok() && r->signatureOutcome == "not_applicable");
    }
    // Sizes and determinism.
    CHECK(checkAlbumConstraints(sa, {&s[0]}).error().code == "ws.album.metrics");
    CHECK(albumChecksToJson(sig.value()).dump() == albumChecksToJson(checkAlbumConstraints(sa, sigScores).value()).dump());
    CHECK(albumChecksToJson(found.value()).dump() == albumChecksToJson(checkAlbumConstraints(a, scores).value()).dump());
    std::printf("%s\n", albumChecksToJson(found.value()).dump().c_str());
    std::printf("album_palette_check: OK\n");
    return 0;
}
