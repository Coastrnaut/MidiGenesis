// MG-2701 (backlog.r8_428): identical candidates grouped, near duplicates dropped from a ranked shortlist, and similar
// section pairs of one song. The songs are made up here; one case per CTest entry. Planted faults live as patches
// outside the repository (MidiGenesis-tmp/spec-handover).
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/analysis/near_duplicates.h"

using namespace mg;
using namespace mg::analysis;

#define ND_CHECK(x) do { if (!(x)) { std::printf("mg2701: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

// A one-track melody of `bars` bars from a seed: eighths and quarters, pitches in a 2-octave range.
Composition melody(unsigned seed, int bars = 8, int shift = 0, Tick start = 0) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    std::mt19937 rng(seed);
    Tick at = start;
    while (at < start + bars * kBar) {
        Note n;
        n.id = c.allocateId();
        n.start = at;
        n.duration = (rng() % 2) ? kBeat : kBeat / 2;
        n.pitch = 55 + static_cast<int>(rng() % 24) + shift;
        t.notes.push_back(n);
        at += n.duration;
    }
    c.tracks.push_back(t);
    return c;
}

RankingResult rankedIds(const std::vector<std::string>& ids) {
    RankingResult r;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        RankedCandidate c;
        c.index = i;
        c.id = ids[i];
        c.rank = i;
        r.ranked.push_back(c);
    }
    return r;
}

// Nine candidates 039..047: 039-044 hold the same notes; 045-047 are metric ties with different notes.
std::vector<NamedComposition> pool() {
    std::vector<NamedComposition> out;
    for (int i = 39; i <= 47; ++i) out.push_back({"0" + std::to_string(i), melody(i <= 44 ? 7u : static_cast<unsigned>(i))});
    return out;
}

const std::vector<std::string> kIds = {"039", "040", "041", "042", "043", "044", "045", "046", "047"};

int ac01() {
    const auto groups = groupIdenticalCandidates(rankedIds(kIds), pool());
    ND_CHECK(groups.size() == 4);
    ND_CHECK(groups[0].name == "039" && groups[0].members.size() == 6 && groups[0].members.back() == "044" && groups[0].fingerprintKnown);
    const Json j = fingerprintGroupsJson(groups);
    ND_CHECK(j["version"].asString() == "mg-2701/1" && j["groups"].asArray().size() == 4);
    return 0;
}

int ac02() {
    // The best-ranked member names the group; metric ties with different notes stay apart; a missing id is single.
    std::vector<std::string> order = {"045", "042", "039", "046", "040", "041", "043", "044", "047", "048"};
    const auto groups = groupIdenticalCandidates(rankedIds(order), pool());
    ND_CHECK(groups.size() == 5);
    ND_CHECK(groups[0].name == "045" && groups[0].members.size() == 1);
    ND_CHECK(groups[1].name == "042" && groups[1].members.size() == 6);
    ND_CHECK(groups[4].name == "048" && !groups[4].fingerprintKnown);
    // A velocity change is not identical.
    auto p = pool();
    p[1].second.tracks[0].notes[0].velocity += 1;
    ND_CHECK(groupIdenticalCandidates(rankedIds(kIds), p).size() == 5);
    return 0;
}

int ac03() {
    // 1, then 2 = 1 transposed up a fourth, then 3 different: the shortlist is {1, 3}; 2 names 1 at 1.0.
    std::vector<NamedComposition> music = {{"1", melody(11)}, {"2", melody(11, 8, 5)}, {"3", melody(99)}};
    const auto s = suppressNearDuplicates(rankedIds({"1", "2", "3"}), music).value();
    ND_CHECK(s.entries.size() == 3 && s.entries[0].kept && !s.entries[1].kept && s.entries[2].kept);
    ND_CHECK(s.entries[1].nearDuplicateOf == "1" && s.entries[1].resemblance && *s.entries[1].resemblance == 1.0);
    const Json j = suppressionJson(s);
    ND_CHECK(j["representation"].asString() == "interval" && j["n"].asInt() == 6 && j["entries"].asArray()[1]["decision"].asString() == "dropped");
    // Twenty seeded pools: rank 1 is always kept.
    for (unsigned seed = 1; seed <= 20; ++seed) {
        std::mt19937 rng(seed);
        std::vector<NamedComposition> m;
        std::vector<std::string> ids;
        for (int i = 0; i < 8; ++i) {
            ids.push_back("c" + std::to_string(i));
            m.push_back({ids.back(), melody(static_cast<unsigned>(rng() % 4), 4, static_cast<int>(rng() % 3))});
        }
        ND_CHECK(suppressNearDuplicates(rankedIds(ids), m).value().entries.front().kept);
    }
    // Refusals.
    SuppressionOptions zero, big;
    zero.threshold = 0;
    big.threshold = 1.5;
    ND_CHECK(suppressNearDuplicates(rankedIds({"1"}), music, zero).error().code == "originality.bad_options");
    ND_CHECK(suppressNearDuplicates(rankedIds({"1"}), music, big).error().code == "originality.bad_options");
    // 240 candidates: grouping and suppression within 1 s.
    std::vector<NamedComposition> many;
    std::vector<std::string> ids;
    for (int i = 0; i < 240; ++i) {
        ids.push_back("m" + std::to_string(i));
        many.push_back({ids.back(), melody(static_cast<unsigned>(i % 60), 2)});
    }
    const auto t0 = std::chrono::steady_clock::now();
    const auto g = groupIdenticalCandidates(rankedIds(ids), many);
    const auto sup = suppressNearDuplicates(rankedIds(ids), many);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("mg2701: 240 candidates in %.1f ms\n", ms);
    ND_CHECK(g.size() == 60 && sup.ok() && ms < 1000.0);
    return 0;
}

// Verse 1 (bars 1-4), chorus (bars 5-8), verse 2 (bars 9-12, verse 1 up a fifth), a drum-only break (bars 13-14).
Composition sectionSong() {
    Composition c = melody(21, 4);
    const auto chorus = melody(22, 4, 0, 4 * kBar), verse2 = melody(21, 4, 7, 8 * kBar);
    for (const auto* part : {&chorus, &verse2})
        for (auto n : part->tracks[0].notes) {
            n.id = c.allocateId();
            c.tracks[0].notes.push_back(n);
        }
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    for (int b = 12; b < 14; ++b)
        for (int q = 0; q < 4; ++q) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar + q * kBeat;
            n.duration = kBeat / 2;
            n.pitch = 36;
            drums.notes.push_back(n);
        }
    c.tracks.push_back(drums);
    c.sections = {{"verse 1", "verse", 0, 4}, {"chorus", "chorus", 4, 4}, {"verse 2", "verse", 8, 4}, {"break", "custom", 12, 2}};
    return c;
}

const SectionPair* pairOf(const SectionPairs& p, const std::string& a, const std::string& b) {
    for (const auto& x : p.pairs)
        if (x.a.rfind(a, 0) == 0 && x.b.rfind(b, 0) == 0) return &x;
    return nullptr;
}

int ac05() {
    const auto c = sectionSong();
    const auto p = similarSections(c).value();
    ND_CHECK(p.pairs.size() == 6);
    const auto* verses = pairOf(p, "verse 1", "verse 2");
    ND_CHECK(verses && verses->interval && *verses->interval == 1.0 && verses->b == "verse 2 (bar 9)");
    const auto* drumPair = pairOf(p, "chorus", "break");
    ND_CHECK(drumPair && !drumPair->interval && !drumPair->contour && !drumPair->verseRepeat);
    std::string text = similarSectionsText(c, p);
    ND_CHECK(text.find("verse 1 (bar 1) ~ verse 2 (bar 9): interval 1.000") != std::string::npos);
    ND_CHECK(text.find("unknown") != std::string::npos);
    for (auto& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    ND_CHECK(text.find("copy") == std::string::npos);
    // No sections: no pairs.
    auto bare = c;
    bare.sections.clear();
    ND_CHECK(similarSections(bare).value().pairs.empty() && similarSectionsText(bare, similarSections(bare).value()) == "no declared sections\n");
    return 0;
}

int ac06() {
    const auto c = sectionSong();
    const auto p = similarSections(c).value();
    ND_CHECK(pairOf(p, "verse 1", "verse 2")->verseRepeat);
    ND_CHECK(!pairOf(p, "verse 1", "chorus")->verseRepeat && !pairOf(p, "chorus", "verse 2")->verseRepeat);
    ND_CHECK(similarSectionsText(c, p).find("verse 1 (bar 1) ~ verse 2 (bar 9): interval 1.000, contour 1.000") != std::string::npos);
    ND_CHECK(similarSectionsText(c, p).find("-- verse repeat (threshold 0.8)") != std::string::npos);
    // A stricter threshold above the pair's resemblance: not flagged; refusals as suppression.
    auto altered = c;
    for (auto& n : altered.tracks[0].notes)
        if (n.start >= 8 * kBar && n.start < 12 * kBar && (n.start / kBeat) % 3 == 0) n.pitch += 2;
    const auto q = similarSections(altered, 1.0).value();
    ND_CHECK(!pairOf(q, "verse 1", "verse 2")->verseRepeat);
    ND_CHECK(similarSections(c, 0).error().code == "originality.bad_options");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2701_near_dup_check, int argc, char** argv) {
    const std::string c = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (c == "ac01") rc = ac01();
    if (c == "ac02") rc = ac02();
    if (c == "ac03") rc = ac03();
    if (c == "ac05") rc = ac05();
    if (c == "ac06") rc = ac06();
    if (rc == 0) std::printf("mg2701 %s: OK\n", c.c_str());
    return rc;
}
