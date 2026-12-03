// MG-185 MCP workspace sessions: allowed roots fixed at launch (absolute, existing, not UNC, not a whole drive); projects
// reachable only as opaque per-session ids with root-relative names (no absolute path in any tool result, no path accepted
// by any tool argument); open projects carry the MGL revision; candidates are temporary in-memory results of MGL
// transactions (locks and base revisions enforced) and never touch the project file; one session can neither read nor
// change another session's projects or candidates.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <fstream>
#include <regex>
#include <string>
#include <vector>

#include "../support/mcp_test_support.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"

using namespace mg;
namespace mcp = mg::mcp;
namespace fs = std::filesystem;

namespace {

const char* kPlanA = R"({"mgl_version":1,"title":"Study A","tempos":[{"bpm":120}],"key":{"tonic":"C","mode":"major"},
 "meters":[{"numerator":4,"denominator":4}],"sections":[{"name":"A","bars":4}],
 "harmonies":[{"name":"h","bars":[["C"],["F"],["G"],["C"]]}],
 "tracks":[{"name":"BASS","engine":"bass_octave","follow":{"kind":"harmony","target":"h"},"register":{"low":"C2","high":"C3"}}]})";

void writeFile(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

struct Fixture {
    QTemporaryDir tmp;
    fs::path rootA, rootB, outside;
    Fixture() {
        const fs::path base = fs::path(tmp.path().toStdWString());
        rootA = base / "SongsA";
        rootB = base / "SongsB";
        outside = base / "Private";
        writeFile(rootA / "a.mgl", kPlanA);
        writeFile(rootA / "sub" / "b.mgl", kPlanA);
        writeFile(rootA / "notes.txt", "not a project");
        writeFile(rootA / "broken.mgl", "this is { not mgl");
        writeFile(rootA / "d1" / "d2" / "d3" / "d4" / "d5" / "deep.mgl", kPlanA);
        writeFile(rootB / "c.mgl", kPlanA);
        writeFile(outside / "secret.mgl", kPlanA);
    }
    std::unique_ptr<mcp::WorkspaceSessions> sessions(bool both = false) {
        mcp::WorkspaceConfig c;
        c.roots.push_back(rootA);
        if (both) c.roots.push_back(rootB);
        auto w = mcp::WorkspaceSessions::create(c);
        if (!w.ok()) throw std::runtime_error(w.error().message);
        return std::move(w).take();
    }
};

Json call(const mcp::ToolRegistry& reg, mcp::WorkspaceSessions* ws, const std::string& tool, const Json& args, std::vector<std::string>* texts = nullptr) {
    mcp::ToolContext ctx;
    ctx.workspace = ws;
    auto o = reg.call(tool, args, ctx);
    if (!o) throw std::runtime_error("unknown tool " + tool);
    if (texts) texts->push_back(o->text + o->structured.dump());
    Json r = o->structured;
    if (o->isError) {
        Json e = Json::object();
        e["isError"] = Json(true);
        e["text"] = Json(o->text);
        return e;
    }
    return r;
}

Json obj(std::initializer_list<std::pair<const char*, std::string>> kv) {
    Json j = Json::object();
    for (const auto& [k, v] : kv) j[k] = Json(v);
    return j;
}

bool isError(const Json& r) { return r["isError"].asBool(false); }

}  // namespace

class TestMcpWorkspace : public QObject {
    Q_OBJECT
private slots:
    void rootsValidated();
    void opaqueIdsAndRelativeNames();
    void noAbsolutePathAccess();
    void revisionsAndCandidates();
    void locksAndStaleRevisionsRefused();
    void crossSessionIsolation();
    void limitsAndClose();
    void serverExposesWorkspaceTools();
    void edgeCasesAndListingCap();
};

void TestMcpWorkspace::rootsValidated() {
    Fixture f;
    auto bad = [](std::vector<fs::path> roots) {
        mcp::WorkspaceConfig c;
        c.roots = std::move(roots);
        auto w = mcp::WorkspaceSessions::create(c);
        return !w.ok() && w.error().code == "mcp.workspace.bad_root";
    };
    QVERIFY(bad({fs::path("relative/dir")}));
    QVERIFY(bad({f.rootA / "missing"}));
    QVERIFY(bad({f.rootA / "a.mgl"}));
    QVERIFY(bad({fs::path(L"\\\\server\\share\\music")}));
    QVERIFY(bad({f.rootA.root_path()}));
    mcp::WorkspaceConfig dup;
    dup.roots = {f.rootA, f.rootA / "sub" / "..", f.rootB};
    auto w = mcp::WorkspaceSessions::create(dup);
    QVERIFY(w.ok());
    QCOMPARE(w.value()->roots().size(), std::size_t{2});
    QVERIFY(w.value()->insideRoots(f.rootA / "a.mgl"));
    QVERIFY(!w.value()->insideRoots(f.outside / "secret.mgl"));
    QVERIFY(!w.value()->insideRoots(f.rootA / ".." / "Private" / "secret.mgl"));
}

void TestMcpWorkspace::opaqueIdsAndRelativeNames() {
    Fixture f;
    auto ws = f.sessions(true);
    const auto reg = mcp::builtinRegistry();
    Json s = call(reg, ws.get(), "workspace.open_session", Json::object());
    const std::string sid = s["session_id"].asString();
    QVERIFY(std::regex_match(sid, std::regex("^s_[0-9a-f]{32}$")));
    QCOMPARE(s["roots"].size(), std::size_t{2});
    QCOMPARE(QString::fromStdString(s["roots"].asArray()[0]["name"].asString()), QString("SongsA"));
    Json l = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", sid}}));
    std::vector<std::string> names;
    for (const auto& p : l["projects"].asArray()) {
        QVERIFY(std::regex_match(p["project_id"].asString(), std::regex("^p_[0-9a-f]{32}$")));
        names.push_back(p["root_id"].asString() + ":" + p["name"].asString());
    }
    // *.mgl only, root-relative, '/' separated; deeper than 4 levels and files outside the roots are not listed.
    QCOMPARE(names, (std::vector<std::string>{"r1:a.mgl", "r1:broken.mgl", "r1:sub/b.mgl", "r2:c.mgl"}));
    // Listing again keeps the same ids within the session.
    Json l2 = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", sid}}));
    QVERIFY(l2 == l);
}

void TestMcpWorkspace::noAbsolutePathAccess() {
    Fixture f;
    auto ws = f.sessions();
    const auto reg = mcp::builtinRegistry();
    std::vector<std::string> texts;
    const std::string sid = call(reg, ws.get(), "workspace.open_session", Json::object(), &texts)["session_id"].asString();
    Json l = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", sid}}), &texts);
    for (const auto& p : l["projects"].asArray())
        call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", p["project_id"].asString()}}), &texts);
    const std::string secret = (f.outside / "secret.mgl").string();
    for (const std::string& attempt : {secret, std::string("..\\Private\\secret.mgl"), std::string("../Private/secret.mgl"),
                                       std::string("C:\\Windows\\win.ini"), std::string("\\\\server\\share\\x.mgl"),
                                       std::string("file:///C:/x.mgl"), std::string("a.mgl"), std::string("sub/b.mgl"),
                                       std::string("p_../../../../secret.mgl"), std::string("p_0123456789abcdef0123456789abcdeg")}) {
        Json r = call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", attempt}}), &texts);
        QVERIFY2(isError(r), attempt.c_str());
        QVERIFY(r["text"].asString().find("/project_id") != std::string::npos);
    }
    // A well-formed but never-listed id is unknown, even though the file exists under a root.
    Json r = call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", "p_0123456789abcdef0123456789abcdef"}}), &texts);
    QVERIFY(isError(r));
    // No tool output ever contains an absolute path of the machine.
    const std::string rootStr = f.rootA.string(), base = fs::path(f.tmp.path().toStdWString()).string();
    for (const auto& t : texts) {
        QVERIFY2(t.find(rootStr) == std::string::npos, t.c_str());
        QVERIFY2(t.find(base) == std::string::npos, t.c_str());
        QVERIFY(t.find(":\\\\") == std::string::npos);
    }
    // No tool accepts a path-like argument name.
    for (const auto* t : reg.tools())
        for (const auto& [prop, sub] : t->inputSchema["properties"].asObject()) {
            (void)sub;
            QVERIFY2(!mcp::containsForbiddenToken(prop), prop.c_str());
        }
}

void TestMcpWorkspace::revisionsAndCandidates() {
    Fixture f;
    auto ws = f.sessions();
    const auto reg = mcp::builtinRegistry();
    const std::string before = mgtest::readText((f.rootA / "a.mgl").string());
    const std::string sid = call(reg, ws.get(), "workspace.open_session", Json::object())["session_id"].asString();
    Json l = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", sid}}));
    const std::string pid = l["projects"].asArray()[0]["project_id"].asString();
    Json op = call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", pid}}));
    QVERIFY2(!isError(op), op.dump().c_str());
    const std::string rev = op["revision"].asString();
    QVERIFY(std::regex_match(rev, std::regex("^r1-[0-9a-f]{64}$")));
    QCOMPARE(QString::fromStdString(rev), QString::fromStdString(mgl::revisionOf(ws->session(sid)->open.at(pid).project)));
    QCOMPARE(QString::fromStdString(op["title"].asString()), QString("Study A"));
    QVERIFY(op["notes"].asInt() > 0);
    // Broken projects are refused with a typed error, not a crash.
    const std::string brokenId = l["projects"].asArray()[1]["project_id"].asString();
    QVERIFY(isError(call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", brokenId}}))));

    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":2}]})";
    Json c = call(reg, ws.get(), "candidate.create", obj({{"session_id", sid}, {"project_id", pid}, {"transaction", tx}}));
    QVERIFY2(!isError(c), c.dump().c_str());
    QVERIFY(std::regex_match(c["candidate_id"].asString(), std::regex("^c_[0-9a-f]{32}$")));
    QCOMPARE(QString::fromStdString(c["base_revision"].asString()), QString::fromStdString(rev));
    QVERIFY(c["revision"].asString() != rev);
    QVERIFY(c["notes_modified"].asInt() > 0);
    // The open project and the file are unchanged; the candidate is listed.
    QCOMPARE(QString::fromStdString(call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", pid}}))["revision"].asString()), QString::fromStdString(rev));
    QCOMPARE(mgtest::readText((f.rootA / "a.mgl").string()), before);
    Json cl = call(reg, ws.get(), "candidate.list", obj({{"session_id", sid}}));
    QCOMPARE(cl["candidates"].size(), std::size_t{1});
    // Chained candidate from a candidate (base revision = candidate revision).
    const std::string tx2 = R"({"mgl_patch":1,"base_revision":")" + c["revision"].asString() + R"(","ops":[{"op":"adjust_track","track":"BASS","mute":true}]})";
    Json c2 = call(reg, ws.get(), "candidate.create", obj({{"session_id", sid}, {"project_id", pid}, {"transaction", tx2}, {"from_candidate_id", c["candidate_id"].asString()}}));
    QVERIFY2(!isError(c2), c2.dump().c_str());
    QVERIFY(!isError(call(reg, ws.get(), "candidate.discard", obj({{"session_id", sid}, {"candidate_id", c["candidate_id"].asString()}}))));
    QCOMPARE(call(reg, ws.get(), "candidate.list", obj({{"session_id", sid}}))["candidates"].size(), std::size_t{1});
    QVERIFY(fs::exists(f.rootA / "a.mgl"));
    std::size_t files = 0;
    for (auto it = fs::recursive_directory_iterator(f.tmp.path().toStdWString()); it != fs::recursive_directory_iterator(); ++it) files += it->is_regular_file();
    QCOMPARE(files, std::size_t{7});  // nothing written to disk
}

void TestMcpWorkspace::locksAndStaleRevisionsRefused() {
    Fixture f;
    auto ws = f.sessions();
    const auto reg = mcp::builtinRegistry();
    const std::string sid = call(reg, ws.get(), "workspace.open_session", Json::object())["session_id"].asString();
    const std::string pid = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", sid}}))["projects"].asArray()[0]["project_id"].asString();
    const std::string rev = call(reg, ws.get(), "workspace.open_project", obj({{"session_id", sid}, {"project_id", pid}}))["revision"].asString();
    auto txFor = [&](const std::string& r, const std::string& op) { return R"({"mgl_patch":1,"base_revision":")" + r + R"(","ops":[)" + op + "]}"; };
    // Lock the BASS track in the session's open project (as the studio does when the user locks a track); the transaction
    // API must refuse any change to it through candidate.create.
    auto& open = ws->session(sid)->open.at(pid).project;
    open.score.tracks[0].locked = true;
    const std::string lockedRev = mgl::revisionOf(open);
    Json locked = call(reg, ws.get(), "candidate.create", obj({{"session_id", sid}, {"project_id", pid}, {"transaction", txFor(lockedRev, R"({"op":"adjust_track","track":"BASS","transpose":5})")}}));
    QVERIFY(isError(locked));
    QVERIFY2(locked["text"].asString().find("mgl.tx.locked_track") != std::string::npos, locked["text"].asString().c_str());
    Json unlocked = call(reg, ws.get(), "candidate.create", obj({{"session_id", sid}, {"project_id", pid}, {"transaction", txFor(lockedRev, R"({"op":"revise_chord","harmony":"h","bar":2,"chords":["Dm"]})")}}));
    QVERIFY2(!isError(unlocked), unlocked.dump().c_str());
    QVERIFY(ws->session(sid)->open.at(pid).project.score.tracks[0].locked);  // the open project itself is untouched
    (void)rev;
    const std::string stale = "r1-" + std::string(64, '0');
    Json st = call(reg, ws.get(), "candidate.create", obj({{"session_id", sid}, {"project_id", pid}, {"transaction", txFor(stale, R"({"op":"adjust_track","track":"BASS","mute":true})")}}));
    QVERIFY(isError(st));
    QVERIFY(st["text"].asString().find("stale") != std::string::npos);
    QVERIFY(isError(call(reg, ws.get(), "candidate.create", obj({{"session_id", sid}, {"project_id", pid}, {"transaction", "{not json"}}))));
    QCOMPARE(ws->session(sid)->candidates.size(), std::size_t{1});
}

void TestMcpWorkspace::crossSessionIsolation() {
    Fixture f;
    auto ws = f.sessions();
    const auto reg = mcp::builtinRegistry();
    const std::string a = call(reg, ws.get(), "workspace.open_session", Json::object())["session_id"].asString();
    const std::string b = call(reg, ws.get(), "workspace.open_session", Json::object())["session_id"].asString();
    QVERIFY(a != b);
    const std::string pa = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", a}}))["projects"].asArray()[0]["project_id"].asString();
    const std::string pb = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", b}}))["projects"].asArray()[0]["project_id"].asString();
    QVERIFY(pa != pb);  // same file, different per-session ids
    const std::string rev = call(reg, ws.get(), "workspace.open_project", obj({{"session_id", a}, {"project_id", pa}}))["revision"].asString();
    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":-3}]})";
    const std::string ca = call(reg, ws.get(), "candidate.create", obj({{"session_id", a}, {"project_id", pa}, {"transaction", tx}}))["candidate_id"].asString();
    QVERIFY(!ca.empty());
    // Session B cannot open, change or discard anything of session A.
    QVERIFY(isError(call(reg, ws.get(), "workspace.open_project", obj({{"session_id", b}, {"project_id", pa}}))));
    QVERIFY(isError(call(reg, ws.get(), "candidate.create", obj({{"session_id", b}, {"project_id", pa}, {"transaction", tx}}))));
    QVERIFY(isError(call(reg, ws.get(), "candidate.discard", obj({{"session_id", b}, {"candidate_id", ca}}))));
    QVERIFY(isError(call(reg, ws.get(), "candidate.create", obj({{"session_id", b}, {"project_id", pb}, {"transaction", tx}, {"from_candidate_id", ca}}))));
    QCOMPARE(call(reg, ws.get(), "candidate.list", obj({{"session_id", b}}))["candidates"].size(), std::size_t{0});
    QCOMPARE(call(reg, ws.get(), "candidate.list", obj({{"session_id", a}}))["candidates"].size(), std::size_t{1});
    // B's own open project is unaffected by A's candidate; closing A leaves B intact; A's ids die with A.
    QCOMPARE(QString::fromStdString(call(reg, ws.get(), "workspace.open_project", obj({{"session_id", b}, {"project_id", pb}}))["revision"].asString()), QString::fromStdString(rev));
    Json closed = call(reg, ws.get(), "workspace.close_session", obj({{"session_id", a}}));
    QCOMPARE(closed["discarded_candidates"].asInt(), std::int64_t{1});
    QVERIFY(isError(call(reg, ws.get(), "candidate.list", obj({{"session_id", a}}))));
    QVERIFY(!isError(call(reg, ws.get(), "candidate.list", obj({{"session_id", b}}))));
    QVERIFY(isError(call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", "s_0123456789abcdef0123456789abcdef"}}))));
}

void TestMcpWorkspace::limitsAndClose() {
    Fixture f;
    mcp::WorkspaceConfig c;
    c.roots = {f.rootA};
    c.limits.maxSessions = 2;
    c.limits.maxCandidates = 1;
    auto ws = std::move(mcp::WorkspaceSessions::create(c)).take();
    const auto reg = mcp::builtinRegistry();
    const std::string s1 = call(reg, ws.get(), "workspace.open_session", Json::object())["session_id"].asString();
    call(reg, ws.get(), "workspace.open_session", Json::object());
    QVERIFY(isError(call(reg, ws.get(), "workspace.open_session", Json::object())));
    const std::string pid = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", s1}}))["projects"].asArray()[0]["project_id"].asString();
    const std::string rev = call(reg, ws.get(), "workspace.open_project", obj({{"session_id", s1}, {"project_id", pid}}))["revision"].asString();
    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + rev + R"(","ops":[{"op":"adjust_track","track":"BASS","mute":true}]})";
    QVERIFY(!isError(call(reg, ws.get(), "candidate.create", obj({{"session_id", s1}, {"project_id", pid}, {"transaction", tx}}))));
    QVERIFY(isError(call(reg, ws.get(), "candidate.create", obj({{"session_id", s1}, {"project_id", pid}, {"transaction", tx}}))));
    QVERIFY(!isError(call(reg, ws.get(), "workspace.close_session", obj({{"session_id", s1}}))));
    QVERIFY(!isError(call(reg, ws.get(), "workspace.open_session", Json::object())));
    QVERIFY(isError(call(reg, nullptr, "workspace.open_session", Json::object())));
}

void TestMcpWorkspace::serverExposesWorkspaceTools() {
    Fixture f;
    auto ws = f.sessions();
    mcp::ServerOptions o;
    o.workspace = ws.get();
    mcp::McpServer s(mcp::builtinRegistry(), o);
    const std::string meta = R"("_meta":{"io.modelcontextprotocol/protocolVersion":"2026-07-28","io.modelcontextprotocol/clientCapabilities":{}})";
    auto r = s.handleLine(R"({"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"workspace.open_session","arguments":{},)" + meta + "}}");
    QVERIFY(r);
    auto j = Json::parse(*r).value();
    QVERIFY2(!j["result"]["isError"].asBool(true), r->c_str());
    QVERIFY(std::regex_match(j["result"]["structuredContent"]["session_id"].asString(), std::regex("^s_[0-9a-f]{32}$")));
    QCOMPARE(ws->sessionCount(), std::size_t{1});
}

void TestMcpWorkspace::edgeCasesAndListingCap() {
    Fixture f;
    writeFile(f.rootA / "big.mgl", std::string(1024 * 1024 + 16, ' '));
    mcp::WorkspaceConfig c;
    c.roots = {f.rootA};
    c.limits.maxListedProjects = 2;
    auto ws = std::move(mcp::WorkspaceSessions::create(c)).take();
    const auto reg = mcp::builtinRegistry();
    const std::string sid = call(reg, ws.get(), "workspace.open_session", Json::object())["session_id"].asString();
    Json l = call(reg, ws.get(), "workspace.list_projects", obj({{"session_id", sid}}));
    QCOMPARE(l["projects"].size(), std::size_t{2});
    QVERIFY(l["truncated"].asBool(false));
    // Oversized project (> 1 MiB) is refused with a typed error.
    mcp::WorkspaceConfig c2;
    c2.roots = {f.rootA};
    auto ws2 = std::move(mcp::WorkspaceSessions::create(c2)).take();
    const std::string s2 = call(reg, ws2.get(), "workspace.open_session", Json::object())["session_id"].asString();
    std::string bigId;
    const Json listed = call(reg, ws2.get(), "workspace.list_projects", obj({{"session_id", s2}}));
    for (const auto& p : listed["projects"].asArray())
        if (p["name"].asString() == "big.mgl") bigId = p["project_id"].asString();
    QVERIFY2(!bigId.empty(), listed.dump().c_str());
    Json big = call(reg, ws2.get(), "workspace.open_project", obj({{"session_id", s2}, {"project_id", bigId}}));
    QVERIFY(isError(big));
    QVERIFY(big["text"].asString().find("mcp.workspace.too_large") != std::string::npos);
    // A workspace without roots still opens sessions and lists nothing.
    auto empty = std::move(mcp::WorkspaceSessions::create(mcp::WorkspaceConfig{})).take();
    const std::string s3 = call(reg, empty.get(), "workspace.open_session", Json::object())["session_id"].asString();
    Json none = call(reg, empty.get(), "workspace.list_projects", obj({{"session_id", s3}}));
    QCOMPARE(none["projects"].size(), std::size_t{0});
    QVERIFY(!none["truncated"].asBool(true));
}

MG_QTEST_APPLESS_MAIN(test_mcp_workspace, TestMcpWorkspace)
#include "test_mcp_workspace.moc"
