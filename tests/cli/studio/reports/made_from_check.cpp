// MG-4772: content that says which version it was made from. A score or a plan from an older version is refused with the newest token too,
// both versions and what would be lost are named, and nothing is stored; the current version, an older one with the same content, and a
// call without the argument are taken as before. Through the workspace commands, the MCP server and `studio plan apply`.
#include "mg_test_main.h"

#include <functional>
#include <optional>

#include "../../../core_standalone/changed_song_fixture.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/commands.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

const std::string kNewerForScore = "Newer notes that it does not have: Lead, bars 3-4 (2 notes). ";
const std::string kNewerForPlan = "The song's plan has changed since: section Chorus, tempo. Newer notes of the song: Lead, bars 3-4 (2 notes). ";
const std::string kGoOn = "Read the song again, make the change on it and name its version.";
const char* kPlanText = R"(MGL 1
COMPOSITION "Changed song"
KEY D_MINOR
TEMPO 100
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK Bass { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK Lead { ROLE lead; ENGINE contour_arch; REGISTER D4..D5 }
)";

// The song at `older`, then two lead notes, another tempo and a longer Chorus at the newest version.
struct Moved {
    Song song{changed_song::song()};
    ws::Snapshot older, newest;
    bool undone = false;

    explicit Moved(bool undoneFirst = false) : undone(undoneFirst) {
        auto s = song.service();
        changed_song::save(s, "main", changed_song::envelope(changed_song::song(), changed_song::plan(110, 4)), "the song");
        older = song.head();
        ws::RevisionEnvelope e = older.envelope;
        changed_song::addNote(e.score, 0, 2, 2, 79);
        changed_song::addNote(e.score, 0, 3, 2, 81);
        e.plan = changed_song::plan(96, 8);
        changed_song::save(s, "main", e, "two lead notes and another plan");
        if (undone) {
            const auto back = s.restore("main", token(), older.revision.id.str(), ws::ChangeKind::Undo, "undo", ws::Actor::user());
            EXPECT(back.ok(), "the undo is stored");
        }
        newest = song.head();
    }
    std::string token() { return song.head().token.str(); }
    std::size_t branches() { return song.service().branches().value().size(); }
};

// One bass note changed in the song at `from`.
Composition edited(const ws::Snapshot& from) {
    Composition c = from.envelope.score;
    c.tracks[1].notes[5].pitch += 5;
    return c;
}

struct Reply {
    std::string refusal;  // "code: message"; empty when it was taken
    std::string hash;     // of the stored content
};
// Sends the content made from `content`, says it was made from `madeFrom` (nullopt: says nothing), with the newest token.
using Route = std::function<Reply(Moved&, const ws::Snapshot& content, const std::optional<std::string>& madeFrom)>;

std::string stale(const char* what, const char* action, const Moved& m, const std::string& lost) {
    return std::string("ws.service.stale: ") + what + " was made on " + m.older.token.str() + " and the song is now at " + m.newest.token.str() + ", so " +
           action + " would undo what changed since. Nothing was changed. " + lost + kGoOn;
}

void check(const Route& send, const char* what, const char* action, const std::string& lost, bool alsoId) {
    std::string plainHash;
    {  // without the argument, as before
        Moved m;
        const Reply r = send(m, m.older, std::nullopt);
        EXPECT(r.refusal.empty() && !r.hash.empty(), "nothing is asked when nothing is said: " + r.refusal);
        plainHash = r.hash;
    }
    {
        Moved m;
        const std::size_t versions = m.song.versions(), branches = m.branches();
        std::vector<std::string> names{m.older.token.str()};
        if (alsoId) names.push_back(m.older.revision.id.str());
        for (const std::string& name : names) {
            const Reply r = send(m, m.older, name);
            EXPECT(r.refusal == stale(what, action, m, lost), "an older version is refused: " + r.refusal);
        }
        const std::string unknown = "w1-99-" + std::string(64, '0');
        const Reply r = send(m, m.older, unknown);
        EXPECT(r.refusal.rfind("ws.service.revision: '" + unknown + "' is not among the last 1000 versions of this song's branch main; ", 0) == 0,
               "an unknown version is refused: " + r.refusal);
        EXPECT(m.song.versions() == versions && m.branches() == branches && m.token() == m.newest.token.str(), "nothing was stored");
        const Reply again = send(m, m.newest, m.newest.token.str());
        EXPECT(again.refusal.empty() && m.song.versions() > versions, "made again on the newest version it is stored: " + again.refusal);
    }
    {  // the same old content is stored byte for byte alike, whether the version is named or not
        Moved named(true), silent(true);
        const Reply a = send(named, named.older, named.older.token.str()), b = send(silent, silent.older, std::nullopt);
        EXPECT(a.refusal.empty() && !a.hash.empty(), "after an undo the older version is the current one: " + a.refusal);
        EXPECT(a.hash == b.hash && !plainHash.empty(), "the argument is not part of what is stored");
    }
}

// ---------------- workspace commands ----------------
Reply commandReply(const Json& answer, Moved& m) {
    if (!answer["ok"].asBool()) return {answer["error"]["code"].asString() + ": " + answer["error"]["message"].asString(), {}};
    return {{}, m.song.head().revision.envelopeHash};
}
Json change(Moved& m, const Composition* score, const std::optional<std::string>& madeFrom) {
    Json p = Json::object();
    p["branch"] = Json("main");
    p["base"] = Json(m.token());
    p["kind"] = Json("manual_edit");
    p["reason"] = Json("another bass note");
    if (score) p["score"] = toJson(*score);
    if (madeFrom) p["madeFrom"] = Json(*madeFrom);
    return p;
}
void command() {
    const auto run = [](const char* name, Moved& m, Json params) {
        auto s = m.song.service();
        return ws::executeCommand(s, ws::makeCommand(name, std::move(params)), ws::Actor::user());
    };
    check([&](Moved& m, const ws::Snapshot& content, const std::optional<std::string>& madeFrom) {
        const Composition score = edited(content);
        // The preview says what storing will say.
        const Reply preview = commandReply(run("change.stage", m, change(m, &score, madeFrom)), m);
        const Reply stored = commandReply(run("change.commit", m, change(m, &score, madeFrom)), m);
        EXPECT(preview.refusal == stored.refusal, "the preview refuses alike: " + preview.refusal);
        return stored;
    }, "the score", "storing it", kNewerForScore, true);
    Moved m;
    const Json alone = run("change.commit", m, change(m, nullptr, m.newest.token.str()));
    EXPECT(alone["error"]["code"].asString() == "ws.command.param" && alone["error"]["message"].asString().find("madeFrom") != std::string::npos,
           "the argument needs a score: " + alone.dump().substr(0, 600));
    const Composition old = edited(m.older);
    Json late = change(m, &old, m.older.token.str());
    late["base"] = Json(m.older.token.str());
    const Json refused = run("change.commit", m, late);
    late["madeFrom"] = Json();
    EXPECT(refused["error"].dump() == run("change.commit", m, late)["error"].dump() && refused["error"]["code"].asString() == "ws.service.stale",
           "an old token is refused as before: " + refused.dump().substr(0, 600));
    // The same command through `studio do`.
    const Answer done = m.song.studio({"do", "change.commit", "--params", change(m, &old, m.older.token.str()).dump()});
    EXPECT(done.code == 7 && done.error() == "ws.service.stale", "studio do: " + done.text());
}

// FR-004: what a score would undo besides newer notes: notes that the song lost since, its tempo, chords, sections and locks.
void named() {
    using Change = std::function<void(Composition&)>;
    const std::vector<std::pair<Change, std::string>> cases{
        {[](Composition& c) { c.tracks[0].notes.erase(c.tracks[0].notes.begin(), c.tracks[0].notes.begin() + 2); }, "Notes removed or changed since that it would bring back: Lead, bar"},
        {[](Composition& c) { c.timeMap.setTempo(0, 87); }, "What else it would undo: tempo. "},
        {[](Composition& c) {
             c.tracks[1].locked = true;
             c.chords[0].estimated = !c.chords[0].estimated;
         }, "What else it would undo: chords, locks. "},
        {[](Composition& c) { c.title = "Another title"; }, "What changed since is not in the notes. "}};
    for (const auto& [change_, words] : cases) {
        Moved m(true);  // the newest version is as the older one
        auto s = m.song.service();
        ws::RevisionEnvelope e = m.newest.envelope;
        change_(e.score);
        const auto locks = ws::envelopeFromScore(e.score);
        EXPECT(locks.ok(), "the changed song is valid");
        e.locks = locks->locks;
        changed_song::save(s, "main", e, "one change");
        m.newest = m.song.head();
        const Composition old = m.older.envelope.score;
        const Json answer = ws::executeCommand(s, ws::makeCommand("change.commit", change(m, &old, m.older.token.str())), ws::Actor::user());
        const std::string said = answer["error"]["message"].asString();
        EXPECT(answer["error"]["code"].asString() == "ws.service.stale" && said.find("Nothing was changed. " + words) != std::string::npos,
               "what goes is named: " + said);
        EXPECT(said.size() > kGoOn.size() && said.substr(said.size() - kGoOn.size()) == kGoOn && m.token() == m.newest.token.str(), "nothing was stored: " + said);
    }
}

// ---------------- MCP ----------------
Json object(std::initializer_list<std::pair<const char*, Json>> fields) {
    Json j = Json::object();
    for (const auto& [name, value] : fields) j[name] = value;
    return j;
}
Json call(Moved& m, const char* tool, Json arguments) {
    auto s = m.song.service();
    mcp::ToolRegistry tools = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(tools, mcp::ProposeInput::ScoreOrCandidate);
    mcp::ServerOptions options;
    options.songWorkspace = &s;
    (void)options.permissions.grantFromLaunch("candidate.write");
    mcp::McpServer server(std::move(tools), std::move(options));
    const Json meta = object({{mcp::kMetaProtocolVersion, Json(mcp::kModernRevision)}, {mcp::kMetaClientCapabilities, Json::object()}});
    return *server.handle(object({{"jsonrpc", Json("2.0")}, {"id", Json(1)}, {"method", Json("tools/call")},
                                  {"params", object({{"name", Json(tool)}, {"arguments", std::move(arguments)}, {"_meta", meta}})}}));
}
std::string refusalOf(const Json& answer) {
    if (answer.contains("error")) return answer["error"]["message"].asString();
    return answer["result"]["isError"].asBool(false) ? answer["result"]["content"].asArray()[0]["text"].asString() : std::string();
}
Reply mcpReply(const Json& answer) { return {refusalOf(answer), answer["result"]["structuredContent"]["candidate_hash"].asString()}; }

void propose() {
    check([](Moved& m, const ws::Snapshot& content, const std::optional<std::string>& madeFrom) {
        Json a = object({{"base_revision", Json(m.token())}, {"score", Json(toJson(edited(content)).dump())}, {"reason", Json("another bass note")}});
        if (madeFrom) a["made_from"] = Json(*madeFrom);
        return mcpReply(call(m, "song.propose", a));
    }, "the score", "storing it", kNewerForScore, false);
    Moved m;
    const std::string wrong = refusalOf(call(m, "song.propose", object({{"base_revision", Json(m.token())}, {"made_from", Json(m.token())},
                                                                       {"session_id", Json("s_" + std::string(32, '0'))}, {"candidate_id", Json("c_" + std::string(32, '0'))}})));
    EXPECT(wrong.rfind("mcp.song.propose_input: made_from is only used with score", 0) == 0, "a candidate needs no version: " + wrong);
}
void compile() {
    check([](Moved& m, const ws::Snapshot&, const std::optional<std::string>& madeFrom) {
        Json a = object({{"base_revision", Json(m.token())}, {"source", Json(kPlanText)}});
        if (madeFrom) a["made_from"] = Json(*madeFrom);
        return mcpReply(call(m, "mgl.compile_candidate", a));
    }, "the plan", "applying it", kNewerForPlan, false);
    Moved m;
    const std::string wrong = refusalOf(call(m, "mgl.compile_candidate", object({{"source", Json(kPlanText)}, {"made_from", Json(m.token())},
                                                                                {"session_id", Json("s_" + std::string(32, '0'))}})));
    EXPECT(wrong.rfind("mcp.compile.target: made_from is only used with base_revision", 0) == 0, "only the song has versions: " + wrong);
}

// ---------------- studio plan apply ----------------
void plan(const fs::path& folder) {
    fs::create_directories(folder);
    const std::string file = (folder / "plan.mgl").string();
    std::ofstream(file, std::ios::binary) << kPlanText;
    check([&](Moved& m, const ws::Snapshot&, const std::optional<std::string>& madeFrom) {
        // The preview runs on a twin of the song in the same state, as the real host runs a dry run on a copy of the folder; this test's
        // host hands every command the song itself. The twin's versions have their own names: the preview names the twin's.
        Moved twin(m.undone);
        const auto twinName = [&](const std::string& name) {
            if (name == m.older.token.str()) return twin.older.token.str();
            if (name == m.older.revision.id.str()) return twin.older.revision.id.str();
            if (name == m.newest.token.str()) return twin.newest.token.str();
            return name;
        };
        const auto apply = [&](Moved& song, const std::optional<std::string>& from, bool dry) {
            std::vector<std::string> args{"plan", "apply", "--mgl", file, "--replace"};
            if (from) args.insert(args.end(), {"--made-from", *from});
            if (dry) args.push_back("--dry-run");
            else args.insert(args.end(), {"--base-revision", song.song.head().revision.id.str()});
            return song.song.studio(args);
        };
        const Answer before = apply(twin, madeFrom ? std::optional<std::string>(twinName(*madeFrom)) : std::nullopt, true);
        const Answer done = apply(m, madeFrom, false);
        EXPECT(before.code == done.code && before.error() == done.error(), "the preview refuses alike: " + before.text());
        EXPECT(done.code == 0 || done.code == 7 || done.error() == "ws.service.revision", "the exit code of a refusal: " + done.text());
        if (done.code == 0) return Reply{{}, done.result()["content_hash"].asString()};
        return Reply{done.error() + ": " + done.env["error"]["message"].asString(), {}};
    }, "the plan", "applying it", kNewerForPlan, true);
}

}  // namespace

MG_TEST_MAIN_ARGS(made_from_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "command") command();
        else if (mode == "named") named();
        else if (mode == "propose") propose();
        else if (mode == "compile") compile();
        else if (mode == "plan" && argc > 2) plan(argv[2]);
        else return 2;
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("made_from_check", mode);
}
