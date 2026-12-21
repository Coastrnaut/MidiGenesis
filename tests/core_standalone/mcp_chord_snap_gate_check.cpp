// MG-3791 (specs/3791-mg-3791-chord-snap-mcp-compile-candidate). The journey over the real tool server, for every motif and phrase
// engine: open a session, compile a plan with chord_snap into a candidate (permission candidate.write), gate the candidate. Then the
// refusals, each with nothing stored. In process; no provider, no path argument. Prints "mcp_chord_snap_gate_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>

#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/workspace.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)
#define CHECK(x) CHECK_MSG(x, "")

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

// The tool server with one open session over an empty project folder.
struct Server {
    fs::path root;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    std::string session;
    int id = 1;

    explicit Server(bool mayStoreCandidates) {
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_mcp_snap_gate_" + std::to_string(rd()));
        fs::create_directories(root);
        mcp::WorkspaceConfig config;
        config.roots = {root};
        sessions = mcp::WorkspaceSessions::create(config).take();
        mcp::ServerOptions options;
        options.workspace = sessions.get();
        if (mayStoreCandidates) (void)options.permissions.grantFromLaunch("candidate.write");
        server.emplace(mcp::builtinRegistry(), std::move(options));
        session = answer(call("workspace.open_session", Json::object()))["session_id"].asString("");
    }
    ~Server() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json message = Json::object();
        message["jsonrpc"] = Json("2.0");
        message["id"] = Json(id++);
        message["method"] = Json("tools/call");
        message["params"] = std::move(params);
        return *server->handle(message);
    }
    static Json answer(const Json& r) { return r["result"]["structuredContent"]; }

    Json compile(const std::string& source) {
        Json a = Json::object();
        a["session_id"] = Json(session);
        a["source"] = Json(source);
        a["seed"] = Json(3);
        return call("mgl.compile_candidate", a);
    }
    // The arguments that name the candidate of a compile answer, as they are.
    Json candidate(const Json& compiled) const {
        Json a = Json::object();
        a["session_id"] = Json(session);
        a["project_id"] = compiled["project_id"];
        a["candidate_id"] = compiled["candidate_id"];
        return a;
    }
    std::size_t candidates() {
        Json a = Json::object();
        a["session_id"] = Json(session);
        return answer(call("candidate.list", a))["candidates"].size();
    }
};

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) { return r.contains("error") ? r["error"]["message"].asString() : r["result"]["content"].asArray()[0]["text"].asString(); }

std::string plan(const std::string& engine, const std::string& param) {
    return "MGL 1\nCOMPOSITION \"Journey\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { C | Am | F | G }\n"
           "TRACK LEAD { ENGINE " + engine + "; ROLE LEAD; REGISTER C4..C6" + (param.empty() ? "" : "; PARAM " + param) + " }\n";
}

// Notes on beats 1 and 3, and how many of them belong to the chord of their bar (C, Am, F, G in turn).
struct StrongNotes {
    int all = 0, chordTones = 0;
    double share() const { return all ? static_cast<double>(chordTones) / all : 0.0; }
    void add(const Json& notes) {
        static const int chords[4][3] = {{0, 4, 7}, {9, 0, 4}, {5, 9, 0}, {7, 11, 2}};
        for (const Json& n : notes.asArray()) {
            const std::int64_t tick = n["tick_in_bar"].asInt();
            if (tick != 0 && tick != 960) continue;
            const auto& chord = chords[(n["bar"].asInt() - 1) % 4];
            ++all;
            chordTones += std::find(chord, chord + 3, static_cast<int>(n["pitch"].asInt() % 12)) != chord + 3 ? 1 : 0;
        }
    }
};
bool followsChords(const StrongNotes& on, const StrongNotes& off) { return on.share() >= 0.85 && on.share() > off.share(); }

int journey() {
    int engines = 0;
    StrongNotes on, off;
    for (const gen::StrategyInfo& s : gen::GeneratorRegistry::builtin().list()) {
        if (s.category != "motif" && s.category != "phrase") continue;
        ++engines;
        Server h(true);
        CHECK(!h.session.empty());
        for (const bool snap : {true, false}) {
            const Json compiled = h.compile(plan(s.id, snap ? "chord_snap = 1" : ""));
            CHECK_MSG(!isError(compiled), s.id + ": " + text(compiled));
            const Json c = Server::answer(compiled);
            CHECK_MSG(c["target"].asString() == "session" && !c["project_changed"].asBool(true) && c["notes"].asInt() > 0, s.id);
            const Json gated = h.call("evaluate.gate", h.candidate(c));
            CHECK_MSG(!isError(gated), s.id + ": " + text(gated));
            const Json g = Server::answer(gated);
            CHECK_MSG(g["passed"].asBool(false) && g["errors"].asInt() == 0, s.id + ": " + text(gated));
            CHECK_MSG(g["revision"].asString() == c["revision"].asString() && g["lock_reference"].asString() == "project", s.id);

            Json a = h.candidate(c);
            a["track"] = Json("LEAD");
            a["limit"] = Json(500);
            const Json listed = h.call("score.notes", a);
            CHECK_MSG(!isError(listed) && Server::answer(listed)["next_offset"].asInt() == -1, s.id);
            (snap ? on : off).add(Server::answer(listed)["items"]);
        }
        CHECK_MSG(h.candidates() == 2 && fs::is_empty(h.root), s.id);
    }
    CHECK(engines >= 29);
    std::printf("%d engines; strong-beat chord tones %.3f with chord_snap, %.3f without\n", engines, on.share(), off.share());
    CHECK(followsChords(on, off));
    CHECK(!followsChords(off, off));  // planted: chord_snap does not reach the engine
    return 0;
}

int failingGate() {
    Server h(true);
    const Json c = Server::answer(h.compile(plan("motif_sequence_up", "chord_snap = 1")));
    Json a = h.candidate(c);
    a["required_roles"] = Json(JsonArray{Json("drums")});
    a["exact_bars"] = Json(12);
    const Json g = Server::answer(h.call("evaluate.gate", a));
    CHECK(!g["passed"].asBool(true) && g["errors"].asInt() >= 2);
    std::string said;
    for (const Json& d : g["diagnostics"].asArray()) said += d["code"].asString() + " " + d["message"].asString() + "\n";
    CHECK_MSG(contains(said, "drums") && contains(said, "16") && contains(said, "12"), said);
    // a candidate that was never stored
    Json unknown = h.candidate(c);
    unknown["candidate_id"] = Json("c_" + std::string(32, '0'));
    CHECK(isError(h.call("evaluate.gate", unknown)));
    return 0;
}

int refusals() {
    Server closed(false);
    const Json denied = closed.compile(plan("motif_sequence_up", "chord_snap = 1"));
    CHECK_MSG(isError(denied) && contains(text(denied), "mcp.permission.denied") && contains(text(denied), "candidate.write"), text(denied));
    CHECK(closed.candidates() == 0);

    Server h(true);
    for (const auto& [engine, param] : {std::pair<std::string, std::string>{"contour_arch", "chord_snap = 1"}, {"phrase_sentence", "chord_snap = 2"}}) {
        const Json r = h.compile(plan(engine, param));
        CHECK_MSG(isError(r) && contains(text(r), "mcp.compile.invalid") && contains(text(r), "chord_snap"), engine + ": " + text(r));
        CHECK(h.candidates() == 0);
    }
    CHECK(fs::is_empty(h.root));
    return 0;
}

}  // namespace

MG_TEST_MAIN(mcp_chord_snap_gate_check) {
    if (journey() != 0 || failingGate() != 0 || refusals() != 0) return 1;
    std::printf("mcp_chord_snap_gate_check: OK\n");
    return 0;
}
