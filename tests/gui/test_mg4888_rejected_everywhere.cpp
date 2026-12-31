// MG-4888: a rejected proposal stays rejected at every door. Each case has its own song folder in a temporary directory:
// examples/morning_canon.mgl with one part alternative as the proposal. It is rejected by `studio proposals reject`, by the
// record an older program wrote alone (studio.proposal.rejected), or in the window's Candidate decisions; then the studio
// window, `studio branch promote`, `midigenesis_ws promote` and the assistant's song.promote (with the person's grant) each
// try to promote it and must be refused with ws.promote.rejected, the head of main unchanged. Before the rejection the same
// four doors offer the promotion (so a refusal for another reason cannot pass). Withdrawn in the window, it is promoted at
// the first try. Command lines and the MCP server run in process, the window offscreen; no provider, no network.
#include "mg_test_main.h"
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "candidate_decisions_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ws_cli.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};
Out runWs(std::vector<std::string> args, const std::string& input = {}) {
    std::ostringstream o, e;
    std::istringstream in(input);
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::string headOf(const std::string& dir) {
    return runWs({"command", dir, "--request", "-"}, R"({"schema":"mg.workspace.command/1","command":"snapshot.read","params":{"branch":"main"}})")
        .json()["result"]["revision"]
        .asString();
}

struct Song {
    std::string dir, head, proposal, hash;
};

Json listed(const Song& s) {
    const Json list = runWs({"studio", "proposals", "list", "--project", s.dir, "--json"}).json()["result"]["proposals"];
    for (const auto& p : list.asArray())
        if (p["id"].asString() == s.proposal) return p;
    return Json();
}

bool makeSong(const std::string& dir, Song& s, QString* why) {
    s.dir = dir;
    const Out imp = runWs({"import", MG_4888_SONG, "--into", dir, "--json"});
    if (imp.code != 0) return *why = QString::fromStdString("import: " + imp.err), false;
    const Json main =
        runWs({"command", dir, "--request", "-"}, R"({"schema":"mg.workspace.command/1","command":"snapshot.read","params":{"branch":"main"}})").json()["result"];
    s.head = main["revision"].asString();
    std::string track;
    for (const auto& t : main["score"]["tracks"].asArray())
        if (!t["notes"].asArray().empty()) track = std::to_string(t["id"].asInt());
    const Out alt = runWs({"studio", "part", "alternatives", "--project", dir, "--track", track, "--start-bar", "0", "--end-bar", "2", "--n", "1",
                           "--base-revision", s.head, "--json"});
    const Json v = alt.json()["result"]["versions"];
    if (alt.code != 0 || v.asArray().empty()) return *why = QString::fromStdString("part alternatives: " + alt.out + alt.err), false;
    s.proposal = v.asArray().front()["id"].asString();
    s.hash = listed(s)["candidate_hash"].asString();
    return !s.proposal.empty() && !s.hash.empty();
}

MainWindow::Options opts(QTemporaryDir& d, const std::string& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = QString::fromStdString(song);
    return o;
}

// One call of song.promote on a server that the person started with the grant for main.
std::string mcpPromote(const Song& s, bool apply) {
    auto opened = ws::openWorkspaceDirectory(s.dir, "test-mg4888");
    if (!opened.ok()) return "open: " + opened.error().code;
    auto svc = ws::WorkspaceService::open(*opened->store);
    if (!svc.ok()) return "service: " + svc.error().code;
    mcp::ToolRegistry r;
    mcp::registerSongWorkspaceTools(r);
    mcp::registerSongMergeTools(r);
    mcp::ServerOptions o;
    o.songWorkspace = &svc.value();
    (void)o.permissions.grant("project.mutate");
    o.songMergeTarget = std::string("main");
    mcp::McpServer server(std::move(r), std::move(o));
    Json args = Json::object();
    args["into"] = "main";
    args["candidate_revision"] = s.proposal;
    args["candidate_hash"] = s.hash;
    args["apply"] = Json(apply);
    if (apply) args["base_revision"] = svc->snapshot("main")->token.str();
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = "song.promote";
    params["arguments"] = args;
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = "2.0";
    msg["id"] = Json(1);
    msg["method"] = "tools/call";
    msg["params"] = params;
    auto answer = server.handle(msg);
    return answer ? answer->dump() : std::string("no answer");
}

Out branchPromote(const Song& s, bool dry) {
    std::vector<std::string> a{"studio", "branch", "promote", "--branch", "main", "--promote", "--candidate", s.proposal, "--hash", s.hash, "--project", s.dir, "--json"};
    if (dry) a.push_back("--dry-run");
    else a.insert(a.end(), {"--base-revision", s.head});
    return runWs(a);
}
Out wsPromote(const Song& s) { return runWs({"promote", s.dir, "--into", "main", "--candidate", s.proposal, "--hash", s.hash, "--json"}); }

bool refused(const std::string& text) { return text.find("ws.promote.rejected") != std::string::npos; }

// Why a door let the rejected proposal through; empty when all four refuse and main is unchanged.
QString openDoor(QTemporaryDir& tmp, const Song& s) {
    for (const bool dry : {true, false})
        if (const Out o = branchPromote(s, dry); o.code == 0 || !refused(o.out + o.err)) return QString::fromStdString("studio branch promote: " + o.out + o.err);
    if (const Out o = wsPromote(s); o.code == 0 || !refused(o.out + o.err)) return QString::fromStdString("midigenesis_ws promote: " + o.out + o.err);
    for (const bool apply : {false, true})
        if (const std::string a = mcpPromote(s, apply); !refused(a)) return QString::fromStdString("song.promote: " + a);
    {
        MainWindow w(opts(tmp, s.dir));
        if (!w.document()->attached()) return QStringLiteral("the window did not open the song");
        const bool took = w.promoteCandidateInteractive(QString::fromStdString(s.proposal), "stage");
        const QString said = w.statusBar()->currentMessage();
        if (took || !refused(u8(said))) return "window: " + said;
    }
    const Out accept = runWs({"studio", "proposals", "accept", s.proposal, "--base", s.head, "--project", s.dir, "--json"});
    if (accept.code == 0) return QString::fromStdString("studio proposals accept: " + accept.out);
    if (headOf(s.dir) != s.head) return QStringLiteral("the head of main changed");
    return {};
}

// The same doors offer the promotion before any rejection (previews only).
QString closedDoorBefore(const Song& s) {
    if (const Out o = branchPromote(s, true); o.code != 0) return QString::fromStdString("studio branch promote: " + o.out + o.err);
    if (const Out o = wsPromote(s); o.code != 0) return QString::fromStdString("midigenesis_ws promote: " + o.out + o.err);
    if (const std::string a = mcpPromote(s, false); a.find("\"isError\":true") != std::string::npos || refused(a)) return QString::fromStdString("song.promote: " + a);
    return {};
}

// Rejects or restores the proposal in the window's Candidate decisions.
QString decideInWindow(QTemporaryDir& tmp, const Song& s, bool reject, const QString& reason) {
    MainWindow w(opts(tmp, s.dir));
    auto* panel = w.openCandidateDecisions();
    if (!panel) return w.statusBar()->currentMessage();
    int row = -1;
    for (std::size_t i = 0; i < panel->candidates().size(); ++i)
        if (panel->candidates()[i].revision.str() == s.proposal) row = static_cast<int>(i);
    if (row < 0 || !panel->selectRow(row)) return QStringLiteral("the proposal is not in the window's list");
    panel->setReason(reason);
    const bool done = reject ? panel->rejectSelected() : panel->restoreSelected();
    return done ? QString() : panel->statusText();
}
}  // namespace

class TestMg4888RejectedEverywhere : public QObject {
    Q_OBJECT
private slots:
    void rejectedByCommand();
    void olderRecord();
    void rejectedInWindow();
    void withdrawn();
    void damagedRecord();
    void acceptedAfterRestore();
    void acceptedWhenPromoted();
};

void TestMg4888RejectedEverywhere::rejectedByCommand() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    const Out dry = runWs({"studio", "proposals", "reject", s.proposal, "--project", s.dir, "--dry-run", "--json"});
    QCOMPARE(dry.code, 0);
    why = closedDoorBefore(s);  // also: the dry run recorded nothing
    QVERIFY2(why.isEmpty(), qPrintable(why));
    const Out rej = runWs({"studio", "proposals", "reject", s.proposal, "--reason", "too busy", "--project", s.dir, "--json"});
    QVERIFY2(rej.code == 0, (rej.out + rej.err).c_str());
    QCOMPARE(QString::fromStdString(rej.json()["result"]["state"].asString()), QStringLiteral("rejected"));
    why = openDoor(tmp, s);
    QVERIFY2(why.isEmpty(), qPrintable(why));
    QCOMPARE(QString::fromStdString(listed(s)["reason"].asString()), QStringLiteral("too busy"));
}

void TestMg4888RejectedEverywhere::olderRecord() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    Json record = listed(s);
    record["schema"] = "mg.studio.proposal/1";
    record["state"] = "rejected";
    record["reason"] = "older";
    {
        auto opened = ws::openWorkspaceDirectory(s.dir, "test-mg4888");
        QVERIFY(opened.ok() && !opened->readOnly);
        ws::IdGenerator ids;
        auto tx = opened->store->write();
        QVERIFY(tx.ok());
        QVERIFY(tx.value()
                    ->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), "studio.proposal.rejected", s.proposal, record.dump(), ws::utcNow()})
                    .ok());
        QVERIFY(tx.value()->commit().ok());
    }
    why = openDoor(tmp, s);
    QVERIFY2(why.isEmpty(), qPrintable(why));
    why = decideInWindow(tmp, s, false, "second thoughts");  // the window lists it as rejected and can withdraw it
    QVERIFY2(why.isEmpty(), qPrintable(why));
    QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("staged"));
    why = closedDoorBefore(s);
    QVERIFY2(why.isEmpty(), qPrintable(why));
}

void TestMg4888RejectedEverywhere::rejectedInWindow() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    why = decideInWindow(tmp, s, true, "not this one");
    QVERIFY2(why.isEmpty(), qPrintable(why));
    QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("rejected"));
    QCOMPARE(QString::fromStdString(listed(s)["reason"].asString()), QStringLiteral("not this one"));
    why = openDoor(tmp, s);
    QVERIFY2(why.isEmpty(), qPrintable(why));
}

// The only rejection record is damaged: refused at every door, shown as rejected, and Restore in the window opens the version again.
void TestMg4888RejectedEverywhere::damagedRecord() {
    for (const char* kind : {"candidate.rejected", "studio.proposal.rejected"}) {
        QTemporaryDir tmp;
        Song s;
        QString why;
        QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
        {
            auto opened = ws::openWorkspaceDirectory(s.dir, "test-mg4888");
            QVERIFY(opened.ok() && !opened->readOnly);
            ws::IdGenerator ids;
            auto tx = opened->store->write();
            QVERIFY(tx.ok());
            QVERIFY(tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), kind, s.proposal, "{}", ws::utcNow()}).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        why = openDoor(tmp, s);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("rejected"));
        why = decideInWindow(tmp, s, false, "the record was damaged");
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("staged"));
        why = closedDoorBefore(s);
        QVERIFY2(why.isEmpty(), qPrintable(why));
    }
}

void TestMg4888RejectedEverywhere::withdrawn() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    QCOMPARE(runWs({"studio", "proposals", "reject", s.proposal, "--reason", "no", "--project", s.dir, "--json"}).code, 0);
    why = decideInWindow(tmp, s, false, "yes after all");
    QVERIFY2(why.isEmpty(), qPrintable(why));
    QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("staged"));
    QVERIFY(listed(s)["reason"].isNull());
    {
        MainWindow w(opts(tmp, s.dir));
        QVERIFY(w.promoteCandidateInteractive(QString::fromStdString(s.proposal), "stage"));
        QVERIFY2(w.statusBar()->currentMessage().contains("Candidate accepted"), qPrintable(w.statusBar()->currentMessage()));
    }
    QVERIFY(headOf(s.dir) != s.head);
    QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("accepted"));
    QCOMPARE(QString::fromStdString(listed(s)["accepted_revision"].asString()), QString::fromStdString(headOf(s.dir)));
}

// MG-2900 (AC-6): the newest decision counts on the command line too. Rejected, restored, rejected again: rejected at every door.
// Restored once more: staged, and `studio proposals accept` puts it into the song.
void TestMg4888RejectedEverywhere::acceptedAfterRestore() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    for (const char* reason : {"no", "still no"}) {
        const Out rej = runWs({"studio", "proposals", "reject", s.proposal, "--reason", reason, "--project", s.dir, "--json"});
        QVERIFY2(rej.code == 0, (rej.out + rej.err).c_str());
        QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("rejected"));
        QCOMPARE(QString::fromStdString(listed(s)["reason"].asString()), QString::fromUtf8(reason));
        why = openDoor(tmp, s);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        why = decideInWindow(tmp, s, false, "yes after all");
        QVERIFY2(why.isEmpty(), qPrintable(why));
        QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("staged"));
    }
    const Out accept = runWs({"studio", "proposals", "accept", s.proposal, "--base", s.head, "--project", s.dir, "--json"});
    QVERIFY2(accept.code == 0, (accept.out + accept.err).c_str());
    QVERIFY(headOf(s.dir) != s.head);
    QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("accepted"));
}

// MG-4112 AC-3 (every way of promoting): a proposal promoted by `studio branch promote`, `midigenesis_ws promote --apply` or the
// assistant's song.promote is listed as accepted, with the version that took it. The song still has its plan.
void TestMg4888RejectedEverywhere::acceptedWhenPromoted() {
    for (const std::string door : {"studio branch promote", "midigenesis_ws promote", "song.promote"}) {
        QTemporaryDir tmp;
        Song s;
        QString why;
        QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
        QCOMPARE(QString::fromStdString(listed(s)["state"].asString()), QStringLiteral("staged"));
        if (door == "song.promote") {
            const std::string a = mcpPromote(s, true);
            QVERIFY2(a.find("\"isError\":false") != std::string::npos, a.c_str());
        } else {
            const std::string base = wsPromote(s).json()["target"]["token"].asString();  // from the preview, as a person takes it
            const Out o = door == "studio branch promote"
                              ? branchPromote(s, false)
                              : runWs({"promote", s.dir, "--into", "main", "--candidate", s.proposal, "--hash", s.hash, "--base", base, "--apply", "--json"});
            QVERIFY2(o.code == 0, (door + ": " + o.out + o.err).c_str());
        }
        const std::string now = headOf(s.dir);
        QVERIFY2(now != s.head, door.c_str());
        QVERIFY2(listed(s)["state"].asString() == "accepted", (door + ": " + listed(s).dump()).c_str());
        QCOMPARE(QString::fromStdString(listed(s)["accepted_revision"].asString()), QString::fromStdString(now));
    }
}

MG_QTEST_MAIN(test_mg4888_rejected_everywhere, TestMg4888RejectedEverywhere)
#include "test_mg4888_rejected_everywhere.moc"
