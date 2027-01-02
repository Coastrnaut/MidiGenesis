// Qt-free MCP authoring check (MG-626): links mg_mcp/mg_core and runs in every preset including core-only.
// Drives the real McpServer (built-in tools plus the song tools) over an in-memory song workspace and a temporary
// session root:
//  - the research EP-7 journey: song.read -> mgl.compile_candidate -> song.export (refused: not approved, nothing
//    returned, main unchanged) -> the person's approval (SIMULATED IN THIS TEST through the workspace service API; in
//    the product the person approves in the studio) -> song.export (MGL text + Standard MIDI File in the result).
//    Four MCP calls, no path argument in any of them;
//  - refusals with nothing stored: locked material, stale token, plan-declared locks, hash mismatch, target conflict,
//    invalid MGL, path/file/actor arguments;
//  - session target: compile with and without an opened project (deterministic revision, locked chord refused);
//  - the documented transaction operations equal the operations the transaction loader accepts.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

// The song's LEAD track holds a locked note (the person locked it); the plan keeps a LEAD track.
const char* kPlan = R"MGL(MGL 1
COMPOSITION "Journey"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)MGL";

// No LEAD track: the locked LEAD note could not be kept.
const char* kPlanWithoutLead = R"MGL(MGL 1
COMPOSITION "No lead"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
HARMONY main { C | F | G | C }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)MGL";

// Declares a new lock: only the person may change locks.
const char* kPlanWithLock = R"MGL(MGL 1
COMPOSITION "Lock"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
HARMONY main { C | F | G | C; LOCK BAR 2 }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
)MGL";

Composition seed() {
    Composition c;
    c.title = "Authoring";
    Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = 1920 * 3 + i * 480;  // bar 4
        n.duration = 480;
        n.pitch = 72 + i;
        n.locked = i == 3;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;  // the studio side
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    fs::path root;
    int id = 1;
    std::vector<std::string> calls;  // tool names, in order
    std::vector<Json> callArgs;
    explicit Harness(bool grantCandidates = true) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        Composition s = seed();
        s.tracks.front().notes.back().locked = false;  // create first, then lock as the person
        (void)person->edit(s, "seed");
        (void)person->edit(seed(), "lock last note");
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_mcp_authoring_" + std::to_string(rd()));
        fs::create_directories(root);
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        o.workspace = sessions.get();
        if (grantCandidates) (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    ~Harness() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    Json call(const char* tool, Json arguments) {
        calls.emplace_back(tool);
        callArgs.push_back(arguments);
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
        return *server->handle(msg);
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }
std::size_t branchCount(ws::WorkspaceService& s) { return s.branches().value().size(); }

bool hasPathLikeArgument(const Json& args) {
    if (!args.isObject()) return false;
    for (const auto& [k, v] : args.asObject()) {
        for (const char* bad : {"path", "file", "dir", "folder", "destination"})
            if (k.find(bad) != std::string::npos) return true;
        if (v.isString()) {
            const std::string s = v.asString();
            if (s.find(":\\") != std::string::npos || s.rfind("/", 0) == 0 || s.find("\\\\") != std::string::npos) return true;
        }
    }
    return false;
}

std::vector<std::uint8_t> base64Decode(const std::string& in) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    std::vector<std::uint8_t> out;
    int buf = 0, bits = 0;
    for (char c : in) {
        const int v = val(c);
        if (v < 0) continue;
        buf = (buf << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>((buf >> bits) & 0xFF));
        }
    }
    return out;
}

Json compileArgs(const std::string& source, const std::string& token) {
    Json a = Json::object();
    a["source"] = Json(source);
    a["base_revision"] = Json(token);
    a["reason"] = Json("compile the hook plan");
    return a;
}

// Research EP-7 acceptance: MGL text -> approved, exported song in at most 4 MCP calls, no path arguments.
int checkJourney() {
    Harness h;
    const std::string mainBefore = h.person->token();
    const std::size_t branches = branchCount(*h.svc);

    // 1. read the song (revision token)
    auto rd = h.call("song.read", Json::object());
    CHECK(!isError(rd));
    const std::string token = sc(rd)["revision_token"].asString();

    // MG-5023: a text with a (made-up) access key becomes no candidate
    CHECK(isError(h.call("mgl.compile_candidate", compileArgs(std::string(kPlan) + "\n# sk-ant-fake0123456789\n", token))));
    CHECK(branchCount(*h.svc) == branches && h.person->token() == mainBefore);

    // 2. compile the MGL text into a candidate awaiting the person's approval
    auto cc = h.call("mgl.compile_candidate", compileArgs(kPlan, token));
    CHECK(!isError(cc));
    CHECK(sc(cc)["target"].asString() == "song");
    CHECK(sc(cc)["approval"].asString() == "pending");
    const std::string candRev = sc(cc)["candidate_revision"].asString();
    const std::string candHash = sc(cc)["candidate_hash"].asString();
    CHECK(branchCount(*h.svc) == branches + 1);       // one draft branch
    CHECK(h.person->token() == mainBefore);           // the song (main) is unchanged
    auto stored = h.svc->snapshotAt(candRev);
    CHECK(stored.ok() && stored->revision.author == "agent:assistant" && stored->branch.kind == ws::BranchKind::Draft);
    // the person's locked note is kept, unchanged
    bool lockedKept = false;
    for (const auto& t : stored->envelope.score.tracks)
        for (const auto& n : t.notes)
            if (n.locked && n.pitch == 75 && n.start == 1920 * 3 + 3 * 480) lockedKept = true;
    CHECK(lockedKept);

    // 3. export before approval: refused, nothing returned, nothing written
    Json ea = Json::object();
    ea["candidate_revision"] = Json(candRev);
    ea["candidate_hash"] = Json(candHash);
    auto early = h.call("song.export", ea);
    CHECK(isError(early) && text(early).find("mcp.song.not_approved") != std::string::npos);
    CHECK(!early["result"].contains("structuredContent") || !sc(early).contains("midi_base64"));
    CHECK(h.person->token() == mainBefore);
    CHECK(branchCount(*h.svc) == branches + 1);

    // TEST SIMULATION of the person's approval: in the product the person accepts the stored candidate in the studio
    // (StudioDocument::acceptStoredCandidate). Here the test calls the same service API as the person (user actor).
    // This is not an MCP call and not an agent action.
    auto rev = ws::RevisionId::parse(candRev).value();
    auto origin = ws::BranchId::parse(sc(cc)["origin_branch"].asString());
    CHECK(origin.ok());
    auto acc = ws::acceptStoredCandidate(*h.person, rev, candHash, token, "TEST: simulated person approval", origin.value());
    CHECK(acc.ok());
    CHECK(h.person->head().revision.author == "user");

    // 4. export after approval: MGL text and a Standard MIDI File in the result, nothing written to disk
    auto ex = h.call("song.export", ea);
    CHECK(!isError(ex));
    const Json& out = sc(ex);
    CHECK(!out["written_to_disk"].asBool(true));
    CHECK(out["approved_revision"].asString() == acc->revision.str());
    CHECK(out["mgl"].asString().find("THEME HOOK") != std::string::npos);
    CHECK(out["mgl_sha256"].asString() == sha256Hex(out["mgl"].asString()));
    const auto midi = base64Decode(out["midi_base64"].asString());
    CHECK(static_cast<std::int64_t>(midi.size()) == out["midi_bytes"].asInt());
    CHECK(out["midi_sha256"].asString() == sha256Hex(midi));
    CHECK(midi.size() > 14 && midi[0] == 'M' && midi[1] == 'T' && midi[2] == 'h' && midi[3] == 'd');
    auto parsed = midi::readSmf(midi);
    CHECK(parsed.ok());

    // The journey: at most 4 MCP calls, no path or file argument, no shell/file tool exists.
    CHECK(h.calls.size() <= 4 + 1);  // the journey's 4 calls, and the refused text with a key of MG-5023, which is no step of it
    for (const auto& a : h.callArgs) CHECK(!hasPathLikeArgument(a));
    for (const auto* t : h.server->registry().tools()) {
        CHECK(t->name.find("shell") == std::string::npos && t->name.find("file") == std::string::npos);
    }
    std::printf("journey calls:");
    for (const auto& c : h.calls) std::printf(" %s", c.c_str());
    std::printf(" (%zu calls)\n", h.calls.size());

    // Edge case (not part of the journey): the person keeps editing after approving; the approved candidate still exports
    // its approved content, unchanged.
    Composition later = h.person->score();
    later.tracks.front().notes.front().pitch -= 1;  // an unlocked note
    CHECK(h.person->edit(later, "person edit after approval").ok());
    auto again = h.call("song.export", ea);
    CHECK(!isError(again));
    CHECK(sc(again)["approved_revision"].asString() == acc->revision.str());
    CHECK(sc(again)["midi_sha256"].asString() == out["midi_sha256"].asString());
    return 0;
}

int checkSongRefusals() {
    Harness h;
    const std::string token = h.person->token();
    const std::size_t branches = branchCount(*h.svc);
    // locked material: the plan has no LEAD track, so the person's locked note could not be kept
    auto locked = h.call("mgl.compile_candidate", compileArgs(kPlanWithoutLead, token));
    CHECK(isError(locked) && text(locked).find("mcp.compile.locked") != std::string::npos);
    // plan-declared locks: only the person changes locks
    auto lockChange = h.call("mgl.compile_candidate", compileArgs(kPlanWithLock, token));
    if (isError(lockChange)) std::printf("lock-change refusal: %s\n", text(lockChange).c_str());
    CHECK(isError(lockChange) && text(lockChange).find("not_permitted") != std::string::npos);
    // invalid MGL
    auto bad = h.call("mgl.compile_candidate", compileArgs("MGL 1\nTRACK {", token));
    CHECK(isError(bad) && text(bad).find("mcp.compile.invalid") != std::string::npos);
    // target conflict: both, or neither
    Json both = compileArgs(kPlan, token);
    both["session_id"] = Json("s_0123456789abcdef0123456789abcdef");
    auto conflict = h.call("mgl.compile_candidate", both);
    CHECK(isError(conflict) && text(conflict).find("mcp.compile.target") != std::string::npos);
    Json neither = Json::object();
    neither["source"] = Json(kPlan);
    auto none = h.call("mgl.compile_candidate", neither);
    CHECK(isError(none) && text(none).find("mcp.compile.target") != std::string::npos);
    // path, file and identity arguments are refused by the closed schemas
    for (const char* extra : {"path", "file", "actor", "branch", "output"}) {
        Json a = compileArgs(kPlan, token);
        a[extra] = Json(std::string("C:\\x.mid"));
        CHECK(isError(h.call("mgl.compile_candidate", a)));
        Json e = Json::object();
        e["candidate_revision"] = Json("rev_0");
        e["candidate_hash"] = Json(std::string(64, 'a'));
        e[extra] = Json(std::string("C:\\x.mid"));
        CHECK(isError(h.call("song.export", e)));
    }
    CHECK(branchCount(*h.svc) == branches);
    CHECK(h.person->token() == token);

    // stale token: the song moved on since the read
    auto ok = h.call("mgl.compile_candidate", compileArgs(kPlan, token));
    CHECK(!isError(ok));
    Composition moved = h.person->score();
    moved.tracks.front().notes.front().pitch -= 1;  // an unlocked note
    CHECK(h.person->edit(moved, "person edit").ok());
    const std::size_t after = branchCount(*h.svc);
    auto stale = h.call("mgl.compile_candidate", compileArgs(kPlan, token));
    CHECK(isError(stale) && text(stale).find("stale") != std::string::npos);
    CHECK(branchCount(*h.svc) == after);

    // hash mismatch on export
    Json mm = Json::object();
    mm["candidate_revision"] = sc(ok)["candidate_revision"];
    mm["candidate_hash"] = Json(std::string(64, '0'));
    auto mismatch = h.call("song.export", mm);
    CHECK(isError(mismatch) && !text(mismatch).empty());

    // without the candidate grant the compile is denied and nothing is stored
    Harness g(false);
    const std::size_t gb = branchCount(*g.svc);
    auto denied = g.call("mgl.compile_candidate", compileArgs(kPlan, g.person->token()));
    CHECK(isError(denied) && text(denied).find("mcp.permission.denied") != std::string::npos);
    CHECK(branchCount(*g.svc) == gb);
    return 0;
}

int checkSessionTarget() {
    Harness h;
    auto os = h.call("workspace.open_session", Json::object());
    CHECK(!isError(os));
    const std::string sid = sc(os)["session_id"].asString();
    // no project: a session-only project with no file
    Json a = Json::object();
    a["session_id"] = Json(sid);
    a["source"] = Json(kPlan);
    a["seed"] = Json(7);
    auto c1 = h.call("mgl.compile_candidate", a);
    CHECK(!isError(c1));
    CHECK(sc(c1)["target"].asString() == "session" && sc(c1)["session_project"].asBool(false));
    CHECK(sc(c1)["notes"].asInt() > 0);
    auto c2 = h.call("mgl.compile_candidate", a);
    CHECK(!isError(c2));
    CHECK(sc(c1)["revision"].asString() == sc(c2)["revision"].asString());  // deterministic
    CHECK(sc(c1)["candidate_id"].asString() != sc(c2)["candidate_id"].asString());
    // the candidate works with the other session tools
    Json lc = Json::object();
    lc["session_id"] = Json(sid);
    auto list = h.call("candidate.list", lc);
    CHECK(!isError(list) && sc(list)["candidates"].size() == 2);
    Json sa = Json::object();
    sa["session_id"] = Json(sid);
    sa["project_id"] = sc(c1)["project_id"];
    sa["candidate_id"] = sc(c1)["candidate_id"];
    CHECK(!isError(h.call("score.summary", sa)));
    // nothing was written to the root
    CHECK(fs::is_empty(h.root));

    // an opened project with a locked chord (bar 2): text that changes it is refused, nothing stored
    {
        std::ofstream f(h.root / "song.mgl", std::ios::binary);
        f << "MGL 1\nCOMPOSITION \"Locked\"\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C; LOCK BAR 2 }\n"
             "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n";
    }
    auto lp = h.call("workspace.list_projects", lc);
    CHECK(!isError(lp) && sc(lp)["projects"].size() == 1);
    const Json pid = sc(lp)["projects"].asArray()[0]["project_id"];
    Json op = Json::object();
    op["session_id"] = Json(sid);
    op["project_id"] = pid;
    CHECK(!isError(h.call("workspace.open_project", op)));
    // MG-5023: a (made-up) key in a name of the plan makes no candidate in a session either; song.propose could bring it into the song
    for (const bool onProject : {false, true}) {
        Json keyed = Json::object();
        keyed["session_id"] = Json(sid);
        if (onProject) keyed["project_id"] = pid;
        std::string plan = kPlan;
        const auto name = plan.find("COMPOSITION \"");
        CHECK(name != std::string::npos);
        keyed["source"] = Json(plan.insert(name + 13, "sk-ant-fake0123456789 "));
        const auto refused = h.call("mgl.compile_candidate", keyed);
        CHECK(isError(refused) && refused.dump().find("ws.plan.key_text") != std::string::npos && refused.dump().find("fake0123456789") == std::string::npos);
    }
    CHECK(sc(h.call("candidate.list", lc))["candidates"].size() == 2);
    Json changed = Json::object();
    changed["session_id"] = Json(sid);
    changed["project_id"] = pid;
    changed["source"] = Json(std::string("MGL 1\nCOMPOSITION \"Locked\"\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | Dm | G | C }\n"
                                         "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n"));
    auto refused = h.call("mgl.compile_candidate", changed);
    CHECK(isError(refused) && text(refused).find("mcp.compile.locked") != std::string::npos);
    CHECK(sc(h.call("candidate.list", lc))["candidates"].size() == 2);
    // the same harmony keeps the lock: accepted over the project
    changed["source"] = Json(std::string("MGL 1\nCOMPOSITION \"Locked\"\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n"
                                         "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n"));
    auto kept = h.call("mgl.compile_candidate", changed);
    CHECK(!isError(kept));
    CHECK(!sc(kept)["session_project"].asBool(true));
    // project_id without session_id is a target error
    Json orphan = Json::object();
    orphan["project_id"] = pid;
    orphan["source"] = Json(kPlan);
    CHECK(isError(h.call("mgl.compile_candidate", orphan)));
    return 0;
}

int checkTransactionOpsDocumented() {
    const auto reg = mcp::builtinRegistry();
    const auto* cc = reg.find("candidate.create");
    const auto* ep = reg.find("edit.apply");
    const auto* pv = reg.find("edit.preview");
    CHECK(cc && ep && pv);
    const std::string docs[] = {cc->inputSchema["properties"]["transaction"]["description"].asString(),
                                ep->inputSchema["properties"]["patch"]["description"].asString(),
                                pv->inputSchema["properties"]["patch"]["description"].asString()};
    for (auto k : {mgl::TxOpKind::ReplaceMotif, mgl::TxOpKind::ReviseChord, mgl::TxOpKind::RegeneratePhrase, mgl::TxOpKind::AdjustTrack})
        for (const auto& d : docs) CHECK(d.find(mgl::txOpName(k)) != std::string::npos);
    for (const auto& d : docs)
        for (const char* field : {"theme", "motif", "rhythm", "harmony", "bar", "chords", "track", "seed", "velocity_offset", "transpose"})
            CHECK(d.find(field) != std::string::npos);
    // every documented operation loads with its documented fields; an undocumented name is refused
    const std::string base = R"({"mgl_patch":1,"base_revision":"r1-x","ops":[)";
    for (const char* op : {R"({"op":"replace_motif","theme":"HOOK","motif":["C4","E4"],"rhythm":["1/4","1/4"]})",
                           R"({"op":"revise_chord","harmony":"main","bar":2,"chords":["Dm"]})",
                           R"({"op":"regenerate_phrase","track":"LEAD","section":"A","seed":3})",
                           R"({"op":"adjust_track","track":"LEAD","velocity_offset":-10})"}) {
        auto tx = mgl::loadTransactionJson(base + op + "]}");
        if (!tx.ok()) std::fprintf(stderr, "op not accepted: %s (%s)\n", op, tx.diagnostics.empty() ? "" : tx.diagnostics.front().message.c_str());
        CHECK(tx.ok());
    }
    CHECK(!mgl::loadTransactionJson(base + R"({"op":"set_velocity","track":"LEAD"})" + "]}").ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(mcp_authoring_core_check) {
    int fails = 0;
    try {
        fails += checkJourney();
        fails += checkSongRefusals();
        fails += checkSessionTarget();
        fails += checkTransactionOpsDocumented();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_authoring_check: exception: %s\n", e.what());
        return 1;
    }
    if (fails) {
        std::fprintf(stderr, "mcp_authoring_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("mcp_authoring_check: OK\n");
    return 0;
}
