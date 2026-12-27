// MG-2701 (backlog.r8_428): identical candidates grouped, near duplicates dropped from a ranked shortlist, similar
// section pairs of one song, how often each representation flags an altered song (ac04), and one golden per
// representation (ac07_interval, ac07_contour, ac07_onset). The songs are made up here, or are the 24 frozen R6-004 songs.
// One case per CTest entry. Planted faults live as patches outside the repository (MidiGenesis-tmp).
// Usage: mg2701_near_dup_check <case> [<tests/fixtures> <similarity_repr dir>]; the case --write-goldens writes the three
// goldens and copies.tsv, only on an intended change.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/near_duplicates.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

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

// Nine candidates 039..047: 039-044 hold the same notes; 045-047 tie on every rhythm metric (the same rhythm a semitone
// apart) with different notes.
std::vector<NamedComposition> pool() {
    std::vector<NamedComposition> out;
    for (int i = 39; i <= 47; ++i) out.push_back({"0" + std::to_string(i), i <= 44 ? melody(7) : melody(45, 8, i - 45)});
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
    // The tie is real: 045, 046 and 047 have the same value in every rhythm metric.
    const auto music = pool();
    const auto a = computeSymbolicMetrics(music[6].second), b = computeSymbolicMetrics(music[7].second), d = computeSymbolicMetrics(music[8].second);
    int tied = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].id.rfind("rhythm.", 0) != 0 || a[i].unknown) continue;
        ND_CHECK(a[i].value == b[i].value && a[i].value == d[i].value);
        ++tied;
    }
    ND_CHECK(tied > 0);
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
    // Nothing was kept before the top candidate: no resemblance is listed for it.
    ND_CHECK(!j["entries"].asArray()[0].contains("resemblance") && j["entries"].asArray()[1]["resemblance"].asDouble() == 1.0);
    // Unknown similarity (a candidate without pitched notes, one without music): kept and marked unknown, never dropped,
    // and never a reason to drop another candidate.
    Composition silent;
    silent.tracks.push_back(Track{});
    const std::vector<NamedComposition> gaps = {{"1", melody(11)}, {"silent", silent}, {"silent2", silent}, {"3", melody(99)}};
    const auto u = suppressNearDuplicates(rankedIds({"1", "silent", "missing", "silent2", "3"}), gaps).value();
    const Json uj = suppressionJson(u);
    for (std::size_t i : {1u, 2u, 3u}) {
        ND_CHECK(u.entries[i].kept && u.entries[i].compared && !u.entries[i].resemblance && u.entries[i].nearDuplicateOf.empty());
        ND_CHECK(uj["entries"].asArray()[i]["decision"].asString() == "kept" && uj["entries"].asArray()[i]["resemblance"].asString() == "unknown");
    }
    ND_CHECK(u.entries[4].kept && u.entries[4].resemblance && *u.entries[4].resemblance < 0.8);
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

// --- ac04 and ac07: the 24 frozen R6-004 songs.

std::string readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

std::optional<Composition> compileText(const std::string& text) {
    auto r = mgl::parseAny(text);
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = 20261203;  // the seed of the MG-743 goldens
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

std::vector<NamedComposition> frozenSongs(const std::string& fixtures) {
    std::vector<NamedComposition> out;
    for (int i = 1; i <= 24; ++i) {
        char name[16];
        std::snprintf(name, sizeof name, "main-%02d", i);
        auto c = compileText(readFile(fixtures + "/r6/main/songs/" + name + ".mgl"));
        if (!c) return {};
        out.emplace_back(name, *c);
    }
    return out;
}

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9; }

Composition transposed(Composition c) {  // every pitched note 5 semitones up
    for (auto& t : c.tracks)
        if (pitched(t))
            for (auto& n : t.notes) n.pitch += 5;
    return c;
}

Composition retimed(Composition c) {  // every onset and length times 3/2
    for (auto& t : c.tracks)
        for (auto& n : t.notes) {
            n.start = n.start * 3 / 2;
            n.duration = std::max<Tick>(1, n.duration * 3 / 2);
        }
    return c;
}

std::optional<Composition> shuffled(Composition c, const std::string& name) {  // 4-bar blocks in another order, none in its place
    int bars = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) bars = std::max(bars, c.timeMap.tickToBar(n.start).bar + 1);
    const std::size_t blocks = static_cast<std::size_t>((bars + 3) / 4);
    if (blocks < 2) return std::nullopt;
    std::vector<std::size_t> to(blocks);
    RandomStream rng = RandomStream(2701).substream(name);
    bool fixed = true;
    while (fixed) {
        for (std::size_t i = 0; i < blocks; ++i) to[i] = i;
        rng.shuffle(to);
        fixed = false;
        for (std::size_t i = 0; i < blocks; ++i) fixed = fixed || to[i] == i;
    }
    for (auto& t : c.tracks) {
        for (auto& n : t.notes) {
            const std::size_t b = static_cast<std::size_t>(c.timeMap.tickToBar(n.start).bar / 4);
            const Tick from = c.timeMap.barToTick(static_cast<int>(b) * 4), end = c.timeMap.barToTick(static_cast<int>(b) * 4 + 4);
            n.duration = std::min(n.duration, end - n.start);  // a note stays inside its block
            n.start += c.timeMap.barToTick(static_cast<int>(to[b]) * 4) - from;
        }
        std::sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    }
    return c;
}

Composition melodyAltered(Composition c) {  // every fourth note of the top line 2 semitones up
    std::map<Tick, Note*> top;  // the highest pitched note at each onset
    for (auto& t : c.tracks)
        if (pitched(t))
            for (auto& n : t.notes) {
                Note*& best = top[n.start];
                if (!best || n.pitch > best->pitch) best = &n;
            }
    int k = 0;
    for (auto& [at, n] : top)
        if (++k % 4 == 0) n->pitch += 2;
    return c;
}

// The altered song written as MGL and compiled again: exact notes on engine-less tracks, no declared sections (a changed
// song keeps none of its plan).
std::optional<Composition> throughMgl(Composition c) {
    c.sections.clear();
    c.chords.clear();
    const auto d = mgl::decompile(c);
    if (!d.ok()) return std::nullopt;
    const auto text = mgl::formatText(*d.document);
    if (!text.ok()) return std::nullopt;
    auto back = compileText(*text.text);
    if (!back) return std::nullopt;
    // A note that overlaps an earlier one of its pitch is written on a lane of its own (MG-665): put it back on its track.
    auto trackNamed = [&](const std::string& name) {
        return std::find_if(back->tracks.begin(), back->tracks.end(), [&](const Track& t) { return t.name == name; });
    };
    for (const auto& lane : d.overflowLanes) {
        const auto from = trackNamed(lane.name), to = trackNamed(d.trackNames[lane.track]);
        if (from == back->tracks.end() || to == back->tracks.end()) return std::nullopt;
        to->notes.insert(to->notes.end(), from->notes.begin(), from->notes.end());
        back->tracks.erase(from);
    }
    for (auto& t : back->tracks)
        std::sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    if (noteFingerprint(*back) != noteFingerprint(c)) return std::nullopt;  // every note of every track, exactly
    return back;
}

struct Altered {
    std::vector<AlteredSong> songs;
    std::vector<std::pair<std::string, int>> leftOut;
    std::string manifest = "song\ttype\tnotes\tnote_sha256\n";
    bool ok = true;
};

Altered alteredSongs(const std::vector<NamedComposition>& songs) {
    Altered out;
    int left = 0;
    for (const std::string type : {"transposed", "retimed", "shuffled", "altered"})
        for (const auto& [name, c] : songs) {
            std::optional<Composition> a;
            if (type == "transposed") a = transposed(c);
            if (type == "retimed") a = retimed(c);
            if (type == "shuffled") a = shuffled(c, name);
            if (type == "altered") a = melodyAltered(c);
            if (!a) {
                ++left;
                out.manifest += name + "\t" + type + "\t0\tleft out: fewer than two 4-bar blocks\n";
                continue;
            }
            auto m = throughMgl(*a);
            if (!m) {
                std::printf("mg2701: %s %s cannot be written as MGL and read back\n", name.c_str(), type.c_str());
                out.ok = false;
                continue;
            }
            std::size_t notes = 0;
            for (const auto& t : m->tracks) notes += t.notes.size();
            out.manifest += name + "\t" + type + "\t" + std::to_string(notes) + "\t" + noteFingerprint(*m) + "\n";
            out.songs.push_back({type, c, std::move(*m)});
        }
    if (left > 0) out.leftOut.push_back({"shuffled", left});
    return out;
}

int ac04(const std::string& fixtures, const std::string& dir) {
    const auto songs = frozenSongs(fixtures);
    ND_CHECK(songs.size() == 24);
    const auto altered = alteredSongs(songs);
    ND_CHECK(altered.ok);
    ND_CHECK(readFile(dir + "/copies.tsv") == altered.manifest);  // the fixed set of altered songs
    const auto rows = flagRates(altered.songs, altered.leftOut).value();
    const std::string table = flagRatesText(rows);
    std::printf("%s", table.c_str());
    ND_CHECK(rows.size() == 12);
    auto row = [&](const std::string& type, SimRepr r) {
        for (const auto& x : rows)
            if (x.type == type && x.repr == r) return x;
        return FlagRateRow{};
    };
    std::set<std::string> cells;
    bool below = false;
    for (const auto& r : rows) {
        cells.insert(r.type + simReprName(r.repr));
        ND_CHECK(r.copies + r.leftOut == 24 && r.threshold == 0.8 && r.n == simReprDefaultN(r.repr) && r.unknown == 0);
        below = below || r.rate() < 1.0;
    }
    ND_CHECK(cells.size() == 12 && below);
    ND_CHECK(row("transposed", SimRepr::Interval).rate() == 1.0 && row("retimed", SimRepr::Contour).rate() == 1.0);
    ND_CHECK(table.find("transposed interval n=6 threshold 0.8: 24/24 flagged (1.000)\n") == 0);
    ND_CHECK(flagRatesText(flagRates(alteredSongs(songs).songs, altered.leftOut).value()) == table);  // a rerun is byte-identical
    // An unknown similarity is counted, never flagged; left-out songs are stated; refusals as suppression.
    Composition silent;
    silent.tracks.push_back(Track{});
    const auto odd = flagRates({{"transposed", silent, silent}}, {{"shuffled", 2}}).value();
    ND_CHECK(flagRatesText(odd).find("transposed interval n=6 threshold 0.8: 0/1 flagged (0.000), 1 unknown\n") == 0);
    ND_CHECK(odd.size() == 6 && odd[3].type == "shuffled" && odd[3].copies == 0 && odd[3].leftOut == 2);
    ND_CHECK(flagRatesText(odd).find("shuffled interval n=6 threshold 0.8: 0/0 flagged (0.000), 2 left out\n") != std::string::npos);
    ND_CHECK(flagRates({}, {}, 0).error().code == "originality.bad_options");
    return 0;
}

// The sets of the 24 songs and the pairs of the first four in one representation: that part of golden/simrepr-songs.json.
std::string goldenText(const std::vector<NamedComposition>& songs, SimRepr repr) {
    Json out = Json::object();
    out["version"] = Json(kSimilarityReprVersion);
    Json sets = Json::array(), pairs = Json::array();
    std::vector<ReprSet> all;
    for (const auto& [name, c] : songs) {
        all.push_back(representation(c, repr).value());
        Json j = reprSetJson(all.back());
        j["song"] = Json(name);
        sets.push(j);
    }
    for (std::size_t a = 0; a < 4; ++a)
        for (std::size_t b = a + 1; b < 4; ++b) {
            Json j = reprComparisonJson(compareRepresentations(all[a], all[b]).value());
            j["a"] = Json(songs[a].first);
            j["b"] = Json(songs[b].first);
            pairs.push(j);
        }
    out["sets"] = sets;
    out["pairs"] = pairs;
    return out.dump(1) + "\n";
}

std::string goldenPath(const std::string& dir, SimRepr r) { return dir + "/golden/simrepr-" + simReprName(r) + ".json"; }

int ac07(const std::string& fixtures, const std::string& dir, SimRepr repr) {
    const auto songs = frozenSongs(fixtures);
    ND_CHECK(songs.size() == 24);
    const std::string golden = readFile(goldenPath(dir, repr));
    ND_CHECK(!golden.empty());
    if (goldenText(songs, repr) != golden) {
        std::printf("mg2701: FAIL the %s representation changed: golden/simrepr-%s.json differs\n", simReprName(repr), simReprName(repr));
        return 1;
    }
    // The same rows as the combined MG-743 golden, so the two cannot drift apart.
    const Json one = Json::parse(golden).value(), combined = Json::parse(readFile(dir + "/golden/simrepr-songs.json")).value();
    for (const char* part : {"sets", "pairs"}) {
        std::vector<std::string> mine, theirs;
        for (const auto& e : one[part].asArray()) mine.push_back(e.dump());
        for (const auto& e : combined[part].asArray())
            if (e["representation"].asString() == simReprName(repr)) theirs.push_back(e.dump());
        ND_CHECK(!mine.empty() && mine == theirs);
    }
    return 0;
}

int writeGoldens(const std::string& fixtures, const std::string& dir) {
    const auto songs = frozenSongs(fixtures);
    ND_CHECK(songs.size() == 24);
    for (SimRepr r : {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset}) std::ofstream(goldenPath(dir, r), std::ios::binary) << goldenText(songs, r);
    const auto altered = alteredSongs(songs);
    ND_CHECK(altered.ok);
    std::ofstream(dir + "/copies.tsv", std::ios::binary) << altered.manifest;
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2701_near_dup_check, int argc, char** argv) {
    const std::string c = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (c == "ac01") rc = ac01();
    if (c == "ac02") rc = ac02();
    if (c == "ac03") rc = ac03();
    if (argc > 3) {
        if (c == "ac04") rc = ac04(argv[2], argv[3]);
        if (c == "ac07_interval") rc = ac07(argv[2], argv[3], SimRepr::Interval);
        if (c == "ac07_contour") rc = ac07(argv[2], argv[3], SimRepr::Contour);
        if (c == "ac07_onset") rc = ac07(argv[2], argv[3], SimRepr::Onset);
        if (c == "--write-goldens") rc = writeGoldens(argv[2], argv[3]);
    }
    if (c == "ac05") rc = ac05();
    if (c == "ac06") rc = ac06();
    if (rc == 0) std::printf("mg2701 %s: OK\n", c.c_str());
    return rc;
}
