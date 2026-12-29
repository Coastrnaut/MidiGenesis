// MG-2900: a change rejected in the composer session is listed as rejected in Candidate decisions, and Restore opens it again.
// The real session service, song folder and decisions panel, offscreen. The provider is an in-process stand-in that counts its
// requests; nothing uses a network.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>

#include "candidate_decisions_panel.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/service.h"
#include "waiting_changes.h"

using namespace mg;
using namespace mg::gui;
using namespace waiting_changes;

namespace {
// Finds the version in Candidate decisions, expects "rejected", and restores it with the panel's own action.
void restoreInPanel(StudioDocument& doc, const Version& v) {
    CandidateDecisionsPanel panel(*doc.workspaceService());
    int row = -1;
    for (std::size_t i = 0; i < panel.candidates().size(); ++i)
        if (panel.candidates()[i].revision.str() == v.id) row = static_cast<int>(i);
    QVERIFY(row >= 0);
    QVERIFY2(panel.rowTexts()[row].contains(QStringLiteral("rejected; music kept")), qPrintable(panel.rowTexts()[row]));
    const auto provider = panel.candidates()[static_cast<std::size_t>(row)].provider;
    const std::string role = panel.candidates()[static_cast<std::size_t>(row)].role;
    QVERIFY(panel.selectRow(row));
    QVERIFY2(panel.restoreSelected(), qPrintable(panel.statusText()));
    QVERIFY(!panel.rowTexts()[row].contains(QStringLiteral("rejected")));
    QCOMPARE(panel.candidates()[static_cast<std::size_t>(row)].hash, v.hash);
    QCOMPARE(panel.candidates()[static_cast<std::size_t>(row)].role, role);
    QVERIFY(panel.candidates()[static_cast<std::size_t>(row)].provider == provider);
}

// The version's rejection has a record of its own, not only the session's saved state.
bool hasOwnRecord(StudioDocument& doc, const Version& v) {
    const auto d = orch::candidateDisposition(*doc.workspaceService(), ws::RevisionId::parse(v.id).value());
    return d.ok() && std::any_of(d->history.begin(), d->history.end(), [](const auto& e) { return e.kind == "rejected" && !e.event.str().empty(); });
}
}  // namespace

class TestMg2900RestoreEveryRejection : public QObject {
    Q_OBJECT
private slots:
    void rejectedInTheSession();
    void rejectedAfterReopening();
    void rejectedWhileTheSongIsLocked();
    void rejectedElsewhereIsRefusedInTheSession();
    void rejectedElsewhereWhileItWaits();
    void aFailingRejectionKeepsNoAnswerBack();
    void oneFailingRejectionStopsNoOther();
    void aLateRetryKeepsTheRestore();
    void oneReadForEachSave();
    void startStoresItFirst();
    void storedOnItsOwnBranch();
};

void TestMg2900RestoreEveryRejection::rejectedInTheSession() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    Version v;
    int sent = 0;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        run(svc, model);
        if (QTest::currentTestFailed()) return;
        const int row = waiting(svc).front();
        const std::string id = svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString();
        v = versionOf(doc, id);
        QVERIFY(!v.id.empty());
        QCOMPARE(promotion(doc, v), std::string());
        sent = model->requests;
        QVERIFY(sent > 0);
        QVERIFY2(svc.rejectRow(row), qPrintable(svc.statusText()));
        QCOMPARE(promotion(doc, v), std::string("ws.promote.rejected"));
        QCOMPARE(versionOf(doc, id).status, std::string("rejected"));
    }
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    const QString head = doc.revisionToken();
    restoreInPanel(doc, v);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(doc.revisionToken(), head);
    QCOMPARE(promotion(doc, v), std::string());
    // A later save of the session, whose row still says rejected, doesn't take the restoration back.
    ComposerSessionService svc(&doc);
    QVERIFY(svc.restoreFromWorkspace());
    QVERIFY(svc.persist().ok());
    QCOMPARE(promotion(doc, v), std::string());
    QCOMPARE(model->requests.load(), sent);
}

void TestMg2900RestoreEveryRejection::rejectedAfterReopening() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        run(svc, model);
        if (QTest::currentTestFailed()) return;
    }
    const int sent = model->requests;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    QVERIFY(svc.restoreFromWorkspace());
    const int row = waiting(svc).front();
    const Version v = versionOf(doc, svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString());
    QVERIFY(!v.id.empty());
    QVERIFY2(svc.rejectRow(row), qPrintable(svc.statusText()));
    QCOMPARE(promotion(doc, v), std::string("ws.promote.rejected"));
    const auto d = orch::candidateDisposition(*doc.workspaceService(), ws::RevisionId::parse(v.id).value());
    QVERIFY(d.ok() && d->history.size() == 1);
    QVERIFY(d->history[0].event.str().rfind("evt_", 0) == 0);  // its own record, not only the session's state
    restoreInPanel(doc, v);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(promotion(doc, v), std::string());
    QCOMPARE(model->requests.load(), sent);
}

// MG-1590's sentence says that a later save keeps the decision: then the rejection is stored too.
void TestMg2900RestoreEveryRejection::rejectedWhileTheSongIsLocked() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    {
        ComposerSessionService svc(&doc);
        run(svc, model);
        if (QTest::currentTestFailed()) return;
    }
    ComposerSessionService svc(&doc);
    QVERIFY(svc.restoreFromWorkspace());
    const int row = waiting(svc).front();
    const Version v = versionOf(doc, svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString());
    QVERIFY(!v.id.empty());
    {
        SongFile lock(dir.path());  // another program holds the song's write lock
        QVERIFY(lock.run("BEGIN IMMEDIATE"));
        QVERIFY(svc.rejectRow(row));
        QVERIFY2(svc.statusText().contains(QStringLiteral("could not be saved (")), qPrintable(svc.statusText()));
    }
    QCOMPARE(promotion(doc, v), std::string());
    QVERIFY(svc.persist().ok());
    QCOMPARE(promotion(doc, v), std::string("ws.promote.rejected"));
    restoreInPanel(doc, v);
}

// Rejected in Candidate decisions while the session still offers it: its Approve is refused, and works after Restore.
void TestMg2900RestoreEveryRejection::rejectedElsewhereIsRefusedInTheSession() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        run(svc, model);
        if (QTest::currentTestFailed()) return;
    }
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    QVERIFY(svc.restoreFromWorkspace());
    const int row = waiting(svc).front();
    const Version v = versionOf(doc, svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString());
    QVERIFY(!v.id.empty());
    const QString head = doc.revisionToken();
    QVERIFY(orch::rejectCandidate(*doc.workspaceService(), ws::processIdGenerator(), {v.id, v.hash}, "", ws::Actor::user(), ws::utcNow()).ok());
    QVERIFY(!svc.approveRow(row));
    QVERIFY2(svc.statusText().contains(QStringLiteral("ws.promote.rejected")), qPrintable(svc.statusText()));
    QCOMPARE(doc.revisionToken(), head);
    restoreInPanel(doc, v);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(svc.approveRow(row), qPrintable(svc.statusText()));
    QVERIFY(doc.revisionToken() != head);
}

// The same while the session that made the change is still open: its next save makes no second draft that would open it again.
void TestMg2900RestoreEveryRejection::rejectedElsewhereWhileItWaits() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    const int row = waiting(svc).front();
    const std::string id = svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString();
    const Version v = versionOf(doc, id);
    QVERIFY(!v.id.empty());
    const QString head = doc.revisionToken();
    const std::size_t branches = doc.workspaceService()->branches().value().size();
    QVERIFY(orch::rejectCandidate(*doc.workspaceService(), ws::processIdGenerator(), {v.id, v.hash}, "", ws::Actor::user(), ws::utcNow()).ok());
    for (int again = 0; again < 2; ++again) {
        QVERIFY(!svc.approveRow(row));
        QVERIFY2(svc.statusText().contains(QStringLiteral("ws.promote.rejected")), qPrintable(svc.statusText()));
        QVERIFY(svc.persist().ok());
        QCOMPARE(versionOf(doc, id).id, v.id);
        QCOMPARE(doc.workspaceService()->branches().value().size(), branches);
    }
    QCOMPARE(doc.revisionToken(), head);
    restoreInPanel(doc, v);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(svc.approveRow(row), qPrintable(svc.statusText()));
    QVERIFY(doc.revisionToken() != head);
}

// The song takes no rejection record: the session is saved all the same and says "rejected", so nothing is lost or open.
void TestMg2900RestoreEveryRejection::aFailingRejectionKeepsNoAnswerBack() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    const int row = waiting(svc).front();
    const std::string id = svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString();
    const Version v = versionOf(doc, id);
    QVERIFY(!v.id.empty());
    SongFile other(dir.path());
    QVERIFY(other.run("CREATE TRIGGER mg2900 BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected' BEGIN SELECT RAISE(ABORT, 'full'); END"));
    QVERIFY(svc.rejectRow(row));
    QCOMPARE(versionOf(doc, id).status, std::string("rejected"));
    QCOMPARE(promotion(doc, v), std::string("ws.promote.rejected"));
    QCOMPARE(svc.unstoredRejections(), 1);
    QVERIFY(other.run("DROP TRIGGER mg2900"));
    QVERIFY(svc.persist().ok());
    QCOMPARE(svc.unstoredRejections(), 0);
    QVERIFY(hasOwnRecord(doc, v));  // the session's state is replaced by the next session
    restoreInPanel(doc, v);
}

// The song takes the record of one rejection never, and the one after it is stored all the same.
void TestMg2900RestoreEveryRejection::oneFailingRejectionStopsNoOther() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    std::vector<Version> versions;
    const auto open = waiting(svc);
    for (int row : {open[0], open[1]}) versions.push_back(versionOf(doc, svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString()));
    SongFile other(dir.path());
    QVERIFY(other.run(("CREATE TRIGGER mg2900 BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected' AND NEW.subject = '" + versions[0].id +
                       "' BEGIN SELECT RAISE(ABORT, 'full'); END").c_str()));
    QVERIFY(svc.rejectRow(open[0]));
    QVERIFY(svc.rejectRow(open[1]));
    QVERIFY(!hasOwnRecord(doc, versions[0]));
    QVERIFY(hasOwnRecord(doc, versions[1]));
    QCOMPARE(svc.unstoredRejections(), 1);
    QVERIFY(other.run("DROP TRIGGER mg2900"));
    QVERIFY(svc.saveUnsavedAnswers());
    QVERIFY(hasOwnRecord(doc, versions[0]));
    QVERIFY2(svc.statusText().contains(QStringLiteral("The rejection that could not be saved before is saved in the song now.")), qPrintable(svc.statusText()));
}

// The person restored the change before the song took the record of its rejection: the restoration is the newer decision.
void TestMg2900RestoreEveryRejection::aLateRetryKeepsTheRestore() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    const int row = waiting(svc).front();
    const Version v = versionOf(doc, svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString());
    SongFile other(dir.path());
    QVERIFY(other.run("CREATE TRIGGER mg2900 BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected' BEGIN SELECT RAISE(ABORT, 'full'); END"));
    QVERIFY(svc.rejectRow(row));
    restoreInPanel(doc, v);
    if (QTest::currentTestFailed()) return;
    QVERIFY(other.run("DROP TRIGGER mg2900"));
    QVERIFY(svc.saveUnsavedAnswers());
    QCOMPARE(svc.unstoredRejections(), 0);
    QVERIFY2(!svc.statusText().contains(QStringLiteral("saved in the song now")) && svc.statusText().contains(QStringLiteral("no longer applies")),
             qPrintable(svc.statusText()));
    QVERIFY(!hasOwnRecord(doc, v));
    QCOMPARE(promotion(doc, v), std::string());
}

// The next session begins with one more try, before it replaces the state that names the rejection.
void TestMg2900RestoreEveryRejection::startStoresItFirst() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    const int row = waiting(svc).front();
    const Version v = versionOf(doc, svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString());
    SongFile other(dir.path());
    QVERIFY(other.run("CREATE TRIGGER mg2900 BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected' BEGIN SELECT RAISE(ABORT, 'full'); END"));
    QVERIFY(svc.rejectRow(row));
    QCOMPARE(svc.unstoredRejections(), 1);
    QVERIFY(other.run("DROP TRIGGER mg2900"));
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), {}), qPrintable(svc.statusText()));  // offline
    QCOMPARE(svc.unstoredRejections(), 0);
    waitIdle(svc);
    QVERIFY(hasOwnRecord(doc, v));
}

// The decisions of the whole song are read once for a save, however many changes wait, and not at all while nothing new is in the song.
void TestMg2900RestoreEveryRejection::oneReadForEachSave() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    QVERIFY(waiting(svc).size() >= 2);
    for (int save = 0; save < 3; ++save) {
        const std::size_t before = svc.rejectionReads();
        QVERIFY(svc.persist().ok());
        QVERIFY2(svc.rejectionReads() <= before + 1, qPrintable(QString::number(svc.rejectionReads() - before)));
    }
}

// MG-4749: a rejection that waits is stored with the next save, at the change of the branch or after it, and the session's state
// stays on its own branch.
void TestMg2900RestoreEveryRejection::storedOnItsOwnBranch() {
    QTemporaryDir dir;
    const auto model = std::make_shared<Counting>();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    run(svc, model);
    if (QTest::currentTestFailed()) return;
    const int row = waiting(svc).front();
    const std::string id = svc.proposalRows()[static_cast<std::size_t>(row)].id.toStdString();
    const Version v = versionOf(doc, id);
    QVERIFY(!v.id.empty());
    QVERIFY(doc.workspaceService()->createBranch("Other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        SongFile lock(dir.path());
        QVERIFY(lock.run("BEGIN IMMEDIATE"));
        QVERIFY(svc.rejectRow(row));
    }
    QCOMPARE(promotion(doc, v), std::string());
    QString why;
    QVERIFY2(doc.switchBranch(QStringLiteral("Other"), nullptr, &why), qPrintable(why));
    QVERIFY(svc.persist().ok());
    QCOMPARE(promotion(doc, v), std::string("ws.promote.rejected"));
    QCOMPARE(versionOf(doc, id).status, std::string());  // the branch shown got nothing of the session
    QVERIFY2(doc.switchBranch(QStringLiteral("main"), nullptr, &why), qPrintable(why));
    QCOMPARE(versionOf(doc, id).status, std::string("rejected"));
}

MG_QTEST_MAIN(test_mg2900_restore_every_rejection, TestMg2900RestoreEveryRejection)
#include "test_mg2900_restore_every_rejection.moc"
