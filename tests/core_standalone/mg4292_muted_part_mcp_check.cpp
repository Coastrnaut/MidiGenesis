// MG-4292 (US3): the MCP export tools name each muted part in their reply (`muted_parts`); every other field is as
// before. Qt-free; links mg_mcp; in-process registry and server, temporary folders, no network or provider.
//   midi      export.midi of a song whose BASS (track 2) is muted: muted_parts is the MIDI line; sha256, base64 and bytes
//             equal the reply for the same song unmuted, which has no muted_parts field;
//   musicxml  export.musicxml: the score line; unmuted: no field;
//   song      song.export of an approved candidate whose locked LEAD is muted (approval SIMULATED through the workspace
//             service, as tests/core_standalone/mcp_authoring_check.cpp): muted_parts names LEAD; a candidate of the same
//             song unmuted has no field.
// Planted fault "silent": C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-mcp-silent.patch makes it fail.
// Prints "mg4292_muted_part_mcp_check: OK".
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <optional>
#include <random>
#include <string>

#include "mcp_workspace_fixture.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;
using mgtest::args;

const char* kTrio = R"(MGL 1
COMPOSITION "Trio study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | iv | V | i }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

std::string countText(std::size_t n) { return n == 1 ? "1 note" : std::to_string(n) + " notes"; }

// export.midi and export.musicxml over one opened project; BASS muted, then unmuted.
int exportTools() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    f.setExportAllowed(true);
    const auto o = f.open("trio.mgl");
    auto& proj = f.ws()->session(o.session)->open.at(o.project);
    std::size_t bassNotes = 0;
    CHECK(proj.project.score.tracks.size() == 3 && proj.project.score.tracks[1].name == "BASS");
    bassNotes = proj.project.score.tracks[1].notes.size();
    CHECK(bassNotes > 1);
    const Json on = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});

    proj.project.score.tracks[1].muted = true;
    const auto midi = f.call("export.midi", on);
    const auto xml = f.call("export.musicxml", on);
    proj.project.score.tracks[1].muted = false;
    const auto midiPlain = f.call("export.midi", on);
    const auto xmlPlain = f.call("export.musicxml", on);
    CHECK(!midi.isError && !xml.isError && !midiPlain.isError && !xmlPlain.isError);

    const std::string midiLine = "track 2 'BASS' is muted in the song but is in the MIDI files with its " + countText(bassNotes) + ", so it plays there";
    const std::string xmlLine = "track 2 'BASS' is muted in the song but is in the score with its " + countText(bassNotes) + ", so it plays there";
    CHECK(midi.structured["muted_parts"].isArray() && midi.structured["muted_parts"].size() == 1);
    CHECK(midi.structured["muted_parts"].asArray()[0].asString() == midiLine);
    CHECK(xml.structured["muted_parts"].isArray() && xml.structured["muted_parts"].size() == 1);
    CHECK(xml.structured["muted_parts"].asArray()[0].asString() == xmlLine);
    CHECK(!midiPlain.structured.contains("muted_parts") && !xmlPlain.structured.contains("muted_parts"));
    // Every other field is as before: the file content, its digest and size.
    for (const char* k : {"sha256", "base64", "bytes", "tracks", "notes"}) CHECK(midi.structured[k].dump() == midiPlain.structured[k].dump());
    CHECK(midi.structured["files"].dump() == midiPlain.structured["files"].dump());
    // MG-1529 FR-004: export.musicxml tells the mistakes of the written score. One bar of 64/1 is 256 quarter notes, so with a
    // note in bar 391 the score is longer than what can be read back, and the reply says that it was not checked.
    CHECK(!xmlPlain.structured.contains("notation"));
    Composition longSong = proj.project.score;
    longSong.timeMap = TimeMap();
    longSong.timeMap.setMeter(0, 64, 1);
    longSong.sections.clear();
    longSong.keyChanges.clear();
    longSong.chords.clear();
    longSong.tracks.erase(longSong.tracks.begin(), longSong.tracks.begin() + 2);
    CHECK(!longSong.tracks[0].notes.empty());
    longSong.tracks[0].notes.resize(1);
    longSong.tracks[0].notes[0].start = longSong.timeMap.barToTick(390);
    longSong.tracks[0].controls.clear();
    proj.project.score = longSong;
    const auto unread = f.call("export.musicxml", on);
    if (unread.isError) std::fprintf(stderr, "export.musicxml: %s\n", unread.structured.dump().c_str());
    CHECK(!unread.isError && unread.structured["notation"].isArray() && unread.structured["notation"].size() == 1);
    CHECK(unread.structured["notation"].asArray()[0].asString().find("could not be read back") != std::string::npos);
    // A mistake in the notation itself: an E flat held from E flat major into E major keeps its name, where E major has a D# (MG-5349).
    longSong.timeMap = TimeMap();
    longSong.tracks[0].name = "Horn";
    longSong.tracks[0].notes[0].start = 0;
    longSong.tracks[0].notes[0].duration = 3840;
    longSong.tracks[0].notes[0].pitch = 63;
    longSong.key = {3, "major"};
    for (const bool changes : {true, false}) {
        longSong.keyChanges.clear();
        if (changes) longSong.keyChanges.push_back({1, {4, "major"}});
        proj.project.score = longSong;
        const auto r = f.call("export.musicxml", on);
        if (r.isError) std::fprintf(stderr, "export.musicxml: %s\n", r.structured.dump().c_str());
        CHECK(!r.isError && r.structured.contains("notation") == changes);
        if (changes) CHECK(r.structured["notation"].size() == 1 && r.structured["notation"].asArray()[0].asString() == "bar 2, part 1 \"Horn\": 1 note written as Eb instead of D#");
    }
    std::printf("mg4292_muted_part_mcp_check: export.midi and export.musicxml name the muted part; the file is unchanged\n");
    return 0;
}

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

// The song's LEAD: 4 notes in bar 4; the person locks the whole track (and mutes it when `muted`).
Composition seed(bool locked, bool muted) {
    Composition c;
    c.title = "Authoring";
    Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    t.locked = locked;
    t.muted = muted;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = 1920 * 3 + i * 480;
        n.duration = 480;
        n.pitch = 72 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    fs::path root;
    int id = 1;
    explicit Harness(bool muted) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        (void)person->edit(seed(false, false), "seed");
        (void)person->edit(seed(true, muted), "lock (and mute) the lead");
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg4292_mcp_" + std::to_string(rd()));
        fs::create_directories(root);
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
    ~Harness() {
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
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }

// song.read -> mgl.compile_candidate -> the person's approval (SIMULATED) -> song.export; returns the export reply.
std::optional<Json> exportApproved(Harness& h) {
    auto rd = h.call("song.read", Json::object());
    if (isError(rd)) return std::nullopt;
    const std::string token = sc(rd)["revision_token"].asString();
    Json ca = Json::object();
    ca["source"] = Json(kPlan);
    ca["base_revision"] = Json(token);
    ca["reason"] = Json("compile the hook plan");
    auto cc = h.call("mgl.compile_candidate", ca);
    if (isError(cc)) {
        std::fprintf(stderr, "compile_candidate: %s\n", cc.dump().substr(0, 600).c_str());
        return std::nullopt;
    }
    const std::string candRev = sc(cc)["candidate_revision"].asString();
    const std::string candHash = sc(cc)["candidate_hash"].asString();
    // TEST SIMULATION of the person's approval through the same service API as the studio (user actor); not an MCP call.
    auto rev = ws::RevisionId::parse(candRev).value();
    auto origin = ws::BranchId::parse(sc(cc)["origin_branch"].asString());
    if (!origin.ok()) return std::nullopt;
    auto acc = ws::acceptStoredCandidate(*h.person, rev, candHash, token, "TEST: simulated person approval", origin.value());
    if (!acc.ok()) {
        std::fprintf(stderr, "approval: %s\n", acc.error().message.c_str());
        return std::nullopt;
    }
    Json ea = Json::object();
    ea["candidate_revision"] = Json(candRev);
    ea["candidate_hash"] = Json(candHash);
    auto ex = h.call("song.export", ea);
    if (isError(ex)) {
        std::fprintf(stderr, "song.export: %s\n", ex.dump().substr(0, 600).c_str());
        return std::nullopt;
    }
    return sc(ex);
}

int songExport() {
    Harness muted(true), plain(false);
    const auto m = exportApproved(muted);
    const auto p = exportApproved(plain);
    CHECK(m && p);
    CHECK((*m)["muted_parts"].isArray() && (*m)["muted_parts"].size() == 1);
    CHECK((*m)["muted_parts"].asArray()[0].asString() == "track 1 'LEAD' is muted in the song but is in the MIDI files with its 4 notes, so it plays there");
    CHECK(!p->contains("muted_parts"));
    CHECK((*m)["midi_bytes"].asInt() > 0 && !(*m)["written_to_disk"].asBool(true));
    std::printf("mg4292_muted_part_mcp_check: song.export names the muted part\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg4292_muted_part_mcp_check) {
    if (exportTools() != 0) return 1;
    if (songExport() != 0) return 1;
    std::printf("mg4292_muted_part_mcp_check: OK\n");
    return 0;
}
