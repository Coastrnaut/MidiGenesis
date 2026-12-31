// MG-4736: workspace.commit_song refuses a proposal that was made on an older song, whichever revision the caller names, because the
// proposal holds the whole song. Through the MCP server's tool calls; nothing leaves the process. Modes: see the end.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>
#include <random>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/workspace.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;

const char* kBrief = R"MGL(MGL 1
COMPOSITION "Two assistants"
KEY C_MAJOR
TEMPO 110
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)MGL";

std::string transpose(const std::string& track) {
    return R"({"mgl_patch":1,"base_revision":"r1-ignored","ops":[{"op":"adjust_track","track":")" + track + R"(","transpose":12}]})";
}

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
const Json& content(const Json& r) { return r["result"]["structuredContent"]; }
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// One song in one MCP session.
struct Client {
    fs::path root;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    std::string session, song, first;
    int id = 1;

    Client() {
        root = fs::temp_directory_path() / ("mg_old_proposal_" + std::to_string(std::random_device{}()));
        fs::create_directories(root);
        mcp::WorkspaceConfig config;
        config.roots = {root};
        sessions = mcp::WorkspaceSessions::create(config).take();
        mcp::ServerOptions options;
        options.workspace = sessions.get();
        (void)options.permissions.grantFromLaunch("candidate.write");
        server.emplace(mcp::builtinRegistry(), std::move(options));
        session = content(call("workspace.open_session", {}))["session_id"].asString();
        const Json made = call("workspace.create_song", {{"title", "Two assistants"}, {"mgl", kBrief}});
        song = content(made)["song_id"].asString();
        first = content(made)["revision"].asString();
    }
    ~Client() {
        std::error_code ignored;
        fs::remove_all(root, ignored);
    }
    Json call(const char* tool, std::initializer_list<std::pair<const char*, std::string>> arguments) {
        Json args = Json::object(), meta = Json::object(), params = Json::object(), message = Json::object();
        if (!session.empty()) args["session_id"] = Json(session);
        if (!song.empty()) args["song_id"] = Json(song);
        for (const auto& [name, value] : arguments) args[name] = Json(value);
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = args;
        params["_meta"] = meta;
        message["jsonrpc"] = Json("2.0");
        message["id"] = Json(id++);
        message["method"] = Json("tools/call");
        message["params"] = params;
        return *server->handle(message);
    }
    std::string propose(const std::string& track, const std::string& revision) {
        return content(call("workspace.revise_song", {{"base_revision", revision}, {"transaction", transpose(track)}}))["proposal_id"].asString();
    }
    Json commit(const std::string& proposal, const std::string& revision) {
        return call("workspace.commit_song", {{"proposal_id", proposal}, {"base_revision", revision}});
    }
    std::string revision() { return content(call("workspace.open_song", {}))["revision"].asString(); }
    std::size_t versions() { return stored().history(mcp::kSongBranch, 100).value().size(); }
    int lowest(const std::string& track) {
        int low = 128;
        for (const Track& t : stored().snapshot(mcp::kSongBranch).value().envelope.score.tracks)
            if (t.name == track)
                for (const Note& n : t.notes) low = std::min(low, n.pitch);
        return low;
    }

private:
    ws::WorkspaceService& stored() { return *sessions->session(session)->songs.at(song).service; }
};

int olderProposalRefused() {
    Client c;
    CHECK(!c.first.empty());
    const int lead = c.lowest("LEAD"), bass = c.lowest("BASS");
    const std::string a = c.propose("LEAD", c.first), b = c.propose("BASS", c.first);
    CHECK(!a.empty() && !b.empty());
    CHECK(!isError(c.commit(a, c.first)));
    const std::string second = c.revision();
    const std::size_t versions = c.versions();
    CHECK(second != c.first && c.lowest("LEAD") == lead + 12);
    // The newest revision, the proposal's own, and the newest again: the same answer, so the proposal is kept.
    std::string first;
    for (const std::string& named : {second, c.first, second}) {
        const Json refused = c.commit(b, named);
        CHECK(isError(refused));
        const std::string why = text(refused);
        CHECK(has(why, "ws.service.stale") && has(why, c.first) && has(why, second));
        CHECK(has(why, "nothing was stored") && has(why, "workspace.revise_song"));  // MG-4670's sentence
        if (first.empty()) first = why;
        CHECK(why == first);
        CHECK(c.revision() == second && c.versions() == versions);
        CHECK(c.lowest("LEAD") == lead + 12 && c.lowest("BASS") == bass);
    }
    return 0;
}

int proposedAgainCommits() {
    Client c;
    const int lead = c.lowest("LEAD"), bass = c.lowest("BASS");
    const std::string a = c.propose("LEAD", c.first), b = c.propose("BASS", c.first);
    CHECK(!isError(c.commit(a, c.first)));
    const std::string second = c.revision();
    CHECK(isError(c.commit(b, second)));
    const std::string again = c.propose("BASS", second);
    CHECK(!again.empty() && !isError(c.commit(again, second)));
    CHECK(c.lowest("LEAD") == lead + 12 && c.lowest("BASS") == bass + 12);
    return 0;
}

int currentProposalCommits() {
    Client c;
    const int bass = c.lowest("BASS");
    const std::string p = c.propose("BASS", c.first);
    // Another named revision keeps the refusal it had, and the proposal can still be committed.
    const std::string other = "w1-999-" + c.first.substr(c.first.rfind('-') + 1);
    const Json refused = c.commit(p, other);
    CHECK(isError(refused) && has(text(refused), "ws.service.stale") && !has(text(refused), "since this change was prepared"));
    CHECK(c.revision() == c.first);
    CHECK(!isError(c.commit(p, c.first)));
    const std::string second = c.revision();
    const std::size_t versions = c.versions();
    CHECK(second != c.first && c.lowest("BASS") == bass + 12);
    for (const std::string& named : {c.first, second}) {
        const Json twice = c.commit(p, named);
        CHECK(isError(twice) && has(text(twice), "mcp.workspace.unknown_proposal"));
    }
    CHECK(c.revision() == second && c.versions() == versions);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mcp_old_proposal_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (mode == "older_proposal_refused") failed = olderProposalRefused();
    if (mode == "proposed_again_commits") failed = proposedAgainCommits();
    if (mode == "current_proposal_commits") failed = currentProposalCommits();
    if (failed) return failed;
    std::printf("mcp_old_proposal_check: OK %s\n", mode.c_str());
    return 0;
}
