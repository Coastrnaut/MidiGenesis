// MG-4112 AC-1 and AC-3, the person's way: a song imported from examples/morning_canon.mgl (its plan attached) gets one
// part alternative from `studio part alternatives`; it is then accepted with `studio proposals accept` (and listed as
// accepted), merged with `studio branch merge`, and promoted in the studio window (Promote candidate, stage), each on its
// own song folder in a temporary directory. None of them asks the plan question, and the song shows its plan detached
// afterwards. A stale reviewed head is still refused. The command line runs in process (mg::wscli::run); the window
// runs offscreen; no provider, no network. Reader K (round 3): when the accepted record cannot be written (a test seam), the
// window says so and why, and the list says "accepted" all the same (recordNotWrittenTold; MG-2901).
#include "mg_test_main.h"
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>
#include <string>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/json.h"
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

Json snapshot(const std::string& dir, const std::string& branch) {
    const std::string req = R"({"schema":"mg.workspace.command/1","command":"snapshot.read","params":{"branch":")" + branch + "\"}}";
    return runWs({"command", dir, "--request", "-"}, req).json()["result"];
}

bool hasPlanConflict(const Json& result) {
    for (const auto& c : result["conflicts"].asArray())
        if (c["kind"].asString() == "plan") return true;
    return false;
}

struct Song {
    std::string dir, head, proposal, branch;
};

// Imports the stock song into `dir` and makes one part alternative of its last track with notes, bars 1-2 (U1).
bool makeSong(const std::string& dir, Song& s, QString* why) {
    s.dir = dir;
    const Out imp = runWs({"import", MG_4112_SONG, "--into", dir, "--json"});
    if (imp.code != 0) return *why = QString::fromStdString("import: " + imp.err), false;
    const Json main = snapshot(dir, "main");
    s.head = main["revision"].asString();
    if (main["planState"].asString() != "attached") return *why = "the imported song's plan is not attached", false;
    std::string track;
    for (const auto& t : main["score"]["tracks"].asArray())
        if (!t["notes"].asArray().empty()) track = std::to_string(t["id"].asInt());
    if (track.empty()) return *why = "the stock song has no notes", false;
    const Out alt = runWs({"studio", "part", "alternatives", "--project", dir, "--track", track, "--start-bar", "0", "--end-bar", "2",
                        "--n", "1", "--base-revision", s.head, "--json"});
    if (alt.code != 0) return *why = QString::fromStdString("part alternatives: " + alt.out + alt.err), false;
    const Json v = alt.json()["result"]["versions"];
    if (v.asArray().empty()) return *why = "no part alternative was made", false;
    s.proposal = v.asArray().front()["id"].asString();
    s.branch = v.asArray().front()["candidate_branch"].asString();
    return !s.proposal.empty() && !s.branch.empty();
}

MainWindow::Options opts(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = song;
    return o;
}
}  // namespace

class TestMg4112PartAcceptedWithPlan : public QObject {
    Q_OBJECT
private slots:
    void acceptOnCommandLine();
    void branchMerge();
    void acceptInStudio();
    void recordNotWrittenTold();
};

void TestMg4112PartAcceptedWithPlan::acceptOnCommandLine() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));

    // A stale reviewed head is still refused, and nothing is changed (FR-006).
    const Out stale = runWs({"studio", "proposals", "accept", s.proposal, "--base", "rev_01a2a03d-0000-7000-8000-000000000000", "--project",
                          s.dir, "--json"});
    QCOMPARE(stale.code, 7);
    QCOMPARE(QString::fromStdString(stale.json()["error"]["code"].asString()), QStringLiteral("ws.service.stale"));
    QCOMPARE(QString::fromStdString(snapshot(s.dir, "main")["revision"].asString()), QString::fromStdString(s.head));

    const Out dry = runWs({"studio", "proposals", "accept", s.proposal, "--base", s.head, "--project", s.dir, "--dry-run", "--json"});
    QVERIFY2(dry.code == 0, (dry.out + dry.err).c_str());
    QVERIFY2(!hasPlanConflict(dry.json()["result"]["report"]), dry.out.c_str());

    const Out acc = runWs({"studio", "proposals", "accept", s.proposal, "--base", s.head, "--project", s.dir, "--json"});
    QVERIFY2(acc.code == 0, (acc.out + acc.err).c_str());
    const Json main = snapshot(s.dir, "main");
    QVERIFY(main["revision"].asString() != s.head);
    QCOMPARE(QString::fromStdString(main["planState"].asString()), QStringLiteral("detached"));

    // AC-3: listed as accepted, none staged.
    const Json list = runWs({"studio", "proposals", "list", "--project", s.dir, "--json"}).json()["result"]["proposals"];
    int accepted = 0, staged = 0;
    for (const auto& p : list.asArray()) {
        if (p["id"].asString() != s.proposal) continue;
        accepted += p["state"].asString() == "accepted" ? 1 : 0;
        staged += p["state"].asString() == "staged" ? 1 : 0;
    }
    QCOMPARE(accepted, 1);
    QCOMPARE(staged, 0);
}

void TestMg4112PartAcceptedWithPlan::branchMerge() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    // The part alternative of the stock song brings a semantic finding (parallel fifths) that the person approves with
    // --accept-semantic; the plan rule is what this test checks.
    const Out dry = runWs({"studio", "branch", "merge", "--branch", "main", "--from", s.branch, "--project", s.dir, "--accept-semantic",
                           "--dry-run", "--json"});
    QVERIFY2(dry.code == 0 && !hasPlanConflict(dry.json()["result"]), (dry.out + dry.err).c_str());
    const Out merged = runWs({"studio", "branch", "merge", "--branch", "main", "--from", s.branch, "--base-revision", s.head, "--project",
                              s.dir, "--accept-semantic", "--json"});
    QVERIFY2(merged.code == 0, (merged.out + merged.err).c_str());
    const Json main = snapshot(s.dir, "main");
    QVERIFY(main["revision"].asString() != s.head);
    QCOMPARE(QString::fromStdString(main["planState"].asString()), QStringLiteral("detached"));
}

void TestMg4112PartAcceptedWithPlan::acceptInStudio() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    auto record = [&](const char* state) {
        Json found;
        const Json list = runWs({"studio", "proposals", "list", "--project", s.dir, "--json"}).json()["result"]["proposals"];
        for (const auto& p : list.asArray())
            if (p["id"].asString() == s.proposal && p["state"].asString() == state) found = p;
        return found;
    };
    const Json before = record("staged");
    QVERIFY(before.isObject());
    std::string newHead;
    {
        MainWindow w(opts(tmp, tmp.filePath("song")));
        auto* doc = w.document();
        QVERIFY(doc->attached());
        QCOMPARE(doc->planStatus().state, QStringLiteral("attached"));
        QVERIFY(w.promoteCandidateInteractive(QString::fromStdString(s.proposal), "stage"));
        QVERIFY2(w.statusBar()->currentMessage().contains("Candidate accepted"), qPrintable(w.statusBar()->currentMessage()));
        newHead = doc->bridge()->head().revision.id.str();
        QVERIFY(QString::fromStdString(newHead) != QString::fromStdString(s.head));
        QCOMPARE(doc->planStatus().state, QStringLiteral("detached"));
    }
    // Reader recheck: the window writes the accepted record the command line writes; listed accepted, none staged.
    QVERIFY(record("staged").isNull());
    const Json after = record("accepted");
    QVERIFY(after.isObject());
    QCOMPARE(QString::fromStdString(after["accepted_revision"].asString()), QString::fromStdString(newHead));
    for (const char* k : {"role", "task", "base_revision", "candidate_branch", "candidate_hash", "tool"})
        QCOMPARE(QString::fromStdString(after[k].dump()), QString::fromStdString(before[k].dump()));
    qInfo("mg4112 ac03 studio: proposal %s listed accepted at %s", s.proposal.c_str(), newHead.c_str());
}

// Reader K (round 3): when the window promotes the candidate but the proposal's accepted record cannot be written, the
// music is still stored as a new version and the person is told that the record is missing, and why.
// MG-2901: the version names the proposal, so the list says "accepted" also then.
void TestMg4112PartAcceptedWithPlan::recordNotWrittenTold() {
    QTemporaryDir tmp;
    Song s;
    QString why;
    QVERIFY2(makeSong(u8(tmp.filePath("song")), s, &why), qPrintable(why));
    auto listed = [&](const char* state) {
        const Json list = runWs({"studio", "proposals", "list", "--project", s.dir, "--json"}).json()["result"]["proposals"];
        for (const auto& p : list.asArray())
            if (p["id"].asString() == s.proposal && p["state"].asString() == state) return true;
        return false;
    };
    QVERIFY(listed("staged"));
    struct Restore {
        ~Restore() { StudioDocument::setAcceptedRecordFailsForTest(false); }
    } restore;
    StudioDocument::setAcceptedRecordFailsForTest(true);
    QString message;
    std::string newHead;
    {
        MainWindow w(opts(tmp, tmp.filePath("song")));
        auto* doc = w.document();
        QVERIFY(doc->attached());
        QVERIFY(w.promoteCandidateInteractive(QString::fromStdString(s.proposal), "stage"));
        message = w.statusBar()->currentMessage();
        newHead = doc->bridge()->head().revision.id.str();
        QVERIFY(QString::fromStdString(newHead) != QString::fromStdString(s.head));  // the music is stored
    }
    QVERIFY2(message.contains("Candidate accepted"), qPrintable(message));
    QVERIFY2(message.contains("the proposal is listed as accepted all the same"), qPrintable(message));
    QVERIFY2(message.contains("doc.test.record_fails"), qPrintable(message));
    QVERIFY(listed("accepted"));  // what the person was told is what the list shows
    QVERIFY(!listed("staged"));
    qInfo("mg4112 ac04 studio: record not written; the person is told: %s", qPrintable(message));
}

MG_QTEST_MAIN(test_mg4112_part_accepted_with_plan, TestMg4112PartAcceptedWithPlan)
#include "test_mg4112_part_accepted_with_plan.moc"
