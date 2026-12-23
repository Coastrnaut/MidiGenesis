// MG-4196 core.album_dup_hints_*: the album duplicate guard shows weak signs as hints and masks bent reprises, while the
// stored verdict keeps its meaning (E31's duplicate_flags and the autonomous album's fault locator count it).
//   album_dup_hints_check contour <tests/fixtures>  a contour-only pair: verdict flagged, level worth_a_look, flags listed,
//                                                    album level, findings worded as a hint, flagged count unchanged (AC-1)
//   album_dup_hints_check mode <tests/fixtures>     a line and its copy from major to minor: flagged, a contour flag (AC-2)
//   album_dup_hints_check bent <tests/fixtures>     four reprises of the bible motif with two notes moved by 1 and 2
//                                                    semitones: masked as bent, pair clear; near misses not masked (AC-3)
//   album_dup_hints_check same <tests/fixtures>     an album without hints: no level, kind or hints_version key (AC-4)
//   album_dup_hints_check studio <tests/fixtures> <scratch>  `studio album duplicates --json` in process: the level rule
//                                                    holds on the command's report (memory workspace, planted songs)
// Songs: frozen plan item 004 songs (tests/fixtures/r6/main/songs) with lines planted by the test, and MG-3824's planted
// album (tests/fixtures/album_stage/planted, read only). Each check runs on the real output, then on a copy with its
// planted fault, which must be rejected. Each prints "album_dup_hints_check: OK <mode>". Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "album_dup_fixture.h"
#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/composer/album_findings.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                             \
    do {                                                                                               \
        if (!(cond)) {                                                                                 \
            ++g_failures;                                                                              \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                              \
    } while (0)

// The direction pattern of the planted lines (15 steps, 10 distinct 6-step windows): U U D U D D U U U D D U D U D.
const std::vector<int> kDirections = {1, 1, -1, 1, -1, -1, 1, 1, 1, -1, -1, 1, -1, 1, -1};

// A line of 16 notes from `startPitch` following kDirections with steps `up` / `down` semitones; durations in quarters x 2
// repeat `halves`.
std::vector<Note> line(int ppq, int startPitch, int up, int down, const std::vector<int>& halves) {
    std::vector<Note> out;
    Tick t = 0;
    int pitch = startPitch;
    for (std::size_t i = 0; i <= kDirections.size(); ++i) {
        Note n;
        n.start = t;
        n.duration = static_cast<Tick>(halves[i % halves.size()]) * ppq / 2;
        n.pitch = pitch;
        out.push_back(n);
        t += n.duration;
        if (i < kDirections.size()) pitch += kDirections[i] > 0 ? up : -down;
    }
    return out;
}

// The same directions on C major degrees (one degree per step), or the copy with E, A and B lowered (C minor).
std::vector<Note> scaleLine(int ppq, bool minor) {
    static const int major[] = {0, 2, 4, 5, 7, 9, 11};
    static const int minorSteps[] = {0, 2, 3, 5, 7, 8, 10};
    std::vector<Note> out;
    int degree = 7;  // C5
    for (std::size_t i = 0; i <= kDirections.size(); ++i) {
        Note n;
        n.start = static_cast<Tick>(i) * ppq;
        n.duration = ppq;
        n.pitch = 60 + 12 * (degree / 7) + (minor ? minorSteps : major)[degree % 7];
        out.push_back(n);
        if (i < kDirections.size()) degree += kDirections[i];
    }
    return out;
}

std::vector<Composition> frozenSongs(const fs::path& fixtures) {
    std::vector<Composition> out;
    for (const char* n : {"main-01", "main-02", "main-03", "main-04"}) {
        auto c = dupfix::compileSong(fixtures / "r6/main/songs" / (std::string(n) + ".mgl"));
        if (!c) return {};
        out.push_back(std::move(*c));
    }
    return out;
}

std::size_t flaggedCount(const Json& rep) {
    std::size_t n = 0;
    for (const auto& p : rep["pairs"].asArray()) n += p["verdict"].asString() == "flagged";
    return n;
}

// AC-1 on a report JSON with one pair: verdict flagged as before, level worth_a_look, every flag a contour flag listed with
// value and threshold, the album level set, and the number of flagged pairs equal to the number of pairs with flags (what
// E31 counts). Empty = no defect.
std::string contourDefect(const Json& rep) {
    if (rep["pairs"].asArray().size() != 1) return "expected one pair";
    const Json& p = rep["pairs"].asArray()[0];
    if (p["verdict"].asString() != "flagged") return "the stored verdict is '" + p["verdict"].asString() + "', not flagged";
    if (p["level"].asString() != "worth_a_look") return "the pair has no level worth_a_look";
    if (p["flags"].asArray().empty()) return "the pair lists no flag";
    for (const auto& f : p["flags"].asArray()) {
        if (f["representation"].asString() != "contour") return "a " + f["representation"].asString() + " flag in a contour-only pair";
        if (!f["value"].isNumber() || !f["threshold"].isNumber()) return "a flag without value or threshold";
    }
    if (rep["level"].asString() != "worth_a_look") return "the album has no level worth_a_look";
    if (rep["verdict"].asString() != "flagged") return "the album verdict changed";
    if (rep["detector"]["hints_version"].asString() != kAlbumDupHintsVersion) return "detector.hints_version missing";
    std::size_t withFlags = 0;
    for (const auto& q : rep["pairs"].asArray()) withFlags += !q["flags"].asArray().empty();
    if (flaggedCount(rep) != withFlags) return "the count of flagged pairs differs from the count of pairs with flags";
    return {};
}

int modeContour(const fs::path& fixtures) {
    auto songs = frozenSongs(fixtures);
    EXPECT(songs.size() == 4, "frozen songs compile");
    if (songs.size() != 4) return 1;
    const int ppq = songs[1].timeMap.ppq();
    Composition a = songs[1], b = songs[3];
    motiffix::plant(a, "line", line(ppq, 60, 2, 2, {2}), 5);      // quarters, steps of 2
    motiffix::plant(b, "line", line(ppq, 55, 5, 7, {3, 1}), 13);  // the same directions, other steps and rhythm
    auto r = albumDuplicates({{"two", &a}, {"four", &b}}, {});
    EXPECT(r.ok(), "the guard runs");
    if (!r.ok()) return 1;
    for (const auto& f : r->pairs[0].flags)
        std::printf("flag %s %s %.4f >= %.2f\n", f.kind.c_str(), simReprName(f.repr), f.value, f.threshold);
    const Json rep = albumDuplicatesJson(r.value());
    const std::string d = contourDefect(rep);
    EXPECT(d.empty(), "contour-only pair: " + d);

    // Album findings: as many near_duplicate findings as flags (as before), each worded as a hint.
    album::Album al;
    al.title = "hints";
    for (const char* id : {"two", "four"}) {
        album::Track t;
        t.id = id;
        t.title = id;
        al.tracks.push_back(t);
    }
    auto found = album::albumFindings(al, {&a, &b}, {});
    EXPECT(found.ok(), "album findings run");
    if (found.ok()) {
        std::size_t near = 0;
        for (const auto& f : found->findings) {
            if (f.kind != "near_duplicate") continue;
            ++near;
            EXPECT(f.statement.rfind("worth a look: contour resembles ", 0) == 0, "finding statement: " + f.statement);
        }
        EXPECT(near == r->pairs[0].flags.size() && found->nearDuplicate == near, "one finding per flag, as before");
    }

    // Planted fault: today's output, the stored verdict without the level (pair and album).
    Json planted = rep;
    planted.mutObject().erase("level");
    Json pairs = Json::array();
    for (Json p : rep["pairs"].asArray()) {
        p.mutObject().erase("level");
        pairs.push(std::move(p));
    }
    planted["pairs"] = std::move(pairs);
    EXPECT(!contourDefect(planted).empty(), "planted fault (verdict without the level) rejected");
    return 0;
}

int modeMode(const fs::path& fixtures) {
    auto songs = frozenSongs(fixtures);
    EXPECT(songs.size() == 4, "frozen songs compile");
    if (songs.size() != 4) return 1;
    const int ppq = songs[1].timeMap.ppq();
    Composition a = songs[1], b = songs[3];
    motiffix::plant(a, "line", scaleLine(ppq, false), 5);
    motiffix::plant(b, "line", scaleLine(ppq, true), 13);
    auto r = albumDuplicates({{"two", &a}, {"four", &b}}, {});
    EXPECT(r.ok(), "the guard runs");
    if (!r.ok()) return 1;
    const auto& p = r->pairs[0];
    bool contour = false;
    for (const auto& f : p.flags) contour = contour || f.repr == SimRepr::Contour;
    std::printf("mode copy: verdict %s, level '%s', %zu flags\n", p.verdict.c_str(), p.level.c_str(), p.flags.size());
    EXPECT(p.verdict == "flagged", "a copy in another mode is never clear");
    EXPECT(contour, "its contour flag is listed");
    return 0;
}

// Two uses of `pitches` as quarters, one after the other (16 notes: four bars each), from 1-based `bar` on track "motif":
// together they fill one eight-bar section. `drop`: the note left out of each use (-1: none).
void plantUses(Composition& c, const std::vector<int>& pitches, int bar, int drop = -1) {
    auto notes = motiffix::motifNotes(c.timeMap.ppq(), pitches, std::vector<int>(pitches.size(), 2));
    if (drop >= 0) notes.erase(notes.begin() + drop);
    for (int use = 0; use < 2; ++use) motiffix::plant(c, "motif", notes, bar + 4 * use);
}

std::size_t bentEntries(const Json& rep, const std::string& song) {
    std::size_t n = 0;
    for (const auto& m : rep["masked"].asArray()) n += m["song"].asString() == song && m["kind"].asString() == "bent";
    return n;
}

// AC-3 on the report of the bent album: two bent entries in song "four" and the pair clear. Empty = no defect.
std::string bentDefect(const Json& rep) {
    if (bentEntries(rep, "four") != 2) return std::to_string(bentEntries(rep, "four")) + " bent entries in four, expected 2";
    if (rep["pairs"].asArray().size() != 1 || rep["pairs"].asArray()[0]["verdict"].asString() != "clear") return "the pair is not clear";
    if (rep["detector"]["hints_version"].asString() != kAlbumDupHintsVersion) return "detector.hints_version missing";
    return {};
}

int modeBent(const fs::path& fixtures) {
    auto songs = frozenSongs(fixtures);
    EXPECT(songs.size() == 4, "frozen songs compile");
    if (songs.size() != 4) return 1;
    const int ppq = songs[1].timeMap.ppq();
    // The motif: the direction pattern of the planted lines in whole tones. It is long enough for a span to be compared: a
    // span needs 8 different windows of 6 steps, which a motif of 5 notes, repeated, never gives.
    const std::vector<int> tune = {60, 62, 64, 62, 64, 62, 60, 62, 64, 66, 64, 62, 64, 62, 64, 62};
    const AlbumMotifInput hook{"HOOK", motiffix::motifNotes(ppq, tune, std::vector<int>(tune.size(), 2))};
    // The reprise as FOLLOW HARMONY leaves it: four notes moved by one or two semitones, 12 of 16 exact, each step still in
    // its direction, so that without the motif the contour gives the pair away.
    const std::vector<int> bent = {60, 63, 64, 62, 64, 62, 58, 62, 64, 68, 64, 62, 65, 62, 64, 62};
    Composition a = songs[1], b = songs[3];
    plantUses(a, tune, 5);
    plantUses(b, bent, 13);
    auto declared = albumDuplicates({{"two", &a}, {"four", &b}}, {hook});
    EXPECT(declared.ok(), "the guard runs");
    if (!declared.ok()) return 1;
    const Json rep = albumDuplicatesJson(declared.value());
    for (const auto& m : declared->masked)
        std::printf("masked %s %s bars %d-%d notes %zu %s\n", m.song.c_str(), m.track.c_str(), m.bar, m.barLast, m.notes, m.kind.c_str());
    const std::string d = bentDefect(rep);
    EXPECT(d.empty(), "bent reprise: " + d);
    for (const auto& m : rep["masked"].asArray())
        if (m["kind"].asString() == "bent") EXPECT(m["notes"].asInt() == 16 && m["track"].asString() == "motif", "a bent use masks its 16 notes");

    // Without the bible motif the pair is not clear: the mask is what clears it.
    auto undeclared = albumDuplicates({{"two", &a}, {"four", &b}}, {});
    EXPECT(undeclared.ok() && undeclared->pairs[0].verdict != "clear", "without the motif the pair is not clear");

    // Planted fault: the present mask, which leaves the bent reprises in.
    Json planted = rep;
    Json kept = Json::array();
    for (const auto& m : rep["masked"].asArray())
        if (m["kind"].asString() != "bent") kept.push(m);
    planted["masked"] = std::move(kept);
    EXPECT(!bentDefect(planted).empty(), "planted fault (bent reprises unmasked) rejected");

    // Near misses: a note moved by 3 semitones, and a note left out. Neither is masked as bent.
    for (int miss = 0; miss < 2; ++miss) {
        Composition c = songs[3];
        auto pitches = bent;
        if (miss == 0) pitches[3] = tune[3] - 3;
        plantUses(c, pitches, 13, miss == 1 ? 3 : -1);
        auto r = albumDuplicates({{"two", &a}, {"four", &c}}, {hook});
        EXPECT(r.ok(), "the guard runs on a near miss");
        if (r.ok())
            EXPECT(bentEntries(albumDuplicatesJson(r.value()), "four") == 0, miss == 0 ? "a note moved by 3 is not bent" : "a missing note is not bent");
    }
    return 0;
}

// AC-4: no level, no kind, no hints_version, and the verdict words of today. Empty = no defect.
std::string sameDefect(const Json& rep) {
    if (rep.contains("level")) return "album level present";
    if (rep["detector"].contains("hints_version")) return "detector.hints_version present";
    if (rep["verdict"].asString() != "flagged" && rep["verdict"].asString() != "clear") return "album verdict '" + rep["verdict"].asString() + "'";
    for (const auto& m : rep["masked"].asArray())
        if (m.contains("kind")) return "a masked entry with a kind";
    for (const auto& p : rep["pairs"].asArray()) {
        if (p.contains("level")) return "a pair with a level";
        const std::string v = p["verdict"].asString();
        if (v != (p["flags"].asArray().empty() ? "clear" : "flagged")) return "pair verdict '" + v + "'";
    }
    return {};
}

int modeSame(const fs::path& fixtures) {
    auto songs = frozenSongs(fixtures);
    EXPECT(songs.size() == 4, "frozen songs compile");
    if (songs.size() != 4) return 1;
    auto r = albumDuplicates({{"one", &songs[0]}, {"three", &songs[2]}}, {});
    EXPECT(r.ok(), "the guard runs");
    if (!r.ok()) return 1;
    const Json rep = albumDuplicatesJson(r.value());
    const std::string d = sameDefect(rep);
    EXPECT(d.empty(), "album without hints: " + d);
    // Planted fault: the stored verdict replaced by the level.
    Json planted = rep;
    planted["verdict"] = "worth_a_look";
    EXPECT(!sameDefect(planted).empty(), "planted fault (verdict changed to the level) rejected");
    return 0;
}

// The level rule on any report: a pair has level worth_a_look exactly when it has flags and all are contour flags; its
// verdict is flagged with any flag, else clear; hints_version appears only with a level or a bent entry. Empty = no defect.
std::string ruleDefect(const Json& rep) {
    bool any = false;
    for (const auto& p : rep["pairs"].asArray()) {
        bool contourOnly = !p["flags"].asArray().empty();
        for (const auto& f : p["flags"].asArray()) contourOnly = contourOnly && f["representation"].asString() == "contour";
        if (contourOnly != (p["level"].asString() == "worth_a_look"))
            return "pair " + p["a"].asString() + "-" + p["b"].asString() + " breaks the level rule";
        if (p["verdict"].asString() != (p["flags"].asArray().empty() ? "clear" : "flagged")) return "a pair verdict changed";
        any = any || contourOnly;
    }
    for (const auto& m : rep["masked"].asArray()) any = any || m["kind"].asString() == "bent";
    if (any != rep["detector"].contains("hints_version")) return "hints_version does not match the hints";
    return {};
}

int modeStudio(const fs::path& fixtures, const fs::path& scratch) {
    const fs::path planted = fixtures / "album_stage/planted";
    auto store = std::make_unique<ws::MemoryWorkspaceStore>();
    EXPECT(ws::WorkspaceService::create(*store, "hints").ok(), "workspace created");
    fs::create_directories(scratch / "hints");
    const std::string dir = (scratch / "hints").generic_string();
    const auto run = [&](std::vector<std::string> words, Json* env) {
        st::Host h;
        h.program = "album_dup_hints_check";
        h.openProject = [&store](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), store.get());  // non-owning
            return a;
        };
        words.insert(words.begin(), "studio");
        words.push_back("--project");
        words.push_back(dir);
        words.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        const int code = st::run(words, h, out, err, in);
        if (env)
            if (auto j = Json::parse(out.str()); j.ok()) *env = j.value();
        if (code != 0) std::fprintf(stderr, "%s\n%s\n", out.str().c_str(), err.str().c_str());
        return code;
    };
    EXPECT(run({"album", "create", "--file", (planted / "album.json").generic_string()}, nullptr) == 0, "album create");
    for (const auto& [file, id] : std::vector<std::pair<std::string, std::string>>{{"one.mgl", "one"}, {"two-whole-tone-up.mgl", "two"}})
        EXPECT(run({"album", "add-track", "--mgl", (planted / file).generic_string(), "--id", id}, nullptr) == 0, "add-track " + file);
    Json env;
    EXPECT(run({"album", "duplicates"}, &env) == 0, "album duplicates");
    const Json& res = env["result"];
    EXPECT(res["outcome"].asString() == res["report"]["verdict"].asString(), "the outcome is the stored verdict");
    const std::string d = ruleDefect(res["report"]);
    EXPECT(d.empty(), "studio report: " + d);
    // Planted fault: the first pair's level dropped (today's output) when it is contour-only, else a level put on it.
    Json planted2 = res["report"];
    Json pairs = Json::array();
    bool changed = false;
    for (Json p : res["report"]["pairs"].asArray()) {
        if (!changed) {
            if (p.contains("level")) p.mutObject().erase("level");
            else p["level"] = "worth_a_look";
            changed = true;
        }
        pairs.push(std::move(p));
    }
    planted2["pairs"] = std::move(pairs);
    EXPECT(changed, "the report has a pair");
    EXPECT(!changed || !ruleDefect(planted2).empty(), "planted fault (level rule broken) rejected");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_dup_hints_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: album_dup_hints_check contour|mode|bent|same|studio <tests/fixtures> [scratch]\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fixtures = argv[2];
    int rc = 2;
    if (mode == "contour") rc = modeContour(fixtures);
    else if (mode == "mode") rc = modeMode(fixtures);
    else if (mode == "bent") rc = modeBent(fixtures);
    else if (mode == "same") rc = modeSame(fixtures);
    else if (mode == "studio" && argc >= 4) rc = modeStudio(fixtures, argv[3]);
    if (rc != 0 || g_failures != 0) {
        std::fprintf(stderr, "album_dup_hints_check: %d failure(s) in %s\n", g_failures, mode.c_str());
        return 1;
    }
    std::printf("album_dup_hints_check: OK %s\n", mode.c_str());
    return 0;
}
