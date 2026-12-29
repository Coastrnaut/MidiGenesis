// MG-3827 mcp.melody_harmonize: the tool melody.harmonize proposes what the command `midigenesis harmonize` writes, and the
// open song stays as it was. The same compiled song goes to both: as a file to the command, as the open project to the tool.
//   mg_core_tests mcp_melody_harmonize_check <midigenesis> <scratch folder>
#include "mcp_workspace_fixture.h"
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;

const char* kSong = R"(MGL 1
COMPOSITION "Chords under a line"
TEMPO 120
KEY D_MINOR
METER 4/4
SECTION A 8 BARS
HARMONY { Dm | Bb | F | C }
THEME MAIN { MOTIF D5 F5 A5 G5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK MEL { ROLE lead; THEME MAIN }
TRACK BASS { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY; REGISTER D2..D3 }
)";

// The chord list and the named chord track are equal: name, role, instrument, channel, engine and every note.
bool sameHarmony(const Composition& a, const Composition& b, const std::string& name) {
    const auto find = [&](const Composition& c) -> const Track* {
        for (const auto& t : c.tracks)
            if (t.name == name) return &t;
        return nullptr;
    };
    const Track *x = find(a), *y = find(b);
    if (!x || !y || a.chords != b.chords) return false;
    if (x->role != y->role || x->program != y->program || x->channel != y->channel || x->engine != y->engine) return false;
    if (x->notes.empty() || x->notes.size() != y->notes.size()) return false;
    for (std::size_t i = 0; i < x->notes.size(); ++i) {
        const Note &m = x->notes[i], &n = y->notes[i];
        if (m.start != n.start || m.duration != n.duration || m.pitch != n.pitch || m.velocity != n.velocity) return false;
    }
    return true;
}

// Every track but the last (the new one) is unchanged.
bool otherTracksKept(const Composition& before, const Composition& after) {
    if (after.tracks.size() != before.tracks.size() + 1) return false;
    for (std::size_t i = 0; i < before.tracks.size(); ++i)
        if (before.tracks[i].name != after.tracks[i].name || before.tracks[i].notes != after.tracks[i].notes) return false;
    return true;
}

bool untouched(const mcp::OpenProject& open, const std::string& revision) {
    return open.revision == revision && mgl::revisionOf(open.project) == revision;
}

struct Options {
    std::vector<std::string> command;
    std::vector<std::pair<std::string, Json>> tool;
    std::string name = "Harmony";
};
}  // namespace

MG_TEST_MAIN_ARGS(mcp_melody_harmonize_check, int argc, char** argv) {
    CHECK(argc == 3);
    const std::string exe = argv[1];
    const std::filesystem::path work = argv[2];
    std::filesystem::create_directories(work);

    mgtest::McpWorkspaceFixture f({{"song.mgl", kSong}});
    const auto o = f.open("song.mgl");
    mcp::Session* s = f.ws()->session(o.session);
    CHECK(s);
    const Composition song = s->open.at(o.project).project.score;
    const std::string in = (work / "song.mgproj").string();
    CHECK(saveProject(in, song).ok());

    const auto call = [&](const std::string& revision, const std::string& melody, const std::vector<std::pair<std::string, Json>>& more) {
        Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(revision)}, {"melody", Json(melody)}});
        for (const auto& [k, v] : more) a[k] = v;
        return f.call("melody.harmonize", a);
    };

    // SC-001: three option sets, the tool against the real command.
    const std::vector<Options> sets = {
        {{}, {}, "Harmony"},
        {{"--grammar", "jazz", "--no-split"}, {{"grammar", Json("jazz")}, {"split", Json(false)}}, "Harmony"},
        {{"--grammar", "classical", "--name", "PIANO"}, {{"grammar", Json("classical")}, {"name", Json("PIANO")}}, "PIANO"},
    };
    std::size_t chords = 0, notes = 0;
    std::vector<Composition> commands;
    std::string firstCandidate;
    for (std::size_t i = 0; i < sets.size(); ++i) {
        const std::string out = (work / ("command" + std::to_string(i) + ".mgproj")).string();
        std::vector<std::string> cli = {"harmonize", in, "--melody", "MEL", "--out", out};
        cli.insert(cli.end(), sets[i].command.begin(), sets[i].command.end());
        auto run = platform::runCommand(exe, cli);
        std::erase(run.out, '\r');  // Windows line ends
        if (run.exitCode != 0) std::fprintf(stderr, "command: %s%s\n", run.out.c_str(), run.err.c_str());
        CHECK(run.exitCode == 0);
        const auto written = loadProject(out);
        CHECK(written.ok());
        commands.push_back(written.value());

        const auto r = call(o.revision, "MEL", sets[i].tool);
        if (r.isError) std::fprintf(stderr, "tool: %s\n", r.text.c_str());
        CHECK(!r.isError);
        const std::string id = r.structured["candidate_id"].asString();
        if (i == 0) firstCandidate = id;
        const Composition& proposal = s->candidates.at(id).project.score;
        CHECK(sameHarmony(proposal, written.value(), sets[i].name));
        CHECK(otherTracksKept(song, proposal));
        CHECK(r.structured["track"].asString() == sets[i].name);
        CHECK(r.structured["notes_added"].asInt() == static_cast<std::int64_t>(proposal.tracks.back().notes.size()));
        // The answer tells what the command prints.
        const auto& bars = r.structured["bars"];
        const std::string printed = " bars=" + std::to_string(bars["first"].asInt()) + "-" + std::to_string(bars["last"].asInt()) + " spans=" +
                                    std::to_string(r.structured["progression_total"].asInt()) + " strong_notes=" +
                                    std::to_string(r.structured["strong_notes"].asInt()) + " chord_tones=" +
                                    std::to_string(r.structured["strong_chord_tones"].asInt()) + " ";
        CHECK(run.out.find(printed) != std::string::npos);
        std::string progression = "progression:";
        for (const auto& roman : r.structured["progression"].asArray()) progression += " " + roman.asString();
        CHECK(run.out.find(progression + "\n") != std::string::npos);
        CHECK(r.structured["note"].asString().find("only when the person accepts it") != std::string::npos);
        CHECK(untouched(s->open.at(o.project), o.revision));
        chords += proposal.chords.size();
        notes += proposal.tracks.back().notes.size();
    }
    CHECK(s->candidates.size() == sets.size());

    // MG-3828: with a key change the tool still gives the command's chords and names the same keys.
    {
        mcp::OpenProject& open = s->open.at(o.project);
        const mcp::OpenProject kept = open;
        open.project.score.keyChanges = {KeyChange{4, KeySignature{4, "minor"}}};
        open.revision = mgl::revisionOf(open.project);
        const std::string changed = (work / "changed.mgproj").string(), out = (work / "changed-command.mgproj").string();
        CHECK(saveProject(changed, open.project.score).ok());
        const auto run = platform::runCommand(exe, {"harmonize", changed, "--melody", "MEL", "--out", out});
        const auto written = loadProject(out);
        CHECK(run.exitCode == 0 && written.ok());
        const auto r = call(open.revision, "MEL", {});
        CHECK(!r.isError);
        const std::string id = r.structured["candidate_id"].asString();
        const std::string keys = "D minor from bar 1, E minor from bar 5";
        CHECK(sameHarmony(s->candidates.at(id).project.score, written.value(), "Harmony"));
        CHECK(written.value().chords != commands[0].chords);
        CHECK(run.out.find("keys: " + keys) != std::string::npos);
        // FR-006: only a song without a key of its own is told which key was assumed.
        CHECK(r.structured["note"].asString().find("was assumed") == std::string::npos);
        CHECK(r.structured["note"].asString().find("Keys used: " + keys + ".") != std::string::npos);
        s->candidates.erase(id);
        open = kept;
    }

    // FR-006 and FR-008: a song that declares no key is told which one was taken, and every answer says where the chords are.
    {
        mcp::OpenProject& open = s->open.at(o.project);
        const mcp::OpenProject kept = open;
        open.project.score.keyDeclared = false;
        open.revision = mgl::revisionOf(open.project);
        const auto r = call(open.revision, "MEL", {});
        CHECK(!r.isError);
        const std::string note = r.structured["note"].asString();
        CHECK(note.find("The song declares no key; D minor was assumed.") != std::string::npos);
        CHECK(note.find("The chord track is in the notes, not in the written plan") != std::string::npos);
        s->candidates.erase(r.structured["candidate_id"].asString());
        open = kept;
    }

    // Planted: a tool with other chords, and a tool that writes the song at once. Both checks must see it.
    CHECK(commands[0].chords != commands[1].chords || commands[0].chords != commands[2].chords);
    Composition planted = s->candidates.at(firstCandidate).project.score;
    planted.chords.front().root = (planted.chords.front().root + 1) % 12;
    CHECK(!sameHarmony(planted, commands[0], "Harmony"));
    planted = s->candidates.at(firstCandidate).project.score;
    planted.tracks.back().notes.front().pitch += 1;
    CHECK(!sameHarmony(planted, commands[0], "Harmony"));
    mcp::OpenProject written = s->open.at(o.project);
    written.project = s->candidates.at(firstCandidate).project;
    CHECK(!untouched(written, o.revision));

    // A proposal on top of a proposal: the name is taken there, another name is not.
    const std::string next = s->candidates.at(firstCandidate).revision;
    CHECK(call(next, "MEL", {{"candidate_id", Json(firstCandidate)}}).text.find("harmonize.name_taken") != std::string::npos);
    const auto second = call(next, "MEL", {{"candidate_id", Json(firstCandidate)}, {"name", Json("MORE")}});
    CHECK(!second.isError);
    CHECK(second.structured["old_players"].asArray().size() == 1 && second.structured["old_players"].asArray()[0].asString() == "Harmony");

    // User Story 2: each wrong request names its reason and stores nothing. `prepare` changes the open song first.
    const mcp::OpenProject clean = s->open.at(o.project);
    const auto refused = [&](const char* code, const std::string& melody, const std::vector<std::pair<std::string, Json>>& more,
                             const std::function<void(Composition&)>& prepare, bool stale = false) {
        mcp::OpenProject& open = s->open.at(o.project);
        open = clean;
        if (prepare) prepare(open.project.score);
        open.revision = mgl::revisionOf(open.project);
        const std::string revision = open.revision;
        const std::size_t before = s->candidates.size();
        const auto r = call(stale ? "r1-" + std::string(64, '0') : revision, melody, more);
        // The text lists the errors on lines of their own; the message of each is one plain line.
        const std::string message = r.structured["errors"].isArray() ? r.structured["errors"].asArray()[0]["message"].asString() : r.text;
        const bool good = r.isError && message.find(code) != std::string::npos && message.find('\n') == std::string::npos &&
                          s->candidates.size() == before && untouched(open, revision);
        if (!good) std::fprintf(stderr, "expected %s: %s\n", code, r.text.c_str());
        open = clean;
        return good;
    };
    CHECK(refused("lane.unknown", "NOBODY", {}, {}));
    CHECK(refused("lane.ambiguous", "MEL", {}, [](Composition& c) { c.tracks[1].name = "MEL"; }));
    CHECK(refused("harmonize.drum_melody", "MEL", {}, [](Composition& c) { c.tracks[0].channel = 9; }));
    CHECK(refused("harmonize.empty", "MEL", {}, [](Composition& c) { c.tracks[0].notes.clear(); }));
    CHECK(refused("harmonize.name_taken", "MEL", {{"name", Json("BASS")}}, {}));
    CHECK(refused("harmonize.no_channel", "MEL", {}, [](Composition& c) {
        for (int channel = 0; channel < 16; ++channel) {
            if (channel == 9) continue;
            Track t;
            t.id = c.allocateId();
            t.name = "T" + std::to_string(channel);
            t.channel = channel;
            c.tracks.push_back(t);
        }
    }));
    CHECK(refused("mgl.tx.stale_revision", "MEL", {}, {}, true));
    // FR-004: bars 1 and 2 locked for every track. The step leaves locked chords alone but would put a new part there.
    CHECK(refused("track 'Harmony'", "MEL", {}, [](Composition& c) {
        RegionLock lock;
        lock.id = "rl1";
        lock.start = 0;
        lock.end = c.timeMap.barToTick(2);
        lock.kinds = kRegionNotes;
        lock.reason = "these bars are finished";
        if (!setRegionLocks(c, {lock}).ok()) std::fprintf(stderr, "the lock of the test was not set\n");
    }));
    // FR-009: a name with a line break is one plain line in the refusal (the track is named by its id).
    CHECK(refused("harmonize.empty", "id:" + std::to_string(clean.project.score.tracks[0].id), {}, [](Composition& c) {
        c.tracks[0].name = "MEL\nsecond line";
        c.tracks[0].notes.clear();
    }));

    // FR-004: the same permissions as the other tool that stores a melody candidate; the server refuses a call without them.
    const mcp::ToolSpec *mine = f.registry().find("melody.harmonize"), *other = f.registry().find("melody.apply_motif");
    CHECK(mine && other && mine->capabilities == other->capabilities && mine->sideEffect == other->sideEffect);

    std::printf("mcp_melody_harmonize_check: OK (%zu option sets, %zu chords, %zu notes equal to the command's)\n", sets.size(), chords, notes);
    return 0;
}
