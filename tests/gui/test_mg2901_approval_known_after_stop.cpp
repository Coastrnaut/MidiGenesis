// MG-2901: after a stop between an approved version and the record of the decision, the song says what it holds. A change of the
// composer session (still open, reopened, or stored during a run that was cancelled) is approved or rejected, and a proposal is
// accepted on the command line and in the window. The stop: another program's rule in the song file refuses one kind of write, then
// the song is closed and opened again. Real session service and song folder, offscreen; the provider is an in-process stand-in that
// counts its requests; the command line runs in process; nothing uses a network.
#include "mg_test_main.h"
#include <QStatusBar>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "mainwindow.h"
#include "midigenesis/core/json.h"
#include "mg5313_records.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/coordinator.h"
#include "waiting_changes.h"
#include "ws_cli.h"

using namespace mg;
using namespace mg::gui;
using namespace waiting_changes;

namespace {
enum class Kind { Running, Reopened, StoredDuringRun };
enum class Stop { BeforeVersion, BetweenWrites, None };

const char* rule(Stop stop) {
    return stop == Stop::BeforeVersion ? "CREATE TRIGGER mg2901 BEFORE INSERT ON revisions BEGIN SELECT RAISE(ABORT, 'full'); END"
                                       : "CREATE TRIGGER mg2901 BEFORE INSERT ON checkpoints BEGIN SELECT RAISE(ABORT, 'full'); END";
}

// A run that the person cancels as soon as two changes are stored.
void runCancelled(StudioDocument& doc, ComposerSessionService& svc, const std::shared_ptr<Counting>& model) {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    p.maxSteps = 32;
    p.roles = orch::defaultSessionRoles();
    for (const char* r : {"harmony_specialist", "percussion_specialist", "counterpoint_specialist", "expression_specialist", "genre_specialist",
                          "form_specialist", "melody_specialist", "bass_specialist"})
        p.roles.emplace_back(r);
    const auto stored = [&doc] {
        const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
        const auto r = text ? ws::parseSessionRecord(text->toStdString()) : Result<ws::SessionRecord>::fail("test.none", "no record");
        return r.ok() ? std::count_if(r->proposals.begin(), r->proposals.end(), [](const auto& x) { return x.candidateRevision.has_value(); }) : 0;
    };
    model->allowed = 0;
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, model), qPrintable(svc.statusText()));
    for (int i = 0; i < 6000 && svc.isRunning(); ++i) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        if (model->requests.load() <= model->allowed.load()) {
            QThread::msleep(2);
        } else if (stored() >= 2) {
            svc.cancel();
            break;
        } else {
            model->allowed = model->requests.load();
        }
    }
    model->allowed = 1 << 30;
    waitIdle(svc);
    QVERIFY(svc.persist().ok());
    QVERIFY2(waiting(svc).size() >= 2, "the cancelled run left fewer than two changes");
}

// What the person has open: a session of this kind with at least two waiting changes.
struct Session {
    std::unique_ptr<StudioDocument> doc = std::make_unique<StudioDocument>();
    std::unique_ptr<ComposerSessionService> svc;
    std::shared_ptr<Counting> model = std::make_shared<Counting>();

    void open(const QString& song) {
        svc.reset();
        doc = std::make_unique<StudioDocument>();
        QVERIFY(doc->attachWorkspace(song).ok());
        svc = std::make_unique<ComposerSessionService>(doc.get());
    }
    void reopen(const QString& song) {
        open(song);
        if (QTest::currentTestFailed()) return;
        QVERIFY(svc->restoreFromWorkspace());
    }
    void make(const QString& song, Kind kind) {
        open(song);
        if (QTest::currentTestFailed()) return;
        if (kind == Kind::StoredDuringRun) runCancelled(*doc, *svc, model);
        else run(*svc, model);
        if (!QTest::currentTestFailed() && kind == Kind::Reopened) reopen(song);
    }
    void close() {
        svc.reset();
        doc.reset();
    }
    ComposerSessionService::ProposalRow row(const QString& id, int* at = nullptr) const {
        const auto rows = svc->proposalRows();
        for (std::size_t i = 0; i < rows.size(); ++i)
            if (rows[i].id == id) {
                if (at) *at = static_cast<int>(i);
                return rows[i];
            }
        return {};
    }
};

bool waits(const ComposerSessionService::ProposalRow& r) { return r.approvable && (r.status == "staged" || r.status == "restaged"); }

// Both buttons are refused, and the song gets neither a version nor a record.
void bothRefused(Session& s, const QString& song, const QString& id) {
    int at = -1;
    (void)s.row(id, &at);
    QVERIFY(at >= 0);
    SongFile file(song);
    const int versions = file.count("revisions"), records = file.count("events");
    QVERIFY(versions > 0 && records > 0);
    QVERIFY(!s.svc->approveRow(at));
    QVERIFY(!s.svc->rejectRow(at));
    QCOMPARE(file.count("revisions"), versions);
    QCOMPARE(file.count("events"), records);
}

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};
Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

// A song folder with one part alternative that waits as a proposal.
struct Proposed {
    std::string dir, head, id, hash;

    Json listed() const {
        const Json list = runWs({"studio", "proposals", "list", "--project", dir, "--json"}).json()["result"]["proposals"];
        for (const auto& p : list.asArray())
            if (p["id"].asString() == id) return p;
        return Json();
    }
    void make(const QString& song) {
        dir = song.toStdString();
        const Out imported = runWs({"import", MG_2901_SONG, "--into", dir, "--json"});
        QVERIFY2(imported.code == 0, imported.err.c_str());
        std::string track;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            head = doc.bridge()->head().revision.id.str();
            for (const auto& t : doc.comp().tracks)
                if (!t.notes.empty()) track = std::to_string(t.id);
        }
        const Out made = runWs({"studio", "part", "alternatives", "--project", dir, "--track", track, "--start-bar", "0", "--end-bar", "2", "--n", "1",
                                "--base-revision", head, "--json"});
        const Json versions = made.json()["result"]["versions"];
        QVERIFY2(made.code == 0 && !versions.asArray().empty(), (made.out + made.err).c_str());
        id = versions.asArray().front()["id"].asString();
        hash = listed()["candidate_hash"].asString();
        QCOMPARE(listed()["state"].asString(), std::string("staged"));
        QVERIFY(SongFile(song).run("CREATE TRIGGER mg2901 BEFORE INSERT ON events WHEN NEW.kind = 'studio.proposal.accepted' "
                                   "BEGIN SELECT RAISE(ABORT, 'full'); END"));
    }
    // Listed as accepted with the version that holds it; a second decision is refused and stores nothing.
    void acceptedOnce(const QString& song) const {
        std::string now;
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            now = doc.bridge()->head().revision.id.str();
        }
        QVERIFY(now != head);
        SongFile file(song);
        QVERIFY(file.run("DROP TRIGGER mg2901"));
        QCOMPARE(listed()["state"].asString(), std::string("accepted"));
        QCOMPARE(listed()["accepted_revision"].asString(), now);
        const int versions = file.count("revisions"), records = file.count("events");
        const Out again = runWs({"studio", "proposals", "accept", id, "--base", now, "--project", dir, "--json"});
        const Out reject = runWs({"studio", "proposals", "reject", id, "--project", dir, "--json"});
        for (const Out& o : {again, reject}) QVERIFY2(o.code != 0 && (o.out + o.err).find("already accepted") != std::string::npos, (o.out + o.err).c_str());
        QCOMPARE(file.count("revisions"), versions);
        QCOMPARE(file.count("events"), records);
    }
};
}  // namespace

class TestMg2901ApprovalKnownAfterStop : public QObject {
    Q_OBJECT
private slots:
    void approval_data();
    void approval();
    void rejection_data();
    void rejection();
    void laterEditAndUndo();
    void unknownIsSaid();
    void approvalInAnUnreadablePart();
    void rejectionBehindAnUnreadablePart();
    void acceptedOnTheCommandLine();
    void promotedInTheWindow();
    void promotedInPart();
    void oneDamagedRecordKeepsTheList();
};

void TestMg2901ApprovalKnownAfterStop::approval_data() {
    QTest::addColumn<int>("kind");
    QTest::addColumn<int>("stop");
    const char* kinds[] = {"running", "reopened", "stored during a run"};
    const char* stops[] = {"before the version", "between the writes", "no stop"};
    for (int k = 0; k < 3; ++k)
        for (int s = 0; s < 3; ++s) QTest::newRow(qPrintable(QStringLiteral("%1, %2").arg(QLatin1String(kinds[k]), QLatin1String(stops[s])))) << k << s;
}

void TestMg2901ApprovalKnownAfterStop::approval() {
    QFETCH(int, kind);
    QFETCH(int, stop);
    const Stop at = static_cast<Stop>(stop);
    QTemporaryDir dir;
    Session s;
    s.make(dir.path(), static_cast<Kind>(kind));
    if (QTest::currentTestFailed()) return;
    const auto open = waiting(*s.svc);
    QStringList ids;
    for (int i : open) ids << s.svc->proposalRows()[static_cast<std::size_t>(i)].id;
    const Version v = versionOf(*s.doc, ids[0].toStdString());
    QVERIFY(!v.id.empty());
    const QString before = s.doc->revisionToken();
    if (at != Stop::None) QVERIFY(SongFile(dir.path()).run(rule(at)));
    QCOMPARE(s.svc->approveRow(open.front()), at != Stop::BeforeVersion);
    waitIdle(*s.svc);
    const QString after = s.doc->revisionToken();
    QCOMPARE(after == before, at == Stop::BeforeVersion);
    const int sent = s.model->requests;
    s.close();
    if (at != Stop::None) QVERIFY(SongFile(dir.path()).run("DROP TRIGGER mg2901"));

    for (int again = 0; again < 2; ++again) {  // opened twice, with an ordinary save in between: the same answer
        s.reopen(dir.path());
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.doc->revisionToken(), after);
        if (at == Stop::BeforeVersion) {
            for (const QString& id : ids) QVERIFY2(waits(s.row(id)), qPrintable(id));
        } else {
            QCOMPARE(s.row(ids[0]).status, QStringLiteral("applied"));
            bothRefused(s, dir.path(), ids[0]);
            if (QTest::currentTestFailed()) return;
            for (int i = 1; at == Stop::BetweenWrites && i < ids.size(); ++i) QCOMPARE(s.row(ids[i]).status, QStringLiteral("withdrawn"));
        }
        QCOMPARE(promotion(*s.doc, v), std::string());  // never "rejected"
        QVERIFY(s.svc->persist().ok());
    }
    QCOMPARE(s.model->requests.load(), sent);
}

void TestMg2901ApprovalKnownAfterStop::rejection_data() {
    QTest::addColumn<int>("kind");
    QTest::newRow("running") << 0;
    QTest::newRow("reopened") << 1;
    QTest::newRow("stored during a run") << 2;
}

// FR-010: the rejection is stored first, so the row doesn't wait again.
void TestMg2901ApprovalKnownAfterStop::rejection() {
    QFETCH(int, kind);
    QTemporaryDir dir;
    Session s;
    s.make(dir.path(), static_cast<Kind>(kind));
    if (QTest::currentTestFailed()) return;
    const auto open = waiting(*s.svc);
    const QString id = s.svc->proposalRows()[static_cast<std::size_t>(open[0])].id, other = s.svc->proposalRows()[static_cast<std::size_t>(open[1])].id;
    const Version v = versionOf(*s.doc, id.toStdString());
    QVERIFY(!v.id.empty());
    const QString before = s.doc->revisionToken();
    QVERIFY(SongFile(dir.path()).run(rule(Stop::BetweenWrites)));
    QVERIFY(s.svc->rejectRow(open.front()));
    waitIdle(*s.svc);
    s.close();
    QVERIFY(SongFile(dir.path()).run("DROP TRIGGER mg2901"));
    s.reopen(dir.path());
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.doc->revisionToken(), before);
    QCOMPARE(s.row(id).status, QStringLiteral("rejected"));
    QVERIFY(waits(s.row(other)));
    QCOMPARE(promotion(*s.doc, v), std::string("ws.promote.rejected"));
    bothRefused(s, dir.path(), id);
}

void TestMg2901ApprovalKnownAfterStop::laterEditAndUndo() {
    for (const bool undo : {true, false}) {
        QTemporaryDir dir;
        Session s;
        s.make(dir.path(), Kind::Reopened);
        if (QTest::currentTestFailed()) return;
        const int row = waiting(*s.svc).front();
        const QString id = s.svc->proposalRows()[static_cast<std::size_t>(row)].id;
        QVERIFY(SongFile(dir.path()).run(rule(Stop::BetweenWrites)));
        QVERIFY(s.svc->approveRow(row));
        const QString approved = s.doc->revisionToken();
        s.close();
        QVERIFY(SongFile(dir.path()).run("DROP TRIGGER mg2901"));
        s.open(dir.path());
        if (QTest::currentTestFailed()) return;
        auto* song = s.doc->bridge();
        if (undo) {
            QVERIFY(song->undo().ok());
        } else {
            Composition music = song->score();
            const auto track = std::find_if(music.tracks.begin(), music.tracks.end(), [](const auto& t) { return !t.notes.empty(); });
            QVERIFY(track != music.tracks.end());
            track->notes[0].pitch += track->notes[0].pitch < 100 ? 1 : -1;
            QVERIFY(song->edit(music, "by hand").ok());
        }
        s.reopen(dir.path());
        if (QTest::currentTestFailed()) return;
        QVERIFY(s.doc->revisionToken() != approved);
        QCOMPARE(s.row(id).status, QStringLiteral("applied"));
    }
}

// An approval as older programs stored it, without the name of its draft.
void TestMg2901ApprovalKnownAfterStop::unknownIsSaid() {
    QTemporaryDir dir;
    Session s;
    s.make(dir.path(), Kind::Running);
    if (QTest::currentTestFailed()) return;
    const QString id = s.svc->proposalRows()[static_cast<std::size_t>(waiting(*s.svc).front())].id;
    const Version v = versionOf(*s.doc, id.toStdString());
    QVERIFY(!v.id.empty());
    s.open(dir.path());
    if (QTest::currentTestFailed()) return;
    const auto change = s.doc->workspaceService()->snapshotAt(v.id);  // the song itself has no notes before the first approval
    QVERIFY(change.ok());
    Composition music = change->envelope.score;
    const auto track = std::find_if(music.tracks.begin(), music.tracks.end(), [](const auto& t) { return !t.notes.empty(); });
    QVERIFY(track != music.tracks.end());
    track->notes[0].pitch += track->notes[0].pitch < 100 ? 1 : -1;
    QString why;
    QVERIFY2(s.doc->approve(music, s.doc->revisionToken(), QStringLiteral("approve"), &why), qPrintable(why));
    s.reopen(dir.path());
    if (QTest::currentTestFailed()) return;
    const auto row = s.row(id);
    QVERIFY2(row.summary.contains(QStringLiteral("It isn't known whether this change is in the song.")), qPrintable(row.summary));
    QVERIFY(!row.approvable && row.status != QStringLiteral("applied"));
    bothRefused(s, dir.path(), id);
    QCOMPARE(promotion(*s.doc, v), std::string());  // Candidate decisions still offers it
}

// MG-5313: the list of the song's records breaks off before the approval, so the session doesn't pretend to know.
void TestMg2901ApprovalKnownAfterStop::approvalInAnUnreadablePart() {
    QTemporaryDir dir;
    Session s;
    s.make(dir.path(), Kind::Running);
    if (QTest::currentTestFailed()) return;
    QVERIFY(SongFile(dir.path()).run(rule(Stop::BetweenWrites)));
    QVERIFY(s.svc->approveRow(waiting(*s.svc).front()));
    waitIdle(*s.svc);
    s.close();
    QVERIFY(SongFile(dir.path()).run("DROP TRIGGER mg2901"));
    QString lost;
    mg5313::setApart(dir.path(), QStringLiteral("revision.committed"), &lost);
    if (QTest::currentTestFailed()) return;
    s.open(dir.path());
    if (QTest::currentTestFailed()) return;
    const mg5313::Broken list(dir.path(), lost);
    QVERIFY(list.works());
    QVERIFY(s.svc->restoreFromWorkspace());
    const QString said = QStringLiteral("It could not be checked whether a waiting change is already in the song (%1).").arg(mg5313::kCode);
    QVERIFY2(s.svc->statusText().contains(said), qPrintable(s.svc->statusText()));
}

// The version's own records are found by its id, so a rejection that the list no longer shows still refuses it.
void TestMg2901ApprovalKnownAfterStop::rejectionBehindAnUnreadablePart() {
    QTemporaryDir dir;
    Session s;
    s.make(dir.path(), Kind::Running);
    if (QTest::currentTestFailed()) return;
    const auto open = waiting(*s.svc);
    std::vector<Version> versions;
    for (int i : {open[0], open[1]}) versions.push_back(versionOf(*s.doc, s.svc->proposalRows()[static_cast<std::size_t>(i)].id.toStdString()));
    for (const Version& v : versions)
        QVERIFY(orch::rejectCandidate(*s.doc->workspaceService(), ws::processIdGenerator(), {v.id, v.hash}, "", ws::Actor::user(), ws::utcNow()).ok());
    s.close();
    QString lost;
    mg5313::setApart(dir.path(), QStringLiteral("candidate.rejected"), &lost);
    if (QTest::currentTestFailed()) return;
    s.open(dir.path());
    if (QTest::currentTestFailed()) return;
    const mg5313::Broken list(dir.path(), lost);
    QVERIFY(list.works());
    QCOMPARE(promotion(*s.doc, versions[0]), std::string("ws.promote.rejected"));
}

void TestMg2901ApprovalKnownAfterStop::acceptedOnTheCommandLine() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song");
    Proposed p;
    p.make(song);
    if (QTest::currentTestFailed()) return;
    const Out accepted = runWs({"studio", "proposals", "accept", p.id, "--base", p.head, "--project", p.dir, "--json"});
    QVERIFY2(accepted.code == 0, (accepted.out + accepted.err).c_str());
    p.acceptedOnce(song);
}

void TestMg2901ApprovalKnownAfterStop::promotedInTheWindow() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song");
    Proposed p;
    p.make(song);
    if (QTest::currentTestFailed()) return;
    {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.workspaceDir = song;
        MainWindow w(o);
        QVERIFY(w.promoteCandidateInteractive(QString::fromStdString(p.id), "stage"));
        const QString said = w.statusBar()->currentMessage();
        QVERIFY2(said.contains("the proposal is listed as accepted all the same"), qPrintable(said));
    }
    p.acceptedOnce(song);
}

// A promotion that takes only the first bars of the proposal's change.
void TestMg2901ApprovalKnownAfterStop::promotedInPart() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song");
    Proposed p;
    p.make(song);
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        std::optional<ws::StagedPromotion> part;
        for (int beat = 1; beat < 12 && !part; ++beat) {
            ws::MergeScope scope;
            scope.begin = 0;
            scope.end = static_cast<Tick>(beat) * doc.comp().timeMap.ppq();
            auto staged = ws::stagePromotion(*doc.workspaceService(), "main", p.id, p.hash, scope);
            if (staged.ok() && staged->merge.clean() && staged->merge.partial() && !staged->merge.applied.empty()) part = std::move(staged).take();
        }
        QVERIFY2(part.has_value(), "no part of the proposal's change can be taken alone");
        QString why;
        QVERIFY2(doc.acceptPromotion(*part, QStringLiteral("promote a part"), &why), qPrintable(why));
    }
    p.acceptedOnce(song);
}

// One commit record that can't be read: the proposals are still listed, with a word that the song could not be asked.
void TestMg2901ApprovalKnownAfterStop::oneDamagedRecordKeepsTheList() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song");
    Proposed p;
    p.make(song);
    if (QTest::currentTestFailed()) return;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        auto tx = doc.workspaceService()->store().write();
        QVERIFY(tx.ok());
        const auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
        QVERIFY(id.ok());
        QVERIFY(tx.value()->appendEvent(ws::EventRecord{id.value(), "revision.committed", p.id, "{", ws::utcNow()}).ok());
        QVERIFY(tx.value()->commit().ok());
    }
    QCOMPARE(p.listed()["state"].asString(), std::string("staged"));
    for (const char* command : {"list", "check"}) {
        const Out o = runWs({"studio", "proposals", command, "--project", p.dir, "--json"});
        QVERIFY2(o.code == 0, (o.out + o.err).c_str());
        const std::string warnings = o.json()["warnings"].dump();
        QVERIFY2(warnings.find("could not be checked") != std::string::npos && warnings.find("ws.decided.damaged") != std::string::npos, warnings.c_str());
    }
    // MG-4050: nothing is written to a song with a damaged record.
    const Out accept = runWs({"studio", "proposals", "accept", p.id, "--base", p.head, "--project", p.dir, "--json"});
    QVERIFY2(accept.code != 0 && (accept.out + accept.err).find("ws.health.corrupt") != std::string::npos, (accept.out + accept.err).c_str());
    const Out reject = runWs({"studio", "proposals", "reject", p.id, "--project", p.dir, "--json"});
    QVERIFY2(reject.code != 0 && (reject.out + reject.err).find("ws.health.corrupt") != std::string::npos, (reject.out + reject.err).c_str());
    QCOMPARE(p.listed()["state"].asString(), std::string("staged"));
}

MG_QTEST_MAIN(test_mg2901_approval_known_after_stop, TestMg2901ApprovalKnownAfterStop)
#include "test_mg2901_approval_known_after_stop.moc"
