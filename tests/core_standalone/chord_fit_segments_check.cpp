// MG-3375 evaluation.chord_fit_segments: the chord fit of a song part by part, the way a person reads it. Songs are saved
// as .mgproj and read with `studio adherence --plan PLAN --score SONG --segments` (mg_studio_cli, in process), as text and
// with --json, and through the MCP tool evaluate.adherence:
//  - an E held over a bar of C and a bar of G has two parts, a chord tone of C and none of G, each one bar long;
//  - a bar of F and a bar of eight eighths E over C read 0.5 by time and 0.888889 by count;
//  - two tracks with one name are told apart by track_index;
//  - without the flag the report is the flagged one without its new keys;
//  - MG-3380: a suspension names the note it resolves to and is not flagged, a leap to a wrong note is, and a walking bass
//    has four passing tones and nothing flagged;
//  - MCP lists the same segments with a plan and refuses `segments` without one.
// Usage: chord_fit_segments_check <source dir> <scratch dir>. Prints "chord_fit_segments_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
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

constexpr Tick kBar = 1920;  // 480 ppq, 4/4

const char* const kPlan = "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS { TYPE VERSE; HARMONY h }\nHARMONY h { C | G }\n"
                          "TRACK PAD { ROLE pad; ENGINE pad_voice_led; FOLLOW HARMONY h }\n";

ChordEvent chord(Tick start, Tick len, int root, std::vector<int> pcs, const char* symbol) {
    ChordEvent c;
    c.start = start;
    c.duration = len;
    c.root = root;
    c.bass = root;
    c.pitchClasses = std::move(pcs);
    c.symbol = symbol;
    return c;
}

struct N {
    Tick start, duration;
    int pitch;
};

Track lead(StableId id, const std::vector<N>& notes) {
    Track t;
    t.id = id;
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    StableId nid = id * 100;
    for (const N& n : notes) {
        Note x;
        x.id = nid++;
        x.start = n.start;
        x.duration = n.duration;
        x.pitch = n.pitch;
        t.notes.push_back(x);
    }
    return t;
}

Composition song(std::vector<ChordEvent> chords, std::vector<Track> tracks) {
    Composition c;
    c.title = "segments";
    c.key = KeySignature{0, "major"};
    c.chords = std::move(chords);
    c.tracks = std::move(tracks);
    c.nextId = 100000;
    return c;
}

struct Ran {
    int code = -1;
    std::string out;
    Json result;
};

Ran adherence(const fs::path& plan, const fs::path& score, const std::vector<std::string>& extra) {
    std::vector<std::string> args = {"studio", "adherence", "--plan", plan.string(), "--score", score.string(), "--clock", "2026-01-01T00:00:00Z", "--seed", "1"};
    args.insert(args.end(), extra.begin(), extra.end());
    std::ostringstream out, err;
    std::istringstream in;
    st::Host h;
    h.program = "chord_fit_segments_check";
    Ran r;
    r.code = st::run(args, h, out, err, in, st::builtinRegistry());
    r.out = out.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.result = j.value()["result"];
    if (r.code != 0) std::fprintf(stderr, "exit %d: %s %s\n", r.code, r.out.c_str(), err.str().c_str());
    return r;
}

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// MG-3380: what the person reads of a suspension, a wrong note, a walking bass and a song without chords.
int classesOfNonChordTones(const fs::path& plan, const fs::path& scratch) {
    constexpr Tick kBeat = kBar / 4;
    const fs::path file = scratch / "classes.mgproj";
    const auto read = [&](const Composition& c) {
        return saveProject(file.string(), c).ok() ? adherence(plan, file, {"--segments", "--json"}) : Ran{};
    };
    const ChordEvent c0 = chord(0, kBar, 0, {0, 4, 7}, "C");

    // C held into the bar of G, then B.
    const Ran a = read(song({c0, chord(kBar, kBar, 7, {7, 11, 2}, "G")}, {lead(10, {{0, kBar + kBeat, 72}, {kBar + kBeat, 3 * kBeat, 71}})}));
    CHECK(a.code == 0 && a.result["chord_fit"]["segments"].asArray().size() == 3);
    const Json& tone = a.result["chord_fit"]["segments"].asArray()[0];
    CHECK(tone["chord_tone"].asBool() && !tone.contains("class") && !tone.contains("flag"));
    const Json& held = a.result["chord_fit"]["segments"].asArray()[1];
    CHECK(held["class"].asString() == "suspension" && held["flag"].asString() == "advisory");
    CHECK(held["reason"].asString() == "held from the previous chord, where it was a chord tone, and resolves by step down");
    CHECK(held["resolves_to"]["pitch"].asInt() == 71 && held["resolves_to"]["start"].asInt() == kBar + kBeat);
    const Json& rowA = a.result["chord_fit"]["tracks"].asArray()[0];
    CHECK(rowA["flagged"].asInt() == 0 && rowA["non_chord"]["suspension"].asInt() == 1 && rowA["non_chord"].asObject().size() == 5);

    // A leap to F sharp and back.
    const Ran b = read(song({c0}, {lead(10, {{0, kBeat, 60}, {kBeat, kBeat, 66}, {2 * kBeat, kBeat, 60}, {3 * kBeat, kBeat, 64}})}));
    CHECK(b.code == 0);
    const Json& wrong = b.result["chord_fit"]["segments"].asArray()[1];
    CHECK(wrong["class"].asString() == "unexplained" && wrong["flag"].asString() == "flagged" && !wrong.contains("resolves_to"));
    CHECK(b.result["chord_fit"]["tracks"].asArray()[0]["flagged"].asInt() == 1);
    CHECK(b.result["text"].asString().find(", flagged 1\n") != std::string::npos);

    // C D E G | F G A C | G A B D | C D E C over C, F, G, C.
    std::vector<N> bass;
    for (const int p : {36, 38, 40, 43, 41, 43, 45, 48, 43, 45, 47, 50, 48, 50, 52, 48}) bass.push_back({static_cast<Tick>(bass.size()) * kBeat, kBeat, p});
    const std::vector<ChordEvent> four = {c0, chord(kBar, kBar, 5, {5, 9, 0}, "F"), chord(2 * kBar, kBar, 7, {7, 11, 2}, "G"),
                                          chord(3 * kBar, kBar, 0, {0, 4, 7}, "C")};
    const Ran w = read(song(four, {lead(10, bass)}));
    CHECK(w.code == 0);
    const Json& walking = w.result["chord_fit"]["tracks"].asArray()[0];
    CHECK(walking["non_chord"]["passing"].asInt() == 4 && walking["flagged"].asInt() == 0);

    // Without chords nothing is judged, so nothing is counted either.
    const Ran none = read(song({}, {lead(10, bass)}));
    CHECK(none.code == 0);
    const Json& unjudged = none.result["chord_fit"]["tracks"].asArray()[0];
    CHECK(unjudged["flagged"].isNull() && unjudged["non_chord"].isNull());
    CHECK(none.result["text"].asString().find("flagged") == std::string::npos);
    return 0;
}

int run(const fs::path& source, const fs::path& scratch) {
    fs::remove_all(scratch);
    fs::create_directories(scratch);
    const fs::path plan = scratch / "plan.mgl", held = scratch / "held.mgproj", count = scratch / "count.mgproj";
    std::ofstream(plan, std::ios::binary) << kPlan;
    const Composition heldSong = song({chord(0, kBar, 0, {0, 4, 7}, "C"), chord(kBar, kBar, 7, {7, 11, 2}, "G")},
                                      {lead(10, {{0, 2 * kBar, 64}}), lead(11, {{0, kBar, 60}})});
    CHECK(saveProject(held.string(), heldSong).ok());

    // The held E: judged against C and against G, each part one bar long.
    const Ran h = adherence(plan, held, {"--segments", "--json"});
    CHECK(h.code == 0);
    const Json& segs = h.result["chord_fit"]["segments"];
    CHECK(segs.isArray() && segs.asArray().size() == 3);
    const Json& s0 = segs.asArray()[0];
    const Json& s1 = segs.asArray()[1];
    const Json& s2 = segs.asArray()[2];
    CHECK(s0["track"].asString() == "LEAD" && s0["track_index"].asInt() == 0 && s0["note"].asInt() == 0 && s0["pitch"].asInt() == 64);
    CHECK(s0["chord"]["symbol"].asString() == "C" && s0["chord_tone"].asBool() && s0["start"].asInt() == 0 && s0["ticks"].asInt() == kBar);
    CHECK(s1["note"].asInt() == 0 && s1["chord"]["symbol"].asString() == "G" && s1["chord"]["start"].asInt() == kBar);
    CHECK(s1["chord_tone"].isBool() && !s1["chord_tone"].asBool());  // planted fault "onset only" fails here
    CHECK(s1["start"].asInt() == kBar && s1["end"].asInt() == 2 * kBar && s1["ticks"].asInt() == kBar);
    CHECK(s2["track"].asString() == "LEAD" && s2["track_index"].asInt() == 1 && s2["pitch"].asInt() == 60);  // the other LEAD
    const Json& rows = h.result["chord_fit"]["tracks"];
    CHECK(rows.asArray().size() == 2 && rows.asArray()[1]["track_index"].asInt() == 1);
    CHECK(rows.asArray()[0]["chord_tone_time"].asDouble() == 1.0);  // the onset reading stays

    // The same song as text: the verdict and one line per track, nothing else.
    const Ran text = adherence(plan, held, {"--segments"});
    CHECK(text.code == 0 && text.out == h.result["text"].asString());
    CHECK(text.out.rfind("outcome ", 0) == 0);
    CHECK(text.out.find("\nLEAD: segments 2, chord tones by count 0.5, by time 0.5, flagged 1\nLEAD: segments 1, chord tones by count 1.0, by time 1.0, flagged 0\n") !=
          std::string::npos);

    // Without the flag: the same report without the new keys.
    const Ran plain = adherence(plan, held, {"--json"});
    CHECK(plain.code == 0);
    Json stripped = h.result;
    stripped.mutObject().erase("text");
    for (const char* key : {"segments", "groups", "sections"}) stripped["chord_fit"].mutObject().erase(key);  // MG-2303, MG-2592: also only with the flag
    for (Json& t : stripped["chord_fit"]["tracks"].mutArray()) {
        for (const char* key : {"chord_beat_chord_tones", "chord_beat_changes", "chord_beat_reason"}) t.mutObject().erase(key);
        t.mutObject().erase("track_index");
        t.mutObject().erase("span_chord_tone_count");
        t.mutObject().erase("non_chord");
        t.mutObject().erase("flagged");
    }
    CHECK(stripped.dump() == plain.result.dump());
    const Ran plainText = adherence(plan, held, {});
    CHECK(plainText.code == 0 && plainText.out.rfind("ok adherence", 0) == 0);

    // Half the time off the chord, one part of nine.
    std::vector<N> notes = {{0, kBar, 65}};
    for (int i = 0; i < 8; ++i) notes.push_back({kBar + i * (kBar / 8), kBar / 8, 64});
    const Composition countSong = song({chord(0, 2 * kBar, 0, {0, 4, 7}, "C")}, {lead(10, notes)});
    CHECK(saveProject(count.string(), countSong).ok());
    const Ran c = adherence(plan, count, {"--segments", "--json"});
    CHECK(c.code == 0 && c.result["chord_fit"]["segments"].asArray().size() == 9);
    const Json& row = c.result["chord_fit"]["tracks"].asArray().front();
    CHECK(row["span_chord_tone_time"].asDouble() == 0.5);
    CHECK(row["span_chord_tone_count"].asDouble() == 0.888889);  // planted fault "count equals time" fails here
    CHECK(c.result["text"].asString().find("LEAD: segments 9, chord tones by count 0.888889, by time 0.5, flagged 1\n") != std::string::npos);

    if (int rc = classesOfNonChordTones(plan, scratch)) return rc;

    // MCP (it opens .mgl songs): the segments of the frozen song main-01 are the ones the command lists; a refusal without
    // a plan, nothing without the switch.
    const fs::path main01 = source / "tests/fixtures/r6/main/songs/main-01.mgl";
    const std::string mainText = readFile(main01);
    CHECK(!mainText.empty());
    const Ran cli = adherence(main01, main01, {"--segments", "--json"});
    CHECK(cli.code == 0 && !cli.result["chord_fit"]["segments"].asArray().empty());
    mgtest::McpWorkspaceFixture f({{"main-01.mgl", mainText}});
    const auto o = f.open("main-01.mgl");
    Json a = Json::object();
    a["session_id"] = o.session;
    a["project_id"] = o.project;
    a["plan"] = mainText;
    const auto off = f.call("evaluate.adherence", a);
    CHECK(!off.isError && !off.structured["instrument"]["chord_fit"].contains("segments"));
    a["segments"] = true;
    const auto on = f.call("evaluate.adherence", a);
    CHECK(!on.isError);
    CHECK(on.structured["instrument"]["chord_fit"].dump() == cli.result["chord_fit"].dump());
    a.mutObject().erase("plan");
    a["mgl"] = mainText;
    const auto refused = f.call("evaluate.adherence", a);
    CHECK(refused.isError && refused.text.find("mcp.evaluate.brief") != std::string::npos && refused.text.find("plan") != std::string::npos);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(chord_fit_segments_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: chord_fit_segments_check <source dir> <scratch dir>\n");
        return 2;
    }
    if (int rc = run(fs::path(argv[1]), fs::path(argv[2]))) return rc;
    std::printf("chord_fit_segments_check: OK\n");
    return 0;
}
