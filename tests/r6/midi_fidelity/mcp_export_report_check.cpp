// MG-830 (R6-254) unit.r6_mcp_export_report (RP-178 F3-04): the MCP export tools export.midi and song.export return the
// export report of the Standard MIDI File they return, as the result field `export_report` {lines, rewrites,
// key_approximations}; the lines equal the core report lines every CLI path prints (exporter::midiExportReportJson of the
// same score, SMF export version 3). Cases: the overlap fixture plan (tests/fixtures/r6/midi_fidelity/overlap_lydian.mgl,
// seed 1: one same-pitch rewrite, one approximated key), the hand-made RP-178 overlap score (key 60 at 0-480 and 240-720,
// D dorian) and a clean C major score (empty lines, zero counts). export.midi reads MGL projects of the session root
// (the overlap fixture plan and tests/fixtures/r6/midi_fidelity/clean_major.mgl); song.export takes all three scores.
// Every result conforms to the tool's declared output
// schema, which declares `export_report` as required. Drives the real McpServer over an in-memory song workspace and a
// temporary session root; Qt-free (mg_mcp + mg_core), offline. Written before the implementation.
// Usage: r6_mcp_export_report_check <tests/fixtures>
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace {
using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

Composition emptySong() {
    Composition c;
    c.title = "Start";
    return c;
}

// The hand-made RP-178 overlap score: one track, key 60 at 0-480 and 240-720, D dorian.
Composition rp178Overlap() {
    Composition c;
    c.title = "RP-178 overlap";
    c.key = {2, "dorian"};
    Track t;
    t.id = c.allocateId();
    t.name = "piano";
    t.role = TrackRole::Piano;
    for (Tick s : {Tick(0), Tick(240)}) {
        Note n;
        n.id = c.allocateId();
        n.start = s;
        n.duration = 480;
        n.pitch = 60;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Composition cleanMajor() {
    Composition c;
    c.title = "Clean";
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + 2 * i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::optional<Composition> compileFixture(const fs::path& plan) {
    std::ifstream in(plan, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    auto p = mgl::parseText(ss.str());
    if (!p.document) return std::nullopt;
    auto r = mgl::compile(*p.document, mgl::CompileOptions{});
    if (!r.ok()) return std::nullopt;
    return *r.composition;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    fs::path root;
    int id = 1;
    explicit Harness(const std::vector<std::pair<std::string, fs::path>>& projects) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        (void)person->edit(emptySong(), "seed");
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_r6_mcp_export_report_" + std::to_string(rd()) + std::to_string(rd()));
        fs::create_directories(root);
        for (const auto& [name, src] : projects) fs::copy_file(src, root / name);
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        (void)o.permissions.grantFromLaunch("export.render");
        server.emplace(std::move(r), std::move(o));
    }
    ~Harness() {
        server.reset();
        sessions.reset();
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
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }

Json expected(const Composition& c) {
    midi::SmfExportReport rep;
    (void)midi::compositionToSmf(c, midi::SmfExportVersion::V3, &rep);
    return exporter::midiExportReportJson(rep);
}

bool conforms(Harness& h, const char* tool, const Json& out) {
    const auto* spec = h.server->registry().find(tool);
    if (!spec) return false;
    const Json& req = spec->outputSchema["required"];
    bool declared = false;
    if (req.isArray())
        for (const auto& x : req.asArray()) declared |= x.asString() == "export_report";
    return declared && mcp::validate(spec->outputSchema, out).empty();
}

void checkReport(const Json& got, const Composition& c, std::size_t rewrites, std::size_t approx, const std::string& what) {
    const Json want = expected(c);
    check(got.isObject(), what + ": export_report present");
    if (!got.isObject()) return;
    check(got == want, what + ": export_report equals the core report lines (got " + got.dump() + ", want " + want.dump() + ")");
    check(got["rewrites"].asInt(-1) == static_cast<std::int64_t>(rewrites), what + ": rewrites " + std::to_string(rewrites));
    check(got["key_approximations"].asInt(-1) == static_cast<std::int64_t>(approx), what + ": key_approximations " + std::to_string(approx));
    std::printf("%s:", what.c_str());
    for (const auto& l : got["lines"].asArray()) std::printf("\n  %s", l.asString().c_str());
    std::printf("\n");
}

// export.midi of one project of the session root.
void exportMidiCase(Harness& h, const std::string& name, std::size_t rewrites, std::size_t approx) {
    auto sess = h.call("workspace.open_session", Json::object());
    check(!isError(sess), "open_session");
    Json a = Json::object();
    a["session_id"] = sc(sess)["session_id"];
    auto listed = h.call("workspace.list_projects", a);
    for (const auto& p : sc(listed)["projects"].asArray())
        if (p["name"].asString() == name) a["project_id"] = p["project_id"];
    check(a.contains("project_id"), "project listed: " + name);
    if (!a.contains("project_id")) return;
    auto op = h.call("workspace.open_project", a);
    check(!isError(op), "open_project " + name + ": " + (isError(op) ? text(op) : ""));
    auto ex = h.call("export.midi", a);
    check(!isError(ex), "export.midi " + name + ": " + (isError(ex) ? text(ex) : ""));
    if (isError(ex)) return;
    check(conforms(h, "export.midi", sc(ex)), "export.midi output conforms to its schema with export_report required");
    // the score the tool exported is the MGL plan of the session root compiled with default options
    auto compiled = compileFixture(h.root / name);
    check(compiled.has_value(), "compile " + name);
    if (compiled) checkReport(sc(ex)["export_report"], *compiled, rewrites, approx, "export.midi " + name);
}

// song.propose of the score as a candidate, the person's approval (TEST SIMULATION through the service API, as in
// mcp_authoring_check), then song.export.
void songExportCase(Harness& h, const Composition& c, std::size_t rewrites, std::size_t approx, const std::string& what) {
    auto rd = h.call("song.read", Json::object());
    check(!isError(rd), "song.read");
    const std::string token = sc(rd)["revision_token"].asString();
    Json pa = Json::object();
    pa["base_revision"] = Json(token);
    pa["score"] = Json(toJson(c).dump());
    pa["reason"] = Json("MG-830 export report case");
    auto pr = h.call("song.propose", pa);
    check(!isError(pr), what + ": song.propose " + (isError(pr) ? text(pr) : ""));
    if (isError(pr)) return;
    const std::string rev = sc(pr)["candidate_revision"].asString(), hash = sc(pr)["candidate_hash"].asString();
    auto origin = ws::BranchId::parse(sc(pr)["origin_branch"].asString());
    check(origin.ok(), "origin branch");
    if (!origin.ok()) return;
    auto acc = ws::acceptStoredCandidate(*h.person, ws::RevisionId::parse(rev).value(), hash, token, "TEST: simulated person approval", origin.value());
    check(acc.ok(), what + ": approval");
    if (!acc.ok()) return;
    Json ea = Json::object();
    ea["candidate_revision"] = Json(rev);
    ea["candidate_hash"] = Json(hash);
    auto ex = h.call("song.export", ea);
    check(!isError(ex), what + ": song.export " + (isError(ex) ? text(ex) : ""));
    if (isError(ex)) return;
    check(conforms(h, "song.export", sc(ex)), "song.export output conforms to its schema with export_report required");
    auto stored = h.svc->snapshotAt(rev);
    check(stored.ok(), "stored candidate");
    if (stored.ok()) checkReport(sc(ex)["export_report"], stored->envelope.score, rewrites, approx, "song.export " + what);
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mcp_export_report_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_mcp_export_report_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path dir = fs::path(argv[1]) / "r6" / "midi_fidelity";
    auto fixture = compileFixture(dir / "overlap_lydian.mgl");
    check(fixture.has_value(), "compile overlap_lydian.mgl");
    if (!fixture) return 1;
    {
        Harness h({{"overlap.mgl", dir / "overlap_lydian.mgl"}, {"clean.mgl", dir / "clean_major.mgl"}});
        exportMidiCase(h, "overlap.mgl", 1, 1);
        exportMidiCase(h, "clean.mgl", 0, 0);
        songExportCase(h, *fixture, 1, 1, "overlap fixture");
    }
    {
        Harness h({});
        songExportCase(h, rp178Overlap(), 1, 1, "rp178 overlap");
    }
    {
        Harness h({});
        songExportCase(h, cleanMajor(), 0, 0, "clean");
    }
    if (failures) {
        std::printf("r6_mcp_export_report_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mcp_export_report_check: OK\n");
    return 0;
}
