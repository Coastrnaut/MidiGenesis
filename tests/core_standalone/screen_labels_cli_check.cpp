// MG-3382 cli.screen_local_summary and MG-3383 cli.screen_common_label, the way a person gets them: songs and references are
// files, `studio screen --references REFS --score SONG` runs in process (mg_studio_cli).
// Usage: screen_labels_cli_check <local_summary | common_label> <scratch dir>.
#include "mg_test_main.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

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

using Line = std::vector<int>;  // pitches of quarter notes

// Made-up pitches in the octave from `low`, no two neighbours equal.
Line wander(std::uint32_t seed, int count, int low) {
    Line out;
    std::uint32_t state = seed;
    while (static_cast<int>(out.size()) < count) {
        state = state * 1664525u + 1013904223u;
        const int pitch = low + static_cast<int>((state >> 16) % 12);
        if (out.empty() || out.back() != pitch) out.push_back(pitch);
    }
    return out;
}

Line operator+(Line a, const Line& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

Line firstOf(const Line& line, int count) { return Line(line.begin(), line.begin() + count); }

bool save(const fs::path& file, const Line& line) {
    Composition c;
    c.title = file.stem().string();
    c.key = KeySignature{0, "major"};
    Track t;
    t.id = 1;
    t.name = "LINE";
    t.role = TrackRole::Lead;
    StableId id = 10;
    for (const int pitch : line) {
        Note n;
        n.id = id++;
        n.start = static_cast<Tick>(t.notes.size()) * 480;
        n.duration = 480;
        n.pitch = pitch;
        t.notes.push_back(n);
    }
    c.tracks.push_back(std::move(t));
    c.nextId = id;
    return saveProject(file.string(), c).ok();
}

// The references file: every name is a song file beside it.
void writeManifest(const fs::path& file, const std::vector<std::string>& sources, const std::vector<std::string>& background) {
    const auto list = [](const std::vector<std::string>& names) {
        Json a = Json::array();
        for (const auto& n : names)
            a.push(Json(JsonObject{{"label", Json(n)}, {"provenance", Json("original")}, {"file", Json(n + ".mgproj")}}));
        return a;
    };
    Json m = Json::object();
    m["schema"] = "midigenesis.screen_references/1";
    m["sources"] = list(sources);
    if (!background.empty()) m["background"] = list(background);
    std::ofstream(file, std::ios::binary) << m.dump();
}

Json screen(const fs::path& references, const fs::path& song, const std::vector<std::string>& extra = {}) {
    std::vector<std::string> args = {"studio", "screen", "--references", references.string(), "--score", song.string(), "--clock", "2026-01-01T00:00:00Z",
                                     "--seed", "1", "--json"};
    args.insert(args.end(), extra.begin(), extra.end());
    std::ostringstream out, err;
    std::istringstream in;
    st::Host h;
    h.program = "screen_labels_cli_check";
    const int code = st::run(args, h, out, err, in, st::builtinRegistry());
    auto j = Json::parse(out.str());
    if (code != 0 || !j.ok()) {
        std::fprintf(stderr, "exit %d: %s %s\n", code, out.str().c_str(), err.str().c_str());
        return Json();
    }
    return j.value()["result"];
}

int localSummary(const fs::path& dir) {
    const Line reference = wander(5, 64, 48);
    Line quote(reference.begin() + 16, reference.begin() + 32);
    quote[7] += 1;  // one of 16 notes changed
    CHECK(save(dir / "reference.mgproj", reference) && save(dir / "other.mgproj", wander(81, 64, 72)));
    CHECK(save(dir / "song.mgproj", wander(71, 16, 96) + quote + wander(72, 16, 96)));
    writeManifest(dir / "refs.json", {"reference", "other"}, {});
    const Json r = screen(dir / "refs.json", dir / "song.mgproj", {"--mode", "combined"});
    CHECK(r.isObject() && r["local_summary"].asArray().size() == 2);
    const Json& s = r["local_summary"].asArray()[0];
    CHECK(s["source"].asString() == "reference" && s["status"].asString() == "local_under_global");
    CHECK(s["maximum_run"]["song_bars"].dump() == "[5,8]" && s["maximum_run"]["reference_bars"].dump() == "[5,8]");
    CHECK(s["statement"].asString() ==
          "local match under the global threshold: longest 15 equal notes with 1 changed between them (16 beats) in 1 place, 15 notes in all");
    CHECK(r["local_summary"].asArray()[1]["statement"].asString() == "no local match");
    // A threshold given by the person is the one the summary speaks of.
    const Json low = screen(dir / "refs.json", dir / "song.mgproj", {"--mode", "combined", "--threshold", "0.05"});
    CHECK(low.isObject() && low["local_summary"].asArray()[0]["status"].asString() == "global_and_local");
    CHECK(low["local_summary"].asArray()[0]["global"]["threshold_status"].asString() == "caller_set");
    CHECK(!screen(dir / "refs.json", dir / "song.mgproj").contains("local_summary"));  // the default mode is unchanged
    return 0;
}

int commonLabel(const fs::path& dir) {
    const Line motif = wander(31, 16, 48);
    CHECK(save(dir / "song.mgproj", motif) && save(dir / "reference.mgproj", motif + wander(32, 16, 72)));
    CHECK(save(dir / "whole 1.mgproj", motif) && save(dir / "whole 2.mgproj", motif));
    CHECK(save(dir / "opening 1.mgproj", firstOf(motif, 7) + wander(33, 12, 96)) && save(dir / "opening 2.mgproj", firstOf(motif, 7) + wander(34, 12, 96)));
    CHECK(save(dir / "seven notes.mgproj", firstOf(motif, 7) + wander(35, 40, 72)));

    writeManifest(dir / "common.json", {"reference", "seven notes"}, {"whole 1", "whole 2"});
    const Json common = screen(dir / "common.json", dir / "song.mgproj");
    CHECK(common.isObject() && common["matches"].size() == 2 && common["outcome"].asString() == "hit");
    const Json& pattern = common["matches"].asArray()[0];
    CHECK(pattern["source"].asString() == "reference" && pattern["hit"].asBool());
    CHECK(pattern["classification"]["label"].asString() == "common_pattern" && pattern["classification"]["sources"].asArray().size() == 2);
    CHECK(pattern["classification"]["sources"].asArray()[0]["label"].asString() == "whole 1");
    CHECK(common["matches"].asArray()[1]["classification"]["label"].asString() == "no_hit");

    writeManifest(dir / "copy.json", {"reference"}, {"opening 1", "opening 2"});
    const Json copy = screen(dir / "copy.json", dir / "song.mgproj");
    CHECK(copy.isObject() && copy["matches"].size() == 1);
    CHECK(copy["matches"].asArray()[0]["classification"]["label"].asString() == "near_copy");
    CHECK(copy["matches"].asArray()[0]["classification"]["sources"].asArray().size() == 2);

    writeManifest(dir / "plain.json", {"reference"}, {});
    const Json plain = screen(dir / "plain.json", dir / "song.mgproj");
    CHECK(plain.isObject() && plain["matches"].size() == 1 && plain["matches"].asArray()[0]["hit"].asBool());
    CHECK(!plain["matches"].asArray()[0].contains("classification"));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(screen_labels_cli_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: screen_labels_cli_check <local_summary | common_label> <scratch dir>\n");
        return 2;
    }
    const std::string which = argv[1];
    const fs::path dir = argv[2];
    fs::remove_all(dir);
    fs::create_directories(dir);
    const int rc = which == "local_summary" ? localSummary(dir) : which == "common_label" ? commonLabel(dir) : 2;
    if (rc == 0) std::printf("screen_labels_cli_check %s: OK\n", which.c_str());
    return rc;
}
