// MG-2310 (extends MG-086): lab rank with a genre weight profile names each candidate whose song records another GENRE.
//   ac01  backlog.r8_037.ac01: three synthetic candidates (GENRE jazz, GENRE "Techno", none) ranked with "techno" give one
//         warning for the jazz song and a count line after every existing summary line; ranking and objectives equal a
//         run whose songs carry no GENRE; matching or absent GENREs give no warning; without a profile no summary at all.
// Synthetic songs only; Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/evolution/lab_commands.h"

using namespace mg;

namespace {

int g_failures = 0;
#define EXPECT(cond, what) do { if (!(cond)) { std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); ++g_failures; } } while (0)

Composition song(int base, const std::string& genre) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int q = 0; q < 8; ++q) t.notes.push_back({c.allocateId(), q * 480, 480, base + (q * 3 + base) % 7, 70 + q * 4});
    c.tracks = {t};
    if (!genre.empty()) c.metadata["mgl.genre"] = genre;
    return c;
}

using Pool = std::vector<std::pair<std::string, Composition>>;

Pool pool(const std::string& a, const std::string& b, const std::string& c) {
    return {{"jazz_song", song(60, a)}, {"techno_song", song(62, b)}, {"plain_song", song(64, c)}};
}

std::vector<std::string> summary(const Json& j) {
    std::vector<std::string> v;
    for (const auto& x : j["summary"].asArray()) v.push_back(x.asString());
    return v;
}

int ac01() {
    labcmd::RankPresentation techno;
    techno.weightProfile = "techno";
    auto mixed = labcmd::rank(pool("jazz", "Techno", ""), "composite", "", techno);
    auto bare = labcmd::rank(pool("", "", ""), "composite", "", techno);
    EXPECT(mixed.ok() && bare.ok(), "both rankings run");
    if (!mixed.ok() || !bare.ok()) return 1;
    const auto s = summary(mixed.value()), b = summary(bare.value());
    for (const auto& l : s) std::printf("SUMMARY %s\n", l.c_str());
    EXPECT(s.size() == b.size() + 2, "two lines added: one warning and the count");
    for (std::size_t i = 0; i < b.size() && i < s.size(); ++i) EXPECT(s[i] == b[i], "the existing summary lines keep their places");
    if (s.size() >= 2) {
        EXPECT(s[s.size() - 2] == "warning: jazz_song records GENRE jazz, but the weight profile is \"techno\" (its weights may not fit this genre)",
               "the jazz warning text");
        EXPECT(s.back() == "1 of 3 candidates record a GENRE other than the profile's", "the count line");
    }
    for (const char* key : {"ranking", "objectives", "weight_profile", "candidates", "missing_objectives", "ranker"})
        EXPECT(mixed.value()[key].dump() == bare.value()[key].dump(), (std::string("field unchanged: ") + key).c_str());
    // Matching (case, spaces, hyphens) or absent GENREs: no warning.
    auto same = labcmd::rank(pool("TECHNO", "Techno", ""), "composite", "", techno);
    EXPECT(same.ok() && summary(same.value()) == b, "matching or absent GENREs give no warning");
    labcmd::RankPresentation lofi;
    lofi.weightProfile = "lofi_hiphop";
    auto spaced = labcmd::rank(pool("lofi hiphop", "Lofi-HipHop", ""), "composite", "", lofi);
    EXPECT(spaced.ok(), "lofi ranking runs");
    if (spaced.ok())
        for (const auto& l : summary(spaced.value())) EXPECT(l.rfind("warning:", 0) != 0, "spaces and hyphens count as underscores");
    // A previous profile alone is not compared; without a weight profile there is no summary at all.
    labcmd::RankPresentation prev;
    prev.previousProfile = "techno";
    auto p = labcmd::rank(pool("jazz", "", ""), "composite", "", prev);
    EXPECT(p.ok() && summary(p.value()).size() > 0, "previous-profile run has its summary");
    if (p.ok())
        for (const auto& l : summary(p.value())) EXPECT(l.rfind("warning:", 0) != 0, "no warning without --weight-profile");
    auto plain = labcmd::rank(pool("jazz", "", ""), "composite", "", {});
    auto plain0 = labcmd::rank(pool("", "", ""), "composite", "", {});
    EXPECT(plain.ok() && plain0.ok() && !plain.value().contains("summary") && plain.value().dump() == plain0.value().dump(),
           "without a profile the report has no summary and ignores GENRE");
    if (g_failures) return 1;
    std::printf("mg2310_rank_genre_check ac01: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2310_rank_genre_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    std::fprintf(stderr, "usage: mg2310_rank_genre_check ac01\n");
    return 2;
}
