// MG-2900: a change rejected in the composer session is listed as rejected in Candidate decisions, and Restore opens it again.
// The real session service, song folder and decisions panel, offscreen. The provider is an in-process stand-in that counts its
// requests; nothing uses a network.
#include "mg_test_main.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <memory>

#include "candidate_decisions_panel.h"
#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Restore\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

class Counting final : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++requests;
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.text = R"({"commentary":"Scripted answer."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::atomic<int> requests{0};
};

void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning(), 60000);
    QCoreApplication::processEvents();
}

std::vector<int> waiting(const ComposerSessionService& s) {
    std::vector<int> out;
    const auto rows = s.proposalRows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].approvable) out.push_back(static_cast<int>(i));
    return out;
}

// The stored version of a row, from the session state in the song.
struct Version {
    std::string id, hash, status;
};
Version versionOf(StudioDocument& doc, const std::string& proposal) {
    const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
    if (!text) return {};
    auto r = ws::parseSessionRecord(text->toStdString());
    if (!r.ok()) return {};
    for (const auto& p : r->proposals)
        if (p.id == proposal && p.candidateRevision) return {p.candidateRevision->str(), p.candidateHash, p.status};
    return {};
}

std::string promotion(StudioDocument& doc, const Version& v) {
    auto staged = ws::stagePromotion(*doc.workspaceService(), "main", v.id, v.hash);
    return staged.ok() ? std::string() : staged.error().code;
}

// Runs a session until changes wait for approval (the plan, when it waits, is approved).
void run(ComposerSessionService& svc, const std::shared_ptr<Counting>& model) {
    svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, model), qPrintable(svc.statusText()));
    waitIdle(svc);
    if (svc.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
        QVERIFY(!waiting(svc).empty());
        QVERIFY(svc.approveRow(waiting(svc).front()));
        waitIdle(svc);
    }
    QVERIFY(svc.persist().ok());
    QVERIFY2(waiting(svc).size() >= 2, "the session staged fewer than two changes");
}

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

struct WriteLock {  // another program holds the song's write lock while this is alive
    explicit WriteLock(const QString& folder) {
        QSqlDatabase other = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg2900_lock"));
        other.setDatabaseName(QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
        ok = other.open() && QSqlQuery(other).exec(QStringLiteral("BEGIN IMMEDIATE"));
    }
    ~WriteLock() {
        {
            QSqlDatabase other = QSqlDatabase::database(QStringLiteral("mg2900_lock"), false);
            QSqlQuery(other).exec(QStringLiteral("ROLLBACK"));
            other.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg2900_lock"));
    }
    bool ok = false;
};
}  // namespace

class TestMg2900RestoreEveryRejection : public QObject {
    Q_OBJECT
private slots:
    void rejectedInTheSession();
    void rejectedAfterReopening();
    void rejectedWhileTheSongIsLocked();
    void rejectedElsewhereIsRefusedInTheSession();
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
        WriteLock lock(dir.path());
        QVERIFY(lock.ok);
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

MG_QTEST_MAIN(test_mg2900_restore_every_rejection, TestMg2900RestoreEveryRejection)
#include "test_mg2900_restore_every_rejection.moc"
