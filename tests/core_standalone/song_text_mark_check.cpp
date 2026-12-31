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
SECTION PLANTVERSE 4 BARS { TYPE VERSE; HARMONY h }
HARMONY h { C | F | G7 | Am }
THEME PLANTHOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK PLANTBASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
TRACK PLANTLEAD { ROLE LEAD; THEME PLANTHOOK }
)MGL";

bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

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
        if (!o.permissions.grantFromLaunch("candidate.write").ok()) std::abort();
        server.emplace(mcp::builtinRegistry(), std::move(o));
    }
    ~Server() {
        server.reset();
        sessions.reset();
        mgtest::cleanupTemp(root);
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
    for (const auto& tool : all.toolList().asArray()) {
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
    for (const auto& tool : all.exportDocument()["tools"].asArray())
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
        {"arrangement.sections", true, true, {}},
        {"arrangement.roles", true, true, {}},
        {"arrangement.density", true, true, {}},
        {"evaluate.metrics", true, false, {}},
        {"score.harmony", true, false, {}},
        {"mgl.format", false, true, {{"source", plan}}},
        {"mgl.validate", false, false, {{"source", plan}}},
        {"mgl.lint", false, false, {{"source", plan}}},
        {"metrics.catalog", false, false, {}},
        {"engines.search", false, false, {}},
        {"evolve.operators", false, false, {}},
    };
    int marked = 0;
    for (const auto& c : calls) {
        const std::string tool = c.tool;
        s.project = project;
        const Json args = s.arguments(c.song, c.more);
        const Json got = s.call(tool, args);
        if (got["isError"].asBool(true)) {
            check(false, tool + " failed: " + got.dump().substr(0, 300));
            continue;
        }
        const Json& data = got["structuredContent"];
        const std::string text = got["content"].asArray().at(0)["text"].asString();
        const bool mark = data[kField].asBool(false), yes = kept[tool].yes;
        check(!c.planted || has(data.dump(), "PLANT"), tool + ": no planted name in the answer");
        check(!has(data.dump(), "PLANT") || yes, tool + ": gives a planted name, but the kept list says no");
        check(mark == yes && data.contains(kField) == yes, tool + (yes ? ": the answer isn't marked" : ": the answer is marked"));
        check(mcp::validate(listed[tool]["outputSchema"], data).empty(), tool + ": the answer isn't as the listing describes it");
        if (!text.empty() && text[0] == '{') check(text == data.dump(), tool + ": the text of the answer is other data than its fields");
        marked += mark;

        // Without the server the tool answers as before (the studio's own role requests).
        mcp::ToolContext ctx;
        ctx.deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        ctx.workspace = s.sessions.get();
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
    check(marked == 12, "marked answers: " + std::to_string(marked) + ", expected 12");

    // An error answer isn't marked.
    const Json refused = s.call("score.summary", s.arguments(true, {{"project_id", Json("p_00000000000000000000000000000000")}}));
    check(refused["isError"].asBool(false) && !has(refused.dump(), kField), "an error answer is marked or wasn't an error");

    if (failures) return std::fprintf(stderr, "song_text_mark: %d failures\n", failures), 1;
    std::puts("song_text_mark: OK");
    return 0;
}
