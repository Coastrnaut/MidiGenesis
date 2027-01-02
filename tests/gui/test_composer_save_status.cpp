// MG-1590: every composer session status matches the real outcome, so a failed save never shows saved. A session runs
// offline on a real song folder; after a restore, a second connection holds the song database's write lock while the
// musician rejects a change: the status names the failure code and claims no save. With the lock released the next
// decision says it is saved in the song. A cancel whose save fails keeps the not-saved note. No provider is contacted.
#include "mg_test_main.h"
#include <QDir>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Save status\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning() && !s.endNotToldYet(), 60000);
    QCoreApplication::processEvents();
}
std::vector<int> approvable(const ComposerSessionService& s) {
    std::vector<int> out;
    const auto rows = s.proposalRows();
    for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        if (rows[static_cast<std::size_t>(i)].approvable) out.push_back(i);
    return out;
}
bool claimsSaved(const QString& s) {
    return s.contains(QStringLiteral("saved in the song")) || s.contains(QStringLiteral("is saved"));
}
// Holds the song database's write lock from a second connection while alive.
struct WriteLock {
    QString name;
    explicit WriteLock(const QString& folder, const char* conn) : name(QString::fromLatin1(conn)) {
        QSqlDatabase other = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        other.setDatabaseName(QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
        ok = other.open() && QSqlQuery(other).exec(QStringLiteral("BEGIN IMMEDIATE"));
    }
    ~WriteLock() {
        {
            QSqlDatabase other = QSqlDatabase::database(name, false);
            if (other.isOpen()) {
                QSqlQuery(other).exec(QStringLiteral("ROLLBACK"));
                other.close();
            }
        }
        QSqlDatabase::removeDatabase(name);
    }
    bool ok = false;
};
}  // namespace

class TestComposerSaveStatus : public QObject {
    Q_OBJECT
private slots:
    void restoredDecisionStatusMatchesSave();
    void aRecordWithoutRoomSaysWhatHelps();
    void cancelKeepsNotSavedNote();
};

void TestComposerSaveStatus::restoredDecisionStatusMatchesSave() {
    QTemporaryDir dir;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(svc.startFromPlan({}));
        waitIdle(svc);
        if (svc.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
            const auto rows = approvable(svc);
            QVERIFY(!rows.empty());
            QVERIFY(svc.approveRow(rows.front()));
            waitIdle(svc);
        }
        QVERIFY2(approvable(svc).size() >= 2, "fixture staged fewer than two changes");
    }
    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    QVERIFY(svc2.restoreFromWorkspace());
    auto rows = approvable(svc2);
    QVERIFY(rows.size() >= 2);
    {
        WriteLock lock(dir.path(), "mg_save_status_lock");
        QVERIFY(lock.ok);
        QVERIFY(svc2.rejectRow(rows.front()));
        const QString st = svc2.statusText();
        QVERIFY2(!claimsSaved(st), qPrintable(st));
        QVERIFY2(st.contains(QStringLiteral("could not be saved (")), qPrintable(st));
        QVERIFY2(st.contains(QStringLiteral("Retry the save")), qPrintable(st));
    }
    rows = approvable(svc2);
    QVERIFY(!rows.empty());
    QVERIFY(svc2.rejectRow(rows.front()));
    QVERIFY2(svc2.statusText().endsWith(QStringLiteral("The decision is saved in the song.")), qPrintable(svc2.statusText()));
}

// MG-5018: the other texts of the branch leave no room for the record of the run.
void TestComposerSaveStatus::aRecordWithoutRoomSaysWhatHelps() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(svc.startFromPlan({}));
    waitIdle(svc);
    QVERIFY(doc.saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QStringLiteral("{}")).ok());
    const int most = static_cast<int>(ws::kMaxDraftTextBytes);
    for (int i = 1; i <= 3; ++i) QVERIFY(doc.saveDraft(QStringLiteral("full.%1").arg(i), QString(most, QLatin1Char('x'))).ok());
    QVERIFY(doc.saveDraft(QStringLiteral("full.4"), QString(most - 500, QLatin1Char('x'))).ok());
    svc.cancel();
    const QString st = svc.statusText();
    QVERIFY2(st.contains(QStringLiteral("(session not saved: the texts of this branch would need more than 4 MiB")) && st.contains(QStringLiteral("shorten one of them")),
             qPrintable(st));
}

void TestComposerSaveStatus::cancelKeepsNotSavedNote() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(svc.startFromPlan({}));
    waitIdle(svc);
    WriteLock lock(dir.path(), "mg_save_status_lock2");
    QVERIFY(lock.ok);
    svc.cancel();
    const QString st = svc.statusText();
    QVERIFY2(st.startsWith(QStringLiteral("Cancelled")), qPrintable(st));
    // MG-4743: the reason in words, then the code.
    QVERIFY2(QRegularExpression(QStringLiteral("\\(session not saved: [^\\[]*[a-z]+ [a-z]+[^\\[]* \\[ws\\.")).match(st).hasMatch(), qPrintable(st));
    QVERIFY2(!claimsSaved(st), qPrintable(st));
}

MG_QTEST_MAIN(test_composer_save_status, TestComposerSaveStatus)
#include "test_composer_save_status.moc"
