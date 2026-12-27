// Group 19 (studio window) end-to-end journey, offscreen, on the person's way through the studio window's own buttons.
//   1. Provider studio > Check status with a song open (MG-4287): the last-check line reports the check, and the song's cost
//      record holds exactly one completed entry for it (role status_check, the reported tokens and cost).
//   2. The studio that booked the check is a separate process, killed (TerminateProcess) right after the stored step.
//   3. A new studio window opens the same song folder: the entry is there once (nothing written twice, nothing older written
//      back), nothing is sent on reopening, and the Cost and tokens view says that batch requests are counted elsewhere.
//   4. In that window an oversized view (257 hidden tracks) is refused with the view message (MG-1620) and the song still
//      saves its next change.
// Invented keys, a MOCK adapter behind the window's real provider chain and a stand-in on 127.0.0.1; nothing reaches a
// provider. The child is started only by journeyAfterKill and fails if it is not killed.
#include "mg_test_main.h"
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QStatusBar>
#include <QTabWidget>

#include "../support/studio_accounts.h"
#include "document.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/view_session.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
std::vector<ws::ProviderAttemptRecord> recordOf(const QString& database, const std::string& period) {
    auto store = ws::SqliteWorkspaceStore::open(database.toStdString(), ws::SqliteOptions{});
    if (!store.ok()) return {};
    ws::ProviderBudgetLedger ledger(*store.value());
    auto rows = ledger.attempts(period);
    return rows.ok() ? rows.value() : std::vector<ws::ProviderAttemptRecord>{};
}
std::size_t historyOf(const QString& songDir) {
    ws::SqliteOptions o;
    o.readOnly = true;
    auto store = ws::SqliteWorkspaceStore::open((songDir + "/" + ws::kDatabaseFileName).toStdString(), o);
    if (!store.ok()) return 0;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return 0;
    auto h = svc->history("main", ws::kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}
void settle() {
    for (int i = 0; i < 8; ++i) QCoreApplication::processEvents();
}
}  // namespace

class TestGroup19StudioJourney : public QObject {
    Q_OBJECT
private slots:
    void journeyAfterKill();
    void childBooksThenWaits();
};

void TestGroup19StudioJourney::journeyAfterKill() {
    QTemporaryDir t;
    QVERIFY(t.isValid());
    const QString ready = QDir(t.path()).filePath("child-booked.txt");
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_G19_JOURNEY_CHILD_DIR"), t.path());
    // The killed child can't remove its own folder, so it makes it inside this test's folder, which is removed at the end.
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(t.path()));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_group19_studio_journey"), QStringLiteral("childBooksThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 240000);
    QVERIFY2(QFile::exists(ready), "the child studio ended before it booked the status check");
    child.kill();  // TerminateProcess: no Save, no close, no destructor
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(child.exitStatus() == QProcess::CrashExit || child.exitCode() != 0, "the child studio was not killed");
    QFile f(ready);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    QVERIFY(lines.size() >= 3);
    const QString dir = lines[0], period = lines[1];
    const QString songDir = QDir(dir).filePath("song.mgworkspace");
    const QString database = songDir + "/" + QString::fromLatin1(ws::kDatabaseFileName);
    QVERIFY2(QFileInfo(dir).canonicalPath() == QFileInfo(t.path()).canonicalFilePath(), qPrintable(dir));

    // What the killed studio stored: one completed entry for the check.
    auto booked = recordOf(database, period.toStdString());
    QCOMPARE(booked.size(), std::size_t(1));
    QVERIFY(booked[0].state == ws::AttemptState::Completed);
    QCOMPARE(booked[0].role, std::string("status_check"));
    QCOMPARE(booked[0].inputTokens.value_or(-1), std::int64_t(1000));

    // 3. A new studio window opens the same song: nothing is sent, nothing is booked again.
    NoWayOut noWayOut;
    MockRequests requests;
    auto keys = std::make_shared<AccountStore>();
    keys->items[QString::fromLatin1(mg::qt::kClaudeCredentialTarget)] = keyOf(kStored);
    MainWindow::Options o;
    o.settingsFile = QDir(dir).filePath("settings.ini");
    o.journalPath = QDir(dir).filePath("recovery.mgj");
    o.libraryPath = QDir(dir).filePath("library.sqlite");
    o.extensionDir = QDir(dir).filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = songDir;
    o.credentialStore = keys;
    MainWindow w(o);
    w.providerFactory().setAdapterBuilder([&requests](const mg::qt::AdapterSpec& s) -> std::unique_ptr<mg::ai::ModelProvider> {
        return std::make_unique<MockRequests::Adapter>(requests, s);
    });
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTest::qWait(1500);
    settle();
    QVERIFY(w.document()->attached());
    QCOMPARE(requests.count(), 0);  // nothing is sent again on reopening
    QCOMPARE(recordOf(database, period.toStdString()).size(), std::size_t(1));  // the booked entry once, unchanged
    QCOMPARE(recordOf(database, w.spendPeriod().toStdString()).size(), std::size_t(0));
    // The Cost and tokens view says what it does not include (MG-4287 FR-006).
    auto* shell = w.studioShell();
    QVERIFY(shell);
    (void)shell->setLevel(mg::shell::Level::Professional);
    QVERIFY(shell->openCataloguePanel(QStringLiteral("tab:dockComposer/cost_tokens")));
    settle();
    auto* tabs = w.findChild<QTabWidget*>("composerTabs");
    QVERIFY(tabs && tabs->currentWidget());
    auto* costNote = tabs->currentWidget()->findChild<QLabel*>("costNote");
    QVERIFY(costNote);
    QVERIFY2(costNote->text().contains("Batch requests") && costNote->text().contains("not included"), qPrintable(costNote->text()));

    // 4. An oversized view is refused with the view message; the song still saves its next change (MG-1620).
    Composition c;
    c.title = "Journey";
    for (int i = 0; i < 258; ++i) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "T" + std::to_string(i + 1);
        tr.channel = i % 16;
        tr.notes.push_back({c.allocateId(), Tick(i % 8) * 480, 240, 48 + (i % 24), 90});
        c.tracks.push_back(tr);
    }
    w.document()->setComposition(c, "journey tracks");
    (void)w.document()->revisionToken();
    settle();
    const std::size_t versions = historyOf(songDir);
    shell::ViewSession wide = shell->captureViewSession();
    wide.hiddenTracks.clear();
    for (int i = 0; i < 257; ++i) wide.hiddenTracks.push_back(w.document()->comp().tracks[std::size_t(i)].id);
    w.statusBar()->clearMessage();  // before the change: the message comes once, from the shell's own timer or from the save below
    shell->applyViewSession(wide);
    settle();
    QVERIFY(!shell->saveViewSession());
    QCOMPARE(w.statusBar()->currentMessage(),
             QStringLiteral("The view of this song was not saved (shell.view.too_large); the song itself is not affected."));
    Composition c2 = w.document()->comp();
    c2.tracks[0].notes.push_back({c2.allocateId(), Tick(6) * 480, 240, 72, 90});
    w.document()->setComposition(c2, "one more note");
    (void)w.document()->revisionToken();
    settle();
    QCOMPARE(historyOf(songDir), versions + 1);
    QCOMPARE(requests.count(), 0);
    w.close();
}

// Child side of journeyAfterKill: books one status check, says so, then waits to be killed.
void TestGroup19StudioJourney::childBooksThenWaits() {
    const QString out = qEnvironmentVariable("MG_G19_JOURNEY_CHILD_DIR");
    if (out.isEmpty()) QSKIP("started only by journeyAfterKill");
    StudioWindow s;  // the kill comes before its destructor, so the folder stays for the parent
    Start how;
    how.way = Way::Claude;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    auto* studio = s.w->providerStudio();
    studio->findChild<QPushButton*>("studioCheck")->click();
    const QString said = studio->findChild<QLabel*>("studioLastCheck")->text();
    QVERIFY2(s.requests.count() == 1, qPrintable(said));
    QVERIFY2(!said.isEmpty(), "the last-check line shows the check");
    const auto record = s.songRecord();
    QCOMPARE(record.size(), std::size_t(1));
    QSaveFile f(QDir(out).filePath("child-booked.txt"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((s.d.path() + "\n" + s.w->spendPeriod() + "\n" + said + "\n").toUtf8());
    QVERIFY(f.commit());
    QTest::qWait(240000);
    QFAIL("the child studio was not killed");
}

MG_QTEST_MAIN(test_group19_studio_journey, TestGroup19StudioJourney)
#include "test_group19_studio_journey.moc"
