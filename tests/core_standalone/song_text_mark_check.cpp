// MG-5371: an answer of an MCP tool that can hold text from a song, a plan, a chart or the title memory says so in the field
// song_text_is_data, and no other answer does. The real server answers over a temporary folder with a song whose names are planted.
//   mg_core_tests song_text_mark_check <song-text-tools.tsv> <free-text-fields.tsv>
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::fprintf(stderr, "song_text_mark: %s\n", what.c_str());
    ++failures;
}

const char* const kField = "song_text_is_data";
const char* const kPlan = R"MGL(MGL 1
COMPOSITION "PLANT title"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION PLANTVERSE 4 BARS { TYPE VERSE; HARMONY PLANTHARM }
HARMONY PLANTHARM { C | F | G7 | Am }
THEME PLANTHOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK PLANTBASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
TRACK PLANTLEAD { ROLE LEAD; THEME PLANTHOOK }
)MGL";

bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }
// A planted text; the label of a section list can only have small letters.
bool hasPlanted(const std::string& s) { return has(s, "PLANT") || has(s, "plantpart"); }

struct Row {
    bool yes = false;
    std::string place, reason;
};

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out;
    std::stringstream in(line);
    for (std::string c; std::getline(in, c, '\t');) out.push_back(c);
    return out;
}
std::vector<std::string> lines(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<std::string> out;
    for (std::string l; std::getline(in, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (!l.empty()) out.push_back(l);
    }
    if (out.empty()) check(false, std::string("cannot read ") + path);
    return out;
}

// The listed answer has the field: required, and true is its only value.
bool listsField(const Json& tool) {
    const Json& out = tool["outputSchema"];
    const Json& field = out["properties"][kField];
    bool required = false;
    for (const auto& r : out["required"].asArray()) required = required || r.asString() == kField;
    const bool any = required || out["properties"].contains(kField);
    if (any) check(required && field["type"].asString() == "boolean" && field["enum"].dump() == "[true]", tool["name"].asString() + ": the listed field isn't as described");
    return any;
}

struct Server {
    fs::path root;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    std::string session, project;
    int id = 1;

    Server() {
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_song_text_mark_" + std::to_string(rd()));
        fs::create_directories(root);
        std::ofstream(root / "PLANTfile.mgl", std::ios::binary) << kPlan;
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ServerOptions o;
        o.workspace = sessions.get();
        if (!o.permissions.grantFromLaunch("candidate.write").ok() || !o.permissions.grantFromLaunch("export.render").ok()) std::abort();
        server.emplace(mcp::builtinRegistry(), std::move(o));
    }
    ~Server() {
        server.reset();
        sessions.reset();
        if (!root.empty()) mgtest::cleanupTemp(root);
    }
    Json send(const char* method, Json params) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json(method);
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
    // The other server: one stored song with planted names, bound to it as midigenesis_ws_mcp does (song.*).
    explicit Server(ws::WorkspaceService& svc) {
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::registerSongMergeTools(r);
        mcp::WorkspaceConfig cfg;
        cfg.offersSong = true;
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ServerOptions o;
        o.workspace = sessions.get();
        o.songWorkspace = &svc;
        o.songMergeTarget = std::string("main");
        if (!o.permissions.grantFromLaunch("candidate.write").ok() || !o.permissions.grant("project.mutate").ok()) std::abort();
        server.emplace(std::move(r), std::move(o));
    }
    Json arguments(bool song, const std::vector<std::pair<std::string, Json>>& more) const {
        Json a = Json::object();
        if (song) {
            if (!session.empty()) a["session_id"] = Json(session);
            if (!project.empty()) a["project_id"] = Json(project);
        }
        for (const auto& [k, v] : more) a[k] = v;
        return a;
    }
    Json call(const std::string& tool, const Json& args) {
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = args;
        return send("tools/call", std::move(params))["result"];
    }
};

struct Call {
    const char* tool;
    bool song;     // on the opened song
    bool planted;  // the answer holds a planted name
    std::vector<std::pair<std::string, Json>> more;
};
Composition planted(int lastPitch, const std::string& motif = {}) {
    Composition c;
    c.title = "PLANT title";
    Track t;
    t.id = c.allocateId();
    t.name = "PLANTBASS";
    t.role = TrackRole::Bass;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 1920;
        n.duration = 480;
        n.pitch = i == 3 ? lastPitch : 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    if (!motif.empty()) {
        MotifDef m;
        m.id = motif;
        c.motifs.push_back(m);
    }
    return c;
}
bool commitOn(ws::WorkspaceService& svc, const std::string& branch, const Composition& c) {
    const auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ws::ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = ws::envelopeFromScore(c).value();
    r.kind = ws::ChangeKind::ManualEdit;
    r.reason = "PLANT reason";
    return svc.commit(r, ws::Actor::user()).ok();
}

// One answer: it stands with the kept list, it holds a planted name where it must, and it is as the listing describes it.
bool judge(const std::string& tool, const Json& got, bool mustHold, bool yes, const Json& listed) {
    if (got["isError"].asBool(true)) {
        check(false, tool + " failed: " + got.dump().substr(0, 300));
        return false;
    }
    const Json& data = got["structuredContent"];
    const std::string text = got["content"].asArray().at(0)["text"].asString();
    const bool mark = data[kField].asBool(false);
    check(!mustHold || hasPlanted(data.dump()), tool + ": no planted name in the answer");
    check(!hasPlanted(data.dump()) || yes, tool + ": gives a planted name, but the kept list says no");
    check(mark == yes && data.contains(kField) == yes, tool + (yes ? ": the answer isn't marked" : ": the answer is marked"));
    check(mcp::validate(listed["outputSchema"], data).empty(), tool + ": the answer isn't as the listing describes it");
    if (!text.empty() && text[0] == '{') check(text == data.dump(), tool + ": the text of the answer is other data than its fields");
    return true;
}
}  // namespace

MG_TEST_MAIN_ARGS(song_text_mark_check, int argc, char** argv) {
    if (argc != 3) return std::fprintf(stderr, "usage: song_text_mark_check <song-text-tools.tsv> <free-text-fields.tsv>\n"), 2;

    // The kept list.
    std::map<std::string, Row> kept;
    bool head = true;
    for (const auto& line : lines(argv[1])) {
        const auto c = cells(line);
        if (std::exchange(head, false)) {
            check(line == "tool\tsong_text\tplace\treason", "the kept list has another first line");
            continue;
        }
        if (c.size() != 4 || (c[1] != "yes" && c[1] != "no") || c[3].empty()) {
            check(false, "bad row: " + line);
            continue;
        }
        check(kept.emplace(c[0], Row{c[1] == "yes", c[2], c[3]}).second, "listed twice: " + c[0]);
    }
    std::set<std::string> freeText;
    for (const auto& line : lines(argv[2])) {
        const auto c = cells(line);
        if (c.size() > 1) freeText.insert(c[1]);
    }
    for (const auto& [tool, row] : kept)
        if (row.place != "-") check(row.yes && freeText.count("mcp:" + tool + ":out/" + row.place) == 1, tool + ": " + row.place + " isn't in the free-text list");

    // The listing of both servers: the kept list has every tool, and the field stands with the yes rows only.
    mcp::ToolRegistry all = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(all, mcp::ProposeInput::ScoreOrCandidate);
    mcp::registerSongMergeTools(all);
    std::map<std::string, Json> listed;
    const Json listing = all.toolList();  // kept: asArray gives a reference into it
    for (const auto& tool : listing.asArray()) {
        const std::string name = tool["name"].asString();
        listed[name] = tool;
        const auto row = kept.find(name);
        if (row == kept.end()) {
            check(false, name + " isn't in the kept list");
            continue;
        }
        check(listsField(tool) == row->second.yes, name + (row->second.yes ? ": the listing doesn't have the field" : ": the listing has the field, but the tool gives no song text"));
    }
    for (const auto& [tool, row] : kept) check(listed.count(tool) == 1, tool + " is in the kept list, but there is no such tool");
    const Json document = all.exportDocument();  // kept: asArray gives a reference into it
    for (const auto& tool : document["tools"].asArray())
        check(tool["outputSchema"] == listed[tool["name"].asString()]["outputSchema"], tool["name"].asString() + ": the exported list describes another answer");

    // Real answers.
    Server s;
    s.session = s.call("workspace.open_session", Json::object())["structuredContent"]["session_id"].asString();
    const Json projects = s.call("workspace.list_projects", s.arguments(true, {}))["structuredContent"]["projects"];
    check(projects.size() == 1, "the planted song isn't listed");
    if (projects.size() != 1) return 1;
    const std::string project = projects.asArray()[0]["project_id"].asString();
    const Json plan{std::string(kPlan)};
    const std::vector<Call> calls{
        {"workspace.open_project", true, true, {}},
        {"score.summary", true, true, {}},
        {"score.sections", true, true, {}},
        {"score.motifs", true, true, {}},
        {"score.form", true, true, {}},
        {"arrangement.sections", false, true, {{"spec", Json("plantpart:8:0.5:DB")}}},  // a label is a-z, 0-9 and _ only
        {"arrangement.roles", true, true, {}},
        {"arrangement.density", true, true, {}},
        {"evaluate.metrics", true, false, {}},
        {"score.harmony", true, false, {}},
        {"score.screen", true, true, {{"references", Json(JsonArray{Json(JsonObject{{"label", Json("reference 1")}, {"provenance", Json("original")},
            {"notes", Json(JsonArray{Json(JsonObject{{"pitch", Json(60)}, {"start", Json(0)}, {"duration", Json(480)}})})}})})}}},
        {"evaluate.adherence", true, true, {{"mgl", plan}}},
        {"evaluate.uncertainty", true, false, {{"perturbation", Json("transpose")}}},
        {"evolve.rank", true, false, {{"objectives", Json(JsonArray{Json(JsonObject{{"metric", Json("pitch.range_semitones")}, {"sense", Json("more")}})})}}},
        {"export.audio_preview", true, false, {{"seconds", Json(1)}}},
        {"candidate.list", false, false, {{"session_id", Json(s.session)}}},
        {"mgl.format", false, true, {{"source", plan}}},
        {"mgl.validate", false, false, {{"source", plan}}},
        {"mgl.lint", false, false, {{"source", plan}}},
        {"metrics.catalog", false, false, {}},
        {"engines.search", false, false, {}},
        {"evolve.operators", false, false, {}},
    };
    int marked = 0;
    std::set<std::string> answered;
    for (const auto& c : calls) {
        const std::string tool = c.tool;
        s.project = project;
        const Json args = s.arguments(c.song, c.more);
        const Json got = s.call(tool, args);
        const bool yes = kept[tool].yes;
        if (!judge(tool, got, c.planted, yes, listed[tool])) continue;
        const Json& data = got["structuredContent"];
        marked += yes;
        answered.insert(tool);

        // Without the server the tool answers as before (the studio's own role requests).
        mcp::ToolContext ctx;
        ctx.deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        ctx.workspace = s.sessions.get();
        ctx.exportAllowed = true;
        const auto own = all.call(tool, args, ctx);
        if (!own || own->isError) {
            check(false, tool + " fails without the server");
            continue;
        }
        check(!own->structured.contains(kField), tool + ": the tool itself adds the field");
        Json with = own->structured;
        if (yes) with[kField] = Json(true);
        check(with == data, tool + ": the server changes more than the field");
    }
    check(marked == 15, "marked answers: " + std::to_string(marked) + ", expected 15");

    // The yes rows without a place: the free-text list has no field of theirs, so a real answer with a planted name proves each.
    const auto real = [&](Server& on, const std::string& tool, const Json& args) {
        const Json got = on.call(tool, args);
        judge(tool, got, true, kept[tool].yes, listed[tool]);
        answered.insert(tool);
        return got["structuredContent"];
    };
    s.project = project;
    const Json opened = s.call("workspace.open_project", s.arguments(true, {}))["structuredContent"];
    real(s, "harmony.apply",
         s.arguments(true, {{"base_revision", opened["revision"]}, {"harmony", Json("PLANTHARM")}, {"preview", Json(true)},
                            {"revisions", Json(JsonArray{Json(JsonObject{{"bar", Json(2)}, {"chords", Json(JsonArray{Json("Dm")})}})})}}));
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "PLANT song").take();
        const bool made = commitOn(svc, "main", planted(43)) && svc.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok() &&
                          commitOn(svc, "idea", planted(45, "PLANTmotif"))  /* the merge names the motif it takes */;
        check(made, "the planted song isn't stored");
        Server w(svc);
        real(w, "song.info", Json::object());
        real(w, "song.history", Json::object());
        const Json now = real(w, "song.read", Json::object());
        real(w, "song.merge", w.arguments(false, {{"from", Json("idea")}, {"into", Json("main")}}));
        const Json candidate =
            w.call("mgl.compile_candidate", w.arguments(false, {{"source", plan}, {"base_revision", now["revision_token"]}, {"reason", Json("PLANT reason")}}))["structuredContent"];
        const std::string revision = candidate["candidate_revision"].asString(), hash = candidate["candidate_hash"].asString();
        const Json which = w.arguments(false, {{"candidate_revision", Json(revision)}, {"candidate_hash", Json(hash)}});
        Json into = which;
        into["into"] = Json("main");
        real(w, "song.promote", into);
        auto person = ws::DocumentBridge::attach(svc).take();
        const auto id = ws::RevisionId::parse(revision);
        const auto from = ws::BranchId::parse(candidate["origin_branch"].asString());
        check(id.ok() && from.ok() && ws::acceptStoredCandidate(person, id.value(), hash, now["revision_token"].asString(), "the person's yes", from.value()).ok(),
              "the candidate isn't accepted");
        real(w, "song.export", which);
        real(w, "song.compose_draft", w.arguments(false, {{"preset", Json("progressive_trance")}, {"form", Json("A:8,B:8")}, {"seed", Json(11)}, {"title", Json("PLANT study")}, {"critique_rounds", Json(0)}}));
    }
    {   // A song from a file: its chord names are whatever the file says.
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "PLANT song").take();
        Composition song = planted(43);
        ChordEvent chord;
        chord.duration = 1920;
        chord.symbol = "PLANT chord name";
        chord.roman = "PLANT numeral";
        chord.pitchClasses = {0, 4, 7};
        song.chords.push_back(chord);
        check(commitOn(svc, "main", song), "the song with the planted chord isn't stored");
        Server w(svc);
        w.session = w.call("workspace.open_session", Json::object())["structuredContent"]["session_id"].asString();
        const Json offered = w.call("workspace.list_projects", w.arguments(true, {}))["structuredContent"]["projects"];
        check(offered.size() == 1, "the song isn't offered as a project");
        if (offered.size() == 1) {
            w.project = offered.asArray()[0]["project_id"].asString();
            (void)w.call("workspace.open_project", w.arguments(true, {}));
            const std::string said = real(w, "score.harmony", w.arguments(true, {})).dump();
            check(has(said, "PLANT chord name") && has(said, "PLANT numeral"), "score.harmony doesn't give the planted chord name and numeral: " + said.substr(0, 400));
        }
    }
    for (const auto& [tool, row] : kept)
        if (row.yes && row.place == "-") check(answered.count(tool) == 1, tool + ": a yes row without a place needs a real answer in this check");

    // An error answer isn't marked.
    const Json refused = s.call("score.summary", s.arguments(true, {{"project_id", Json("p_00000000000000000000000000000000")}}));
    check(refused["isError"].asBool(false) && !has(refused.dump(), kField), "an error answer is marked or wasn't an error");

    if (failures) return std::fprintf(stderr, "song_text_mark: %d failures\n", failures), 1;
    std::puts("song_text_mark: OK");
    return 0;
}
