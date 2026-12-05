// MG-675 (R6-018): planted-transform suite. Plants the 7 transforms x 4 levels into the 24 frozen R6-004 songs
// (tests/fixtures/r6/main/songs, compiled with seed 20261203) with the frozen seeds of
// tests/fixtures/r6/main/planted-transform-seeds.json and checks: every label lists its planted occurrence and the
// output notes in the labelled window are exactly the planted notes (US1); byte-identical reruns, the seed is used,
// and the regenerated planted set equals the committed golden files tests/r6/transforms/labels/main-NN.json (US2);
// the verifier is clean on every planting and reports every corruption kind (US3); refusals and the lock rule.
// Qt-free; every preset incl. core-only.
// Usage: r6_transform_suite_check <tests/fixtures> <tests/r6/transforms/labels> [--write] [--midi-out DIR]
// prints "r6_transform_suite_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kCompileSeed = 20261203;
const std::set<std::string> kRefusalCodes = {"transform.unknown", "transform.bad_level", "transform.no_source",
                                             "transform.no_target", "transform.no_inner_voice"};

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::string stripCr(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

std::optional<Composition> compileSong(const fs::path& p) {
    auto r = mgl::parseAny(readFile(p));
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kCompileSeed;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

using NoteKey = std::tuple<Tick, Tick, int, int>;  // start, duration, pitch, velocity

// Output notes of track `trackId` that overlap [a, b).
std::vector<NoteKey> windowNotes(const Composition& c, std::int64_t trackId, Tick a, Tick b) {
    std::vector<NoteKey> out;
    for (const auto& t : c.tracks) {
        if (static_cast<std::int64_t>(t.id) != trackId) continue;
        for (const auto& n : t.notes)
            if (n.start < b && n.end() > a) out.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    }
    std::sort(out.begin(), out.end());
    return out;
}

bool anyContains(const std::vector<std::string>& v, const std::string& word) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& s) { return s.find(word) != std::string::npos; });
}

// Small synthetic song: `bars` bars of 4/4, a section, C-major chord per bar, tracks Lead (C5 area), Keys, Bass.
Composition synthetic(int bars, int leadNotesPerBar, bool withKeys) {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    c.sections.push_back(Section{"A", "verse", 0, bars, 0.5, 0.5, false});
    auto addTrack = [&](const char* name, TrackRole role, int ch, int base, int perBar) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = ch;
        const Tick step = 1920 / perBar;
        for (int b = 0; b < bars; ++b)
            for (int k = 0; k < perBar; ++k) {
                Note n;
                n.id = c.allocateId();
                n.start = b * 1920 + k * step;
                n.duration = step;
                n.pitch = base + (k * 2) % 7;
                n.velocity = 80 + k;
                t.notes.push_back(n);
            }
        c.tracks.push_back(t);
    };
    addTrack("LEAD", TrackRole::Lead, 0, 72, leadNotesPerBar);
    if (withKeys) addTrack("KEYS", TrackRole::Piano, 1, 60, 4);
    addTrack("BASS", TrackRole::Bass, 2, 40, 2);
    for (int b = 0; b < bars; ++b) c.chords.push_back(ChordEvent{b * 1920, 1920, "C", "I", 0, {0, 4, 7}, -1, false});
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_transform_suite_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_transform_suite_check <tests/fixtures> <labels dir> [--write] [--midi-out DIR]\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path labelsDir = argv[2];
    bool write = false;
    fs::path midiOut;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--write") write = true;
        else if (a == "--midi-out" && i + 1 < argc) midiOut = argv[++i];
        else { std::fprintf(stderr, "unknown argument %s\n", a.c_str()); return 2; }
    }

    // ---- names and order (FR-001) ----
    const std::vector<std::string> names = {"transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise", "fragment", "augment"};
    CHECK(plantTransforms().size() == names.size());
    for (std::size_t i = 0; i < names.size(); ++i) {
        CHECK(plantTransformName(plantTransforms()[i]) == names[i]);
        CHECK(plantTransformFromName(names[i]) == plantTransforms()[i]);
    }
    CHECK(!plantTransformFromName("invert").has_value());

    // ---- frozen seeds ----
    const auto seedsJson = Json::parse(readFile(fixtures / "r6" / "main" / "planted-transform-seeds.json"));
    CHECK(seedsJson.ok());
    std::map<std::pair<std::string, std::string>, std::uint64_t> seeds;
    for (const auto& e : seedsJson.value()["entries"].asArray())
        seeds[{e["song"].asString(), e["transform"].asString()}] = static_cast<std::uint64_t>(e["seed"].asInt());
    CHECK(seeds.size() == 24 * names.size());
    {
        std::vector<std::string> listed;
        for (const auto& t : seedsJson.value()["transforms"].asArray()) listed.push_back(t.asString());
        CHECK(listed == names);
    }

    // ---- songs ----
    std::vector<fs::path> songs;
    for (const auto& e : fs::directory_iterator(fixtures / "r6" / "main" / "songs"))
        if (e.path().extension() == ".mgl") songs.push_back(e.path());
    std::sort(songs.begin(), songs.end());
    CHECK(songs.size() == 24);
    if (write) fs::create_directories(labelsDir);
    if (!midiOut.empty()) fs::create_directories(midiOut);

    int planted = 0, refused = 0, corruptions = 0, seedUsed = 0;
    std::map<std::string, int> refusedBy;
    for (const auto& songPath : songs) {
        const std::string song = songPath.stem().string();
        const auto input = compileSong(songPath);
        CHECK_MSG(input.has_value(), song);
        Json set = Json::object();
        set["schema"] = kPlantedSetSchema;
        set["song"] = song;
        set["song_file"] = "tests/fixtures/r6/main/songs/" + songPath.filename().string();
        set["compile_seed"] = static_cast<std::int64_t>(kCompileSeed);
        set["seed_list"] = "tests/fixtures/r6/main/planted-transform-seeds.json";
        set["generator_version"] = kTransformSuiteVersion;
        set["input_sha256"] = compositionSha256(*input);
        Json plantings = Json::array();

        for (const auto& tname : names) {
            const std::uint64_t seed = seeds.at({song, tname});
            bool corrupted = false;
            for (int level = 1; level <= kPlantLevels; ++level) {
                const PlantRequest req{song, tname, level, seed};
                const std::string tag = song + " " + tname + " L" + std::to_string(level);
                auto r1 = plantTransform(*input, req);
                auto r2 = plantTransform(*input, req);
                CHECK_MSG(r1.ok() == r2.ok(), tag);
                if (!r1.ok()) {
                    // A refusal is a named error, the same on rerun, and recorded in the golden file (SC-001).
                    CHECK_MSG(kRefusalCodes.count(r1.error().code) == 1, tag + ": " + r1.error().code);
                    CHECK_MSG(r1.error().code == r2.error().code, tag);
                    Json e = Json::object();
                    e["status"] = "refused";  // explicit marker for E04 (no positive exists; lead decision 2026-12-05)
                    e["transform"] = tname;
                    e["level"] = level;
                    e["seed"] = static_cast<std::int64_t>(seed);
                    Json err = Json::object();
                    err["code"] = r1.error().code;
                    err["message"] = r1.error().message;
                    e["error"] = err;
                    plantings.push(e);
                    ++refused;
                    ++refusedBy[tname];
                    continue;
                }
                const auto& res = r1.value();
                // US2: byte-identical rerun.
                CHECK_MSG(toJson(res.output).dump() == toJson(r2.value().output).dump(), tag);
                CHECK_MSG(res.label.dump() == r2.value().label.dump(), tag);
                // US1: the label lists the planted occurrence; output notes in the window are exactly the planted notes.
                const Json& L = res.label;
                CHECK_MSG(L["schema"].asString() == kPlantedLabelsSchema, tag);
                CHECK_MSG(L["transform"].asString() == tname && L["level"].asInt() == level, tag);
                CHECK_MSG(static_cast<std::uint64_t>(L["seed"].asInt()) == seed, tag);
                CHECK_MSG(L["output_sha256"].asString() == compositionSha256(res.output), tag);
                CHECK_MSG(L["occurrences"].size() == 1, tag);
                for (const auto& occ : L["occurrences"].asArray()) {
                    CHECK_MSG(occ["type"].asString() == tname, tag);
                    CHECK_MSG(occ["bar"].asInt() >= 1 && occ["beat"].asInt() >= 1 && occ["bar_last"].asInt() >= occ["bar"].asInt(), tag);
                    std::vector<NoteKey> labelled;
                    for (const auto& n : occ["notes"].asArray())
                        labelled.emplace_back(n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt()),
                                              static_cast<int>(n["velocity"].asInt()));
                    std::sort(labelled.begin(), labelled.end());
                    CHECK_MSG(!labelled.empty(), tag);
                    CHECK_MSG(windowNotes(res.output, occ["track_id"].asInt(), occ["start_tick"].asInt(), occ["end_tick"].asInt()) == labelled, tag);
                }
                for (const auto& t : res.output.tracks)
                    for (const auto& n : t.notes) CHECK_MSG(n.pitch >= 0 && n.pitch <= 127, tag);
                // US3 AS1: the verifier agrees.
                const auto problems = verifyPlanting(*input, res.output, L);
                CHECK_MSG(problems.empty(), tag + ": " + (problems.empty() ? std::string() : problems.front()));
                plantings.push(L);
                ++planted;
                if (!midiOut.empty()) {
                    const auto bytes = midi::writeSmf(midi::compositionToSmf(res.output));
                    std::ofstream f(midiOut / (song + "." + tname + ".L" + std::to_string(level) + ".mid"), std::ios::binary);
                    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
                }

                // US3 AS2-AS4: corruptions are reported (once per song and transform, on its first planted level).
                if (corrupted) continue;
                corrupted = true;
                auto mutateNote = [&](const char* field, std::int64_t delta) {
                    Json bad = L;
                    Json& n0 = bad["occurrences"].mutArray()[0]["notes"].mutArray()[0];
                    n0[field] = n0[field].asInt() + delta;
                    return verifyPlanting(*input, res.output, bad);
                };
                auto p = mutateNote("pitch", 1);
                CHECK_MSG(anyContains(p, "occurrence 0"), tag + " pitch corruption");
                p = mutateNote("start", 1);
                CHECK_MSG(anyContains(p, "occurrence 0"), tag + " start corruption");
                {
                    Json bad = L;
                    Json& occ = bad["occurrences"].mutArray()[0];
                    std::int64_t other = -1;
                    for (const auto& t : input->tracks)
                        if (static_cast<std::int64_t>(t.id) != occ["track_id"].asInt()) { other = static_cast<std::int64_t>(t.id); break; }
                    occ["track_id"] = other;
                    CHECK_MSG(anyContains(verifyPlanting(*input, res.output, bad), "occurrence 0"), tag + " track corruption");
                }
                {
                    Composition extra = res.output;
                    Note n;
                    n.id = extra.allocateId();
                    n.start = 0;
                    n.duration = 120;
                    n.pitch = 1;
                    n.velocity = 64;
                    extra.tracks.front().notes.push_back(n);
                    extra.tracks.front().sortEvents();
                    CHECK_MSG(anyContains(verifyPlanting(*input, extra, L), "unlabelled"), tag + " added note");
                }
                {
                    Json bad = L;
                    Json& prm = bad["params"];
                    if (tname == "transpose") prm["semitones"] = prm["semitones"].asInt() + 1;
                    else if (tname == "re_rhythm") prm["changed"] = prm["changed"].asInt() + 1;
                    else if (tname == "ornament") prm["neighbour_semitones"] = 3;
                    else if (tname == "inner_voice") prm["octave_shift"] = prm["octave_shift"].asInt() + 12;
                    else if (tname == "reharmonise") prm["root_shift"] = (prm["root_shift"].asInt() + 1) % 12;
                    else if (tname == "fragment") prm["kept_notes"] = prm["kept_notes"].asInt() + 1;
                    else if (tname == "augment") prm["factor"] = "7/2";
                    CHECK_MSG(anyContains(verifyPlanting(*input, res.output, bad), "relation"), tag + " relation corruption");
                }
                corruptions += 5;
            }
        }
        // US2 AS3: the seed is used (another seed moves the source or the target).
        {
            auto a = plantTransform(*input, PlantRequest{song, "transpose", 1, seeds.at({song, "transpose"})});
            auto b = plantTransform(*input, PlantRequest{song, "transpose", 1, seeds.at({song, "transpose"}) + 7});
            if (a.ok() && b.ok() &&
                (a.value().label["source"]["start_tick"].asInt() != b.value().label["source"]["start_tick"].asInt() ||
                 a.value().label["occurrences"].asArray()[0]["start_tick"].asInt() != b.value().label["occurrences"].asArray()[0]["start_tick"].asInt()))
                ++seedUsed;
        }

        set["plantings"] = plantings;
        const std::string text = set.dump(1) + "\n";
        const fs::path golden = labelsDir / (song + ".json");
        if (write) {
            std::ofstream f(golden, std::ios::binary);
            f << text;
        } else {
            CHECK_MSG(fs::exists(golden), golden.string());
            CHECK_MSG(stripCr(readFile(golden)) == text, "golden differs: " + golden.filename().string());
        }
    }
    std::printf("planted %d, refused %d, corruptions %d, seed used on %d/24 songs\n", planted, refused, corruptions, seedUsed);
    for (const auto& [t, n] : refusedBy) std::printf("  refused %s: %d\n", t.c_str(), n);
    CHECK(planted + refused == 24 * 7 * kPlantLevels);
    // Each transform plants at every level on at least 20 of the 24 songs (refusals are listed in the golden files).
    for (const auto& [t, n] : refusedBy) CHECK_MSG(n <= 4 * kPlantLevels, t);
    CHECK(planted >= 660);  // generator version 1 plants 670 of 672 (2 ornament level-4 refusals, listed in the goldens)
    CHECK(seedUsed >= 12);

    // ---- refusals (spec US1 AS3-AS4, FR-006) ----
    {
        const Composition c = synthetic(8, 4, true);
        auto r = plantTransform(c, PlantRequest{"syn", "invert", 1, 1});
        CHECK(!r.ok() && r.error().code == "transform.unknown");
        r = plantTransform(c, PlantRequest{"syn", "transpose", 0, 1});
        CHECK(!r.ok() && r.error().code == "transform.bad_level");
        r = plantTransform(c, PlantRequest{"syn", "transpose", 5, 1});
        CHECK(!r.ok() && r.error().code == "transform.bad_level");
        for (const auto& t : names) {
            auto ok = plantTransform(c, PlantRequest{"syn", t, 2, 11});
            CHECK_MSG(ok.ok(), t + (ok.ok() ? std::string() : ": " + ok.error().code));
            CHECK_MSG(verifyPlanting(c, ok.value().output, ok.value().label).empty(), t);
        }
        r = plantTransform(synthetic(8, 4, false), PlantRequest{"syn", "inner_voice", 1, 1});
        CHECK(!r.ok() && r.error().code == "transform.no_inner_voice");
        Composition sparse = synthetic(8, 4, true);  // top voice with 2 notes in the whole song: no window of 1, 2 or 4 bars
        sparse.tracks[0].notes.resize(2);
        r = plantTransform(sparse, PlantRequest{"syn", "transpose", 1, 1});
        CHECK(!r.ok() && r.error().code == "transform.no_source");
        r = plantTransform(synthetic(1, 4, true), PlantRequest{"syn", "transpose", 1, 1});
        CHECK(!r.ok() && r.error().code == "transform.no_target");
    }
    // ---- locks (FR-011) ----
    {
        Composition c = synthetic(8, 4, true);
        c.tracks[0].locked = true;
        auto r = plantTransform(c, PlantRequest{"syn", "transpose", 1, 1});
        CHECK(!r.ok() && r.error().code == "transform.no_target");
        Composition d = synthetic(8, 4, true);
        Note& lockedNote = d.tracks[0].notes[5 * 4 + 1];  // bar 6
        lockedNote.locked = true;
        const Note keep = lockedNote;
        for (std::uint64_t s = 1; s <= 40; ++s) {
            auto p = plantTransform(d, PlantRequest{"syn", names[s % names.size()], 1 + static_cast<int>(s % 4), s});
            if (!p.ok()) continue;
            const auto& occ = p.value().label["occurrences"].asArray()[0];
            if (occ["track_id"].asInt() == static_cast<std::int64_t>(d.tracks[0].id))
                CHECK(!(keep.start < occ["end_tick"].asInt() && keep.end() > occ["start_tick"].asInt()));
            const auto& out = p.value().output.tracks[0].notes;
            CHECK(std::find(out.begin(), out.end(), keep) != out.end());
        }
    }

    std::printf("r6_transform_suite_check: OK\n");
    return 0;
}
