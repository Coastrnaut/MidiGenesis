// MG-3757 Qt-free check: over MCP a planted brief creates a song by id, a revision is proposed and committed, and reading
// the song again shows it (AC-1); no song tool accepts or returns a file path (AC-2); a role-restricted session can only
// propose and its commit is refused (AC-3). Drives the real McpServer JSON-RPC handler; nothing is written to disk.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/workspace.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

// The planted brief: a short groove the assistant writes as MGL.
const char* kBrief = R"MGL(MGL 1
COMPOSITION "Session song"
KEY C_MAJOR
TEMPO 110
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)MGL";

const char* kAdjust = R"({"mgl_patch":1,"base_revision":"r1-ignored","ops":[{"op":"adjust_track","track":"BASS","transpose":12}]})";
const char* kAdjustOther = R"({"mgl_patch":1,"base_revision":"r1-ignored","ops":[{"op":"adjust_track","track":"BASS","transpose":-5}]})";
const char* kNoop =R"({"mgl_patch":1,"base_revision":"r1-ignored","ops":[{"op":"adjust_track","track":"BASS","transpose":0}]})";

struct Harness {
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    fs::path root;
    int id = 1;
    std::vector<Json> results;  // every response, for the path scan
    Harness() {
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_mcp_session_song_" + std::to_string(rd()));
        fs::create_directories(root);
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::ServerOptions o;
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    ~Harness() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    Json request(const char* method, Json params) {
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json(method);
        msg["params"] = std::move(params);
        Json r = *server->handle(msg);
        results.push_back(r);
        return r;
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        return request("tools/call", std::move(params));
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }
// Every string value of a response (the text content is JSON again and is walked as well).
void strings(const Json& j, std::vector<std::string>& out) {
    if (j.isString()) {
        out.push_back(j.asString());
        if (auto inner = Json::parse(j.asString()); inner.ok() && (inner.value().isObject() || inner.value().isArray())) strings(inner.value(), out);
    } else if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            (void)k;
            strings(v, out);
        }
    } else if (j.isArray()) {
        for (const auto& v : j.asArray()) strings(v, out);
    }
}

bool refusedWith(const Json& r, const char* code) { return isError(r) && text(r).find(code) != std::string::npos; }

Json args(std::initializer_list<std::pair<const char*, Json>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = v;
    return o;
}

// AC-2: no property of a song tool's schemas names a path, file, directory, root or actor.
bool schemaNamesPath(const Json& schema) {
    if (schema.isObject()) {
        for (const auto& [k, v] : schema.asObject()) {
            if (k == "properties" && v.isObject())
                for (const auto& [name, sub] : v.asObject()) {
                    (void)sub;
                    for (const char* bad : {"path", "file", "dir", "root", "actor", "folder"})
                        if (name.find(bad) != std::string::npos) return true;
                }
            if (schemaNamesPath(v)) return true;
        }
    } else if (schema.isArray()) {
        for (const auto& v : schema.asArray())
            if (schemaNamesPath(v)) return true;
    }
    return false;
}
}  // namespace

MG_TEST_MAIN(mcp_session_song_check) {
    Harness h;
    const Json opened = h.call("workspace.open_session", Json::object());
    CHECK(!isError(opened));
    const std::string sid = sc(opened)["session_id"].asString();

    // ---- AC-1: create -> revise -> commit -> open shows the committed revision ----
    const Json created = h.call("workspace.create_song", args({{"session_id", Json(sid)}, {"title", Json("Session song")}, {"mgl", Json(kBrief)}}));
    CHECK(!isError(created));
    const std::string song = sc(created)["song_id"].asString();
    const std::string rev1 = sc(created)["revision"].asString();
    CHECK(std::regex_match(song, std::regex("^g_[0-9a-f]{32}$")));
    CHECK(!rev1.empty());
    CHECK(sc(created)["summary"]["title"].asString() == "Session song");
    CHECK(sc(created)["summary"]["tracks"].asArray().size() == 2);
    CHECK(sc(created)["summary"]["notes"].asInt() > 0);

    const Json read1 = h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}}));
    CHECK(!isError(read1) && sc(read1)["revision"].asString() == rev1);
    CHECK(sc(read1)["mgl"].asString().find("TRACK BASS") != std::string::npos);

    const Json proposed = h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev1)},
                                                                {"transaction", Json(kAdjust)}}));
    CHECK(!isError(proposed));
    const std::string proposal = sc(proposed)["proposal_id"].asString();
    CHECK(std::regex_match(proposal, std::regex("^q_[0-9a-f]{32}$")));
    CHECK(sc(proposed)["diff"]["notes_modified"].asInt() > 0);
    // Proposing changes nothing.
    CHECK(sc(h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}})))["revision"].asString() == rev1);

    const Json committed = h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"proposal_id", Json(proposal)},
                                                                 {"base_revision", Json(rev1)}}));
    CHECK(!isError(committed));
    const std::string rev2 = sc(committed)["revision"].asString();
    CHECK(rev2 != rev1);
    const Json read2 = h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}}));
    CHECK(!isError(read2) && sc(read2)["revision"].asString() == rev2);
    CHECK(sc(read2)["summary"]["notes"].asInt() == sc(created)["summary"]["notes"].asInt());

    // ---- refusals ----
    // a committed proposal is gone
    CHECK(refusedWith(h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"proposal_id", Json(proposal)},
                                                            {"base_revision", Json(rev2)}})),
                      "mcp.workspace.unknown_proposal"));
    // stale: a revision proposed against rev2, then another committed first
    const Json pA = h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev2)},
                                                          {"transaction", Json(kAdjust)}}));
    const Json pB = h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev2)},
                                                          {"transaction", Json(kAdjust)}}));
    // MG-4670: a third proposal on rev2 that differs from A, so committing it on the new head would store a real change
    const Json pD = h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev2)},
                                                          {"transaction", Json(kAdjustOther)}}));
    CHECK(!isError(pA) && !isError(pB) && !isError(pD));
    const Json cA = h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                          {"proposal_id", sc(pA)["proposal_id"]}, {"base_revision", Json(rev2)}}));
    CHECK(!isError(cA));
    const std::string rev3 = sc(cA)["revision"].asString();
    CHECK(refusedWith(h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                            {"proposal_id", sc(pB)["proposal_id"]}, {"base_revision", Json(rev2)}})),
                      "ws.service.stale"));
    // MG-4670 FR-001/FR-002/FR-003: D (prepared on rev2) committed while naming the new head rev3 is refused as stale,
    // the refusal names both revisions, nothing is stored, A's change stays, and D is kept for a second identical refusal.
    {
        const std::string mglAtRev3 = sc(h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}})))["mgl"].asString();
        const Json cD = h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                              {"proposal_id", sc(pD)["proposal_id"]}, {"base_revision", Json(rev3)}}));
        CHECK(refusedWith(cD, "ws.service.stale"));
        CHECK(refusedWith(cD, std::string(rev2).c_str()));
        CHECK(refusedWith(cD, std::string(rev3).c_str()));
        CHECK(refusedWith(cD, std::string("workspace.revise_song").c_str()));
        const Json afterD = h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}}));
        CHECK(sc(afterD)["revision"].asString() == rev3);
        CHECK(sc(afterD)["mgl"].asString() == mglAtRev3);
        CHECK(refusedWith(h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                                {"proposal_id", sc(pD)["proposal_id"]}, {"base_revision", Json(rev3)}})),
                          "ws.service.stale"));
        CHECK(sc(h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}})))["revision"].asString() == rev3);
    }
    CHECK(refusedWith(h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev2)},
                                                            {"transaction", Json(kAdjust)}})),
                      "ws.service.stale"));
    // no-op
    const Json pN = h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev3)},
                                                          {"transaction", Json(kNoop)}}));
    if (!isError(pN))
        CHECK(refusedWith(h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                                {"proposal_id", sc(pN)["proposal_id"]}, {"base_revision", Json(rev3)}})),
                          "ws.service.noop"));
    // unknown track in the transaction
    CHECK(refusedWith(h.call("workspace.revise_song",
                             args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev3)},
                                   {"transaction", Json(R"({"mgl_patch":1,"base_revision":"r1-x","ops":[{"op":"adjust_track","track":"NOPE","transpose":1}]})")}})),
                      "mcp.workspace.transaction_refused"));
    // MG-4670 FR-004: a proposal prepared on the head commits as before and is then gone
    {
        const Json pC = h.call("workspace.revise_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}, {"base_revision", Json(rev3)},
                                                              {"transaction", Json(kAdjustOther)}}));
        CHECK(!isError(pC));
        const Json cC = h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                              {"proposal_id", sc(pC)["proposal_id"]}, {"base_revision", Json(rev3)}}));
        CHECK(!isError(cC));
        const std::string rev4 = sc(cC)["revision"].asString();
        CHECK(!rev4.empty() && rev4 != rev3);
        CHECK(sc(h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)}})))["revision"].asString() == rev4);
        CHECK(refusedWith(h.call("workspace.commit_song", args({{"session_id", Json(sid)}, {"song_id", Json(song)},
                                                                {"proposal_id", sc(pC)["proposal_id"]}, {"base_revision", Json(rev4)}})),
                          "mcp.workspace.unknown_proposal"));
    }
    // invalid brief, bad title, unknown ids
    CHECK(refusedWith(h.call("workspace.create_song", args({{"session_id", Json(sid)}, {"title", Json("x")}, {"mgl", Json("MGL 1\nTRACK {")}})),
                      "mcp.workspace.invalid_plan"));
    CHECK(refusedWith(h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json("g_00000000000000000000000000000000")}})),
                      "mcp.workspace.unknown_song"));
    CHECK(refusedWith(h.call("workspace.open_song", args({{"session_id", Json("s_00000000000000000000000000000000")}, {"song_id", Json(song)}})),
                      "mcp.workspace.unknown_session"));
    // FR-007: every version on the writing branch after the first is an assistant's agent_patch, and the person's main
    // branch still holds only its first version.
    {
        mcp::Session* session = h.sessions->session(sid);
        CHECK(session != nullptr);
        auto& entry = session->songs.at(song);
        auto main = entry.service->history("main", 100);
        CHECK(main.ok() && main.value().size() == 1);
        auto writing = entry.service->history(mcp::kSongBranch, 100);
        CHECK(writing.ok() && writing.value().size() >= 3);
        std::size_t agentPatches = 0;
        for (const auto& v : writing.value()) {
            auto meta = entry.service->revisionMetadata(v.record.id.str());
            CHECK(meta.ok());
            if (meta.value().operation == "create") continue;
            CHECK(meta.value().authorType == ws::ActorKind::Agent);
            CHECK(meta.value().operation == "agent_patch");
            ++agentPatches;
        }
        CHECK(agentPatches >= 3);  // the created brief, rev2 and rev3
    }
    // a path where an id goes is refused by the schema
    CHECK(isError(h.call("workspace.open_song", args({{"session_id", Json(sid)}, {"song_id", Json("C:/songs/a.mgl")}}))));

    // ---- AC-3: a role-restricted session proposes but cannot commit ----
    const Json opened2 = h.call("workspace.open_session", Json::object());
    const std::string sid2 = sc(opened2)["session_id"].asString();
    CHECK(h.sessions->restrictSession(sid2, {"workspace.session", "score.read", "candidate.write"}).ok());
    const Json c2 = h.call("workspace.create_song", args({{"session_id", Json(sid2)}, {"title", Json("Role song")}, {"mgl", Json(kBrief)}}));
    CHECK(!isError(c2));
    const std::string song2 = sc(c2)["song_id"].asString(), r2 = sc(c2)["revision"].asString();
    const Json p2 = h.call("workspace.revise_song", args({{"session_id", Json(sid2)}, {"song_id", Json(song2)}, {"base_revision", Json(r2)},
                                                          {"transaction", Json(kAdjust)}}));
    CHECK(!isError(p2));
    CHECK(refusedWith(h.call("workspace.commit_song", args({{"session_id", Json(sid2)}, {"song_id", Json(song2)},
                                                            {"proposal_id", sc(p2)["proposal_id"]}, {"base_revision", Json(r2)}})),
                      "mcp.workspace.propose_only"));
    CHECK(sc(h.call("workspace.open_song", args({{"session_id", Json(sid2)}, {"song_id", Json(song2)}})))["revision"].asString() == r2);
    // one session never reaches another session's song
    CHECK(refusedWith(h.call("workspace.open_song", args({{"session_id", Json(sid2)}, {"song_id", Json(song)}})), "mcp.workspace.unknown_song"));

    // ---- AC-2: schemas and every result text are free of paths ----
    const mcp::ToolRegistry registry = mcp::builtinRegistry();
    int seen = 0;
    for (const char* name : {"workspace.create_song", "workspace.open_song", "workspace.revise_song", "workspace.commit_song"}) {
        const mcp::ToolSpec* t = registry.find(name);
        if (!t) continue;
        ++seen;
        CHECK(!schemaNamesPath(t->inputSchema));
        CHECK(!schemaNamesPath(t->outputSchema));
    }
    CHECK(seen == 4);
    const std::string rootText = h.root.generic_string(), rootNative = h.root.string();
    const std::regex pathLike("(^|[\\s'(=])[A-Za-z]:[\\\\/]|^\\\\\\\\|/tmp/|/home/|/Users/");
    for (const auto& r : h.results) {
        std::vector<std::string> all;
        strings(r, all);
        for (const auto& t : all) {
            CHECK(t.find(rootText) == std::string::npos && t.find(rootNative) == std::string::npos);
            if (t.find("C:/songs/a.mgl") != std::string::npos) continue;  // the refused argument, echoed by the schema check
            if (std::regex_search(t, pathLike)) {
                std::fprintf(stderr, "path-like text: %s\n", t.substr(0, 300).c_str());
                return 1;
            }
        }
    }
    std::printf("mcp_session_song_check: OK\n");
    return 0;
}
