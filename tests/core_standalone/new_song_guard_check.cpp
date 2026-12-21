// MG-1544 amendment 005, backlog.cap_0182.ac02_new_songs_guarded: the pad and bass guard is on for new songs only.
//   1. what a new song is: no song, or a song without a note and without a stored setting; an answer of the person wins;
//   2. the libraries stay off without a switch, so arms, factory and replays make the notes they made before;
//   3. the setting does not count in the revision id that requests to a model carry; a repaired line does;
//   4. the assistant's tools: workspace.create_song and mgl.compile_candidate, default, explicit off, over an old song.
// Planted failure: the tool makes its song with the guard off by default; part 4 finds the stuck line.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>

#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/orchestration/workbench.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

// Two sections over one chord; `engine` plays the bass. clave_son keeps one pitch.
std::string plan(const std::string& engine) {
    return "MGL 1\nCOMPOSITION \"Guard\"\nTEMPO 120\nMETER 4/4\nKEY D_MINOR\nSECTION A 8 BARS\nSECTION B 8 BARS\nHARMONY { Dm }\nTRACK Bass { ENGINE " +
           engine + "; ROLE bass; FOLLOW HARMONY }\n";
}

bool stuck(const Composition& c) {
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Bass) return !gen::padBassFindings(t.notes, c.timeMap, 0, c.totalBars()).empty();
    return false;
}

std::optional<mgl::Project> compiled(const std::string& text, std::optional<bool> guard) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.guardPadBass = guard;
    auto c = mgl::compile(*parsed.document, o);
    if (!c.ok()) return std::nullopt;
    return mgl::Project{*parsed.document, *c.composition};
}

Json callTool(const char* tool, const Json& arguments, mcp::WorkspaceSessions& sessions) {
    static const mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    ctx.workspace = &sessions;
    const auto out = registry.call(tool, arguments, ctx);
    return out && !out->isError ? out->structured : Json();
}

}  // namespace

MG_TEST_MAIN(new_song_guard_check) {
    const auto old = compiled(plan("clave_son"), std::nullopt);
    const auto guarded = compiled(plan("clave_son"), true);
    CHECK(old && guarded);

    // 1. What a new song is.
    const Composition empty;
    CHECK(gen::newSongGuard(nullptr, std::nullopt) == true && gen::newSongGuard(&empty, std::nullopt) == true);
    CHECK(gen::newSongGuard(&empty, std::nullopt, false) == false);  // the person switched it off for new songs
    CHECK(gen::newSongGuard(nullptr, false) == false && gen::newSongGuard(&old->score, true) == true);
    CHECK(!gen::newSongGuard(&old->score, std::nullopt) && !gen::newSongGuard(&guarded->score, std::nullopt));
    Composition decided;
    gen::storePadBassGuard(decided, {true, {TrackRole::Bass}});
    CHECK(!gen::newSongGuard(&decided, std::nullopt));  // its own setting, with its one-note parts, holds

    // 2. The libraries.
    CHECK(stuck(old->score) && !gen::padBassGuardOf(old->score).on);
    CHECK(!stuck(guarded->score) && gen::padBassGuardOf(guarded->score).on);
    CHECK(!gen::ComposeRequest{}.guardPadBass && !mgl::CompileOptions{}.guardPadBass && !orch::LoopOptions{}.guardPadBass);
    const auto again = orch::wb::loadPlan(plan("clave_son"), 1, &old->score);
    CHECK(again.ok() && stuck(*again.composition) && !gen::padBassGuardOf(*again.composition).on);

    // 3. The revision id.
    const auto sound = compiled(plan("bass_walking"), std::nullopt);
    const auto soundOn = compiled(plan("bass_walking"), true);
    CHECK(sound && soundOn && !stuck(sound->score) && gen::padBassGuardOf(soundOn->score).on);
    CHECK(mgl::revisionOf(*sound) == mgl::revisionOf(*soundOn));
    CHECK(mgl::revisionOf(*old) != mgl::revisionOf(*guarded));

    // 4. The assistant's tools.
    const auto root = std::filesystem::temp_directory_path() / "mg_new_song_guard_check";
    std::filesystem::create_directories(root);
    mcp::WorkspaceConfig config;
    config.roots = {root};
    auto sessions = mcp::WorkspaceSessions::create(config);
    CHECK(sessions.ok());
    const auto id = sessions.value()->openSession();
    CHECK(id.ok());
    for (const std::optional<bool>& asked : {std::optional<bool>(), std::optional<bool>(false), std::optional<bool>(true)}) {
        const bool on = asked.value_or(true);
        Json a = Json::object();
        a["session_id"] = id.value();
        if (asked) a["guard_pad_bass"] = *asked;
        Json song = a;
        song["title"] = "Guard";
        song["mgl"] = plan("clave_son");
        const Json made = callTool("workspace.create_song", song, *sessions.value());
        CHECK(made["song_id"].isString());
        const auto state = sessions.value()->openSong(id.value(), made["song_id"].asString());
        CHECK(state.ok() && gen::padBassGuardOf(state->score).on == on && stuck(state->score) != on);

        a["source"] = plan("clave_son");
        const Json candidate = callTool("mgl.compile_candidate", a, *sessions.value());
        CHECK(candidate["candidate_id"].isString());
        const auto& stored = sessions.value()->session(id.value())->candidates.at(candidate["candidate_id"].asString());
        CHECK(gen::padBassGuardOf(stored.project.score).on == on && stuck(stored.project.score) != on);
    }
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::printf("new_song_guard_check: OK\n");
    return 0;
}
