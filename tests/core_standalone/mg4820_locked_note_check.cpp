// MG-4820: a locked note stays in its track, and compiling a plan over a song says which fitted words are dropped.
//   rule               the lock check: same track, another track, a gone track, tracks without a number, an unlocked note
//   songs              a song folder: change.commit, an assistant's change, a merge
//   mcp DIR            mgl.compile_candidate over a song and over an opened project names the words
//   commands EXE DIR   mgl compile --base names the words
// The song is synthetic. Planted faults: a locked note looked up in every track; words that are not named.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "subprocess.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
int g_failed = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failed;
    std::printf("FAIL %s\n", what.c_str());
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

const std::string kPlan =
    "MGL 1\nCOMPOSITION \"Stay\"\nPPQ 480\nTEMPO 96\nKEY D_MAJOR\nSECTION A 4 BARS\nHARMONY main { D | G | A | D }\n"
    "THEME TUNE { MOTIF D5 E5 F#5 A5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME TUNE; CHANNEL 1 }\n"
    "TRACK LOW { ENGINE bass_octave; ROLE BASS; CHANNEL 3 }\n";

Composition compiled() {
    const auto parsed = mgl::parseText(kPlan);
    check(parsed.ok(), "the plan is read");
    mgl::CompileOptions o;
    o.seed = 5;
    auto made = mgl::compile(*parsed.document, o);
    check(made.ok() && made.composition->tracks.size() == 2 && made.composition->tracks[0].notes.size() > 3, "the song compiles");
    return *made.composition;
}
Composition with(Composition c, const std::function<void(Composition&)>& e) {
    e(c);
    return c;
}
void lockOne(Composition& c) { c.tracks[0].notes[2].locked = true; }
// The third note of the lead goes to the bass, with its number and all its values.
void moveOne(Composition& c) {
    auto& from = c.tracks[0].notes;
    c.tracks[1].notes.push_back(from[2]);
    from.erase(from.begin() + 2);
    std::sort(c.tracks[1].notes.begin(), c.tracks[1].notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
}
void addWords(Composition& c) {
    for (std::size_t i = 0; i < 2; ++i) {
        const auto entry = midi::encodeLyricEntry({i == 0 ? "'la-la" : "'doo", {{c.tracks[i].notes.front().start, i == 0 ? "la-" : "doo"}}});
        check(entry.has_value(), "the words are stored");
        if (entry) c.metadata[midi::lyricEntryKey(c.tracks[i].id)] = *entry;
    }
}
const std::string kWords = "(LEAD: \"'la-la\"; LOW: \"'doo\")";

int rule() {
    const Composition song = with(compiled(), lockOne);
    const std::string key = "note:" + std::to_string(song.tracks[0].notes[2].id);
    check(orch::lockViolations(song, song).empty(), "the same song keeps its lock");

    const Composition moved = with(song, moveOne);
    check(orch::lockViolations(song, moved) == std::vector<std::string>{key}, "a locked note in another track is a violation");
    const auto said = orch::brokenLocks(song, moved);
    check(said.size() == 1 && has(said[0], "of track 'LEAD'") && has(said[0], "is locked (it would move to track 'LOW')"), "it is named with both tracks: " + (said.empty() ? "" : said[0]));
    check(orch::lockViolations(song, moved, {key}).empty(), "a note that is being unlocked is not held");

    // Going back to a version where the note is in the other track, without a lock.
    const Composition older = with(compiled(), moveOne);
    const auto back = ws::checkLockRule(song, older, ws::lockDelta(song, older), ws::LockStep::GoingBack, ws::ListeningAids::Strict);
    check(!back.ok() && has(back.error().message, "going back would change locked material: ") && has(back.error().message, "(it would move to track 'LOW'); unlock it first"),
          "going back is refused and names both tracks: " + (back.ok() ? std::string("ok") : back.error().message));

    const Composition changed = with(song, [](Composition& c) { c.tracks[0].notes[2].pitch += 1; });
    check(orch::lockViolations(song, changed) == std::vector<std::string>{key}, "another pitch is a violation as before");
    check(orch::lockKeyInWords(song, changed, key) == key, "and is named as before");

    const Composition free = compiled();
    check(orch::lockViolations(free, with(free, moveOne)).empty(), "an unlocked note may move");
    const Composition renamed = with(song, [](Composition& c) { c.tracks[0].name = "Melody"; });
    check(orch::lockViolations(song, renamed).empty(), "renaming its track moves no note");
    const Composition swapped = with(song, [](Composition& c) { std::swap(c.tracks[0], c.tracks[1]); });
    check(orch::lockViolations(song, swapped).empty(), "another order of the tracks moves no note");

    // Tracks without a number are matched by name, and two of one name by their order.
    const Composition noIds = with(song, [](Composition& c) {
        for (auto& t : c.tracks) t.id = 0;
    });
    check(orch::lockViolations(noIds, noIds).empty() && !orch::lockViolations(noIds, with(noIds, moveOne)).empty(), "tracks without a number are matched by name");
    const Composition twins = with(noIds, [](Composition& c) { c.tracks[1].name = c.tracks[0].name; });
    check(orch::lockViolations(twins, twins).empty() && !orch::lockViolations(twins, with(twins, moveOne)).empty(), "two tracks of one name are matched by order");

    const Composition gone = with(song, [](Composition& c) {
        moveOne(c);
        c.tracks.erase(c.tracks.begin());
    });
    check(!orch::lockViolations(song, gone).empty(), "a locked note whose track is gone is a violation");

    check(midi::droppedWordsText("Lead: \"la\"", "") == "The words fitted to the melody were dropped (Lead: \"la\").", "without a keeper nothing is promised");
    check(midi::droppedWordsText("", "the base song").empty(), "no words, no sentence");
    return 0;
}

template <class R> std::string answerOf(const R& r) { return r.ok() ? "ok" : r.error().code + " " + r.error().message; }

int songs() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "stay").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    check(ws::compilePlan(person, {kPlan, 5, person.token(), "first plan"}).ok(), "the song is compiled");
    check(svc.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft");
    auto draft = ws::DocumentBridge::attach(svc, "draft").take();
    check(draft.edit(with(draft.score(), moveOne), "move").ok(), "an unlocked note moves on the draft");
    check(person.edit(with(person.score(), lockOne), "lock").ok(), "one note is locked on main");

    const std::string token = person.token();
    const Composition moved = with(person.score(), moveOne);
    Json p = Json::object();
    p["branch"] = Json("main");
    p["base"] = Json(token);
    p["kind"] = Json("manual_edit");
    p["reason"] = Json("whole song");
    p["score"] = toJson(moved);
    const Json said = ws::executeCommand(svc, ws::makeCommand("change.commit", p), ws::Actor::user());
    check(!said["ok"].asBool(true) && has(said["error"].dump(), "ws.service.locked") && has(said["error"].dump(), "it would move to track 'LOW'"),
          "change.commit is refused and names both tracks: " + said.dump());

    const auto edited = person.edit(moved, "move");
    check(!edited.ok() && has(answerOf(edited), "it would move to track 'LOW'"), "an edit in the window is refused: " + answerOf(edited));
    const auto head = svc.snapshot("main");
    auto proposed = ws::envelopeWithScore(head->envelope, moved, "assistant change");
    std::string candidate = answerOf(proposed);
    if (proposed.ok()) candidate = answerOf(ws::saveCandidate(svc, head.value(), "assistant/t", proposed.value(), "assistant", "move"));
    check(has(candidate, "locked") && has(candidate, "it would move to track 'LOW'"), "an assistant's change is refused: " + candidate);

    // The merge brings the draft in without moving the note that main has locked since.
    const StableId id = person.score().tracks[0].notes[2].id;
    const auto staged = ws::stageMerge(svc, "main", "draft", {});
    if (staged.ok()) {
        const auto& lead = staged->proposed.score.tracks[0].notes;
        check(orch::lockViolations(person.score(), staged->proposed.score).empty() && std::any_of(lead.begin(), lead.end(), [&](const Note& n) { return n.id == id; }),
              "a merge leaves the locked note in its track");
    } else {
        check(has(answerOf(staged), "locked"), "a merge that would move it is refused for the lock: " + answerOf(staged));
    }
    check(ws::DocumentBridge::attach(svc).take().token() == token, "nothing was written");
    return 0;
}

struct Mcp {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    int id = 1;
    explicit Mcp(const fs::path& root) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return (*server->handle(msg))["result"];
    }
};

int mcpRoutes(const std::string& work) {
    const fs::path root = pathFromUtf8(work) / "mcp";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    check(midi::writeFileAtomic(pathToUtf8(root / "song.mgl"), std::vector<std::uint8_t>(kPlan.begin(), kPlan.end())).ok(), "the plan is written");
    Mcp m(root);
    check(ws::compilePlan(*m.person, {kPlan, 5, m.person->token(), "plan"}).ok(), "the song is compiled");
    const auto compile = [&](Json a) {
        a["source"] = Json(kPlan);
        a["seed"] = Json(6);
        return m.call("mgl.compile_candidate", std::move(a));
    };
    Json song = Json::object(), session = Json::object();
    song["base_revision"] = Json(m.person->token());
    check(!has(compile(song).dump(), "fitted to the melody"), "a song without words: nothing is said");
    check(m.person->edit(with(m.person->score(), [](Composition& c) { addWords(c); c.tracks[0].locked = true; }), "words").ok(), "the song has words and a locked lead");
    song["base_revision"] = Json(m.person->token());
    session["session_id"] = m.call("workspace.open_session", Json::object())["structuredContent"]["session_id"];
    const Json projects = m.call("workspace.list_projects", session);
    check(projects["structuredContent"]["projects"].asArray().size() == 1, "one project is listed");
    if (g_failed) return 1;
    session["project_id"] = projects["structuredContent"]["projects"].asArray()[0]["project_id"];
    check(!m.call("workspace.open_project", session)["isError"].asBool(false), "the project is opened");
    // A plan file holds no words; they are put on the opened project itself.
    for (auto& [id, p] : m.sessions->session(session["session_id"].asString())->open) addWords(p.project.score);
    for (const auto& [target, keeper] : {std::pair<Json, std::string>{song, "the version it was made from keeps them"}, {session, "the opened project keeps them"}}) {
        const Json r = compile(target);
        const Json heard = r["structuredContent"]["heard"];
        const bool named = heard.isArray() && std::any_of(heard.asArray().begin(), heard.asArray().end(), [&, k = keeper](const Json& h) { return has(h.asString(), kWords) && has(h.asString(), k); });
        check(!r["isError"].asBool(false) && named, "the dropped words are named: " + r.dump().substr(0, 900));
    }
    fs::remove_all(root, ec);
    return 0;
}

int commands(const std::string& exe, const std::string& work) {
    const fs::path dir = pathFromUtf8(work);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    const auto file = [&](const char* name) { return pathToUtf8(dir / name); };
    check(midi::writeFileAtomic(file("plan.mgl"), std::vector<std::uint8_t>(kPlan.begin(), kPlan.end())).ok(), "the plan is written");
    const Composition plain = with(compiled(), [](Composition& c) { c.tracks[0].locked = true; });
    check(saveProject(file("plain.mgproj"), plain).ok() && saveProject(file("words.mgproj"), with(plain, addWords)).ok(), "the songs are written");
    const auto run = [&](const char* base, const char* project) {
        mgh::RunSpec s;
        s.program = exe;
        s.args = {"mgl", "compile", file("plan.mgl"), "--base", file(base), "--seed", "6", "--out", file("out.mid"), "--project", file(project)};
        return mgh::run(s);
    };
    auto r = run("plain.mgproj", "out.mgproj");
    check(r.exitCode == 0 && !has(r.err, "fitted to the melody"), "a song without words: nothing is said: " + r.err);
    r = run("words.mgproj", "out.mgproj");
    check(r.exitCode == 0 && has(r.err, "note: The words fitted to the melody were dropped " + kWords + "; the base song keeps them."), "the dropped words are named: " + r.err);
    r = run("words.mgproj", "words.mgproj");
    // Writing over the base is allowed or refused elsewhere; when it is done, nothing is promised that isn't so.
    check(!has(r.err, "the base song keeps them"), "written over the base, no copy is promised: " + r.err);
    fs::remove_all(dir, ec);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4820_locked_note_check, int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    if (what == "rule") (void)rule();
    else if (what == "songs") (void)songs();
    else if (what == "mcp" && argc > 2) (void)mcpRoutes(argv[2]);
    else if (what == "commands" && argc > 3) (void)commands(argv[2], argv[3]);
    else {
        std::fprintf(stderr, "usage: mg4820_locked_note_check rule | songs | mcp DIR | commands EXE DIR\n");
        return 2;
    }
    if (g_failed) return 1;
    std::printf("mg4820_locked_note_check %s: OK\n", what.c_str());
    return 0;
}
