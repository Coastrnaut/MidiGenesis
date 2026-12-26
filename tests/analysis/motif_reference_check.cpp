// MG-3003: the development metrics' reference cell, and the theme after a leading intro. One case for each CTest entry;
// the melodies are made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/motif_reference.h"

using namespace mg;

#define MR_CHECK(x) do { if (!(x)) { std::printf("motif_reference_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

// Intro (bars 1-4): its own figure, two notes a bar. Verse (bars 5-8): the theme C D E G four times, then C.
Composition introSong(bool withIntro) {
    Composition c;
    if (withIntro) c.sections.push_back({"Intro", "intro", 0, 4});
    c.sections.push_back({"Verse", "verse", withIntro ? 4 : 0, 4});
    Track lead;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    auto add = [&](Tick at, int pitch) {
        Note n;
        n.start = at;
        n.duration = kBeat / 2;
        n.pitch = pitch;
        lead.notes.push_back(n);
    };
    const int first = withIntro ? 4 : 0;
    if (withIntro) {
        const int intro[] = {50, 57, 53, 60, 52, 59, 55, 62};
        for (int i = 0; i < 8; ++i) add(i * 2 * kBeat, intro[i]);
    }
    const int theme[] = {60, 62, 64, 67};
    for (int i = 0; i < 16; ++i) add(first * kBar + i * kBeat, theme[i % 4]);
    add((first + 4) * kBar, 60);
    c.tracks = {lead};
    return c;
}

int levenshtein(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<std::vector<int>> d(a.size() + 1, std::vector<int>(b.size() + 1));
    for (std::size_t i = 0; i <= a.size(); ++i) d[i][0] = static_cast<int>(i);
    for (std::size_t j = 0; j <= b.size(); ++j) d[0][j] = static_cast<int>(j);
    for (std::size_t i = 1; i <= a.size(); ++i)
        for (std::size_t j = 1; j <= b.size(); ++j) d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] != b[j - 1])});
    return d[a.size()][b.size()];
}

std::vector<int> intervalsOf(const Composition& c) {
    std::vector<int> iv;
    const auto& n = c.tracks[0].notes;
    for (std::size_t i = 1; i < n.size(); ++i) iv.push_back(n[i].pitch - n[i - 1].pitch);
    return iv;
}

int reference() {
    const auto c = introSong(true);
    const auto r = analysis::motifReference(c);
    MR_CHECK(r.referenceBar == 1 && r.referenceInIntro && r.introEndBar == 5 && r.tracks.size() == 1 && r.tracks[0] == "LEAD");
    // Without an intro the reference cell is the theme.
    const auto plain = analysis::motifReference(introSong(false));
    MR_CHECK(plain.referenceBar == 1 && !plain.referenceInIntro && !plain.introEndBar && plain.themeIsReference && plain.themeBar == 1);
    MR_CHECK(plain.laterCells == 3 && plain.meanDistance == 0.0 && plain.exactRepeats == 3);
    // No melody: unknown with its reason, never a distance of 0.
    const auto none = analysis::motifReference(Composition{});
    MR_CHECK(!none.referenceBar && none.referenceReason == "no full cell" && !none.themeBar && !none.meanDistance);
    const auto j = analysis::motifReferenceToJson(none);
    MR_CHECK(j["reference"]["bar"].isNull() && j["theme"]["meanDistance"].isNull());
    return 0;
}

int theme() {
    const auto c = introSong(true);
    const auto r = analysis::motifReference(c);
    MR_CHECK(r.themeBar == 5 && !r.themeIsReference && r.laterCells == 3 && r.meanDistance == 0.0 && r.exactRepeats == 3);
    // The registered metric still measures against the opening cell (in the intro).
    const auto iv = intervalsOf(c);
    const std::vector<int> m(iv.begin(), iv.begin() + 4);
    double sum = 0;
    int cells = 0;
    for (std::size_t at = 4; at + 4 <= iv.size(); at += 4, ++cells) sum += levenshtein(std::vector<int>(iv.begin() + static_cast<std::ptrdiff_t>(at), iv.begin() + static_cast<std::ptrdiff_t>(at + 4)), m);
    double registered = -1;
    for (const auto& v : analysis::registryReport(c).values)
        if (v.id == "development.motif_edit_distance") registered = v.raw;  // the mean edit distance (value is it over 4)
    MR_CHECK(std::fabs(registered - sum / cells) < 1e-9 && registered > 0);
    const auto j = analysis::motifReferenceToJson(r);
    MR_CHECK(j["note"].asString().find("still measure against the opening cell") != std::string::npos);
    // The melody ends in the intro: no full cell after it.
    auto shortSong = introSong(true);
    shortSong.tracks[0].notes.resize(10);
    const auto s = analysis::motifReference(shortSong);
    MR_CHECK(s.referenceInIntro && !s.themeBar && s.themeReason == "no full cell after the intro" && !s.meanDistance);
    // An intro that is not at the start is not skipped.
    auto late = introSong(false);
    late.sections.push_back({"intro 2", "intro", 4, 4});
    MR_CHECK(analysis::motifReference(late).themeIsReference);
    return 0;
}

// The report held against the song's sections and line.
bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const bool leadingIntro = !c.sections.empty() && c.sections.front().type == "intro";
    if (leadingIntro) {
        const int introEnd = c.sections.front().startBar + c.sections.front().bars;
        if (!j["theme"]["bar"].isNull() && j["theme"]["bar"].asInt() <= introEnd) return false;  // the intro figure named as the theme
    }
    const auto& notes = c.tracks.empty() ? std::vector<Note>{} : c.tracks[0].notes;
    if (notes.size() < 5 && !j["theme"]["meanDistance"].isNull()) return false;  // a distance for an unknown theme
    return true;
}

int planted() {
    int rejected = 0;
    const auto c = introSong(true);
    const Json real = analysis::motifReferenceToJson(analysis::motifReference(c));
    MR_CHECK(reportFollowsTheSong(c, real));
    Json pf1 = real;  // the intro figure named as the theme
    pf1["theme"]["bar"] = Json(1);
    pf1["theme"]["isReference"] = Json(true);
    rejected += reportFollowsTheSong(c, pf1) ? 0 : 1;
    const Composition empty;
    const Json realEmpty = analysis::motifReferenceToJson(analysis::motifReference(empty));
    MR_CHECK(reportFollowsTheSong(empty, realEmpty));
    Json pf2 = realEmpty;  // a distance of 0 for an unknown theme
    pf2["theme"]["meanDistance"] = Json(0.0);
    rejected += reportFollowsTheSong(empty, pf2) ? 0 : 1;
    MR_CHECK(rejected == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(motif_reference_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "reference") failed = reference();
    if (wanted == "theme") failed = theme();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("motif_reference_check %s: OK\n", wanted.c_str());
    return failed;
}
