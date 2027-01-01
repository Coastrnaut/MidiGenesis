// MG-4903, the person's way (gate tier): an answer of Claude Code is kept, the studio starts again, and Tools > Claude Code replies... names it
// and copies its text. Stand-in program, synthetic files and temporary folders only.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <memory>

#include "ai_connection_wiring.h"
#include "ai_verb_panel.h"
#include "claude_cli_test_util.h"
#include "cli_kept_replies_dialog.h"
#include "cli_send_preview.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::gui;
namespace cli = mg::test::cli;

namespace {
class NoCredentials : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "none (test)"; }
};

MainWindow::Options options(const QString& dir, bool withSong) {
    const QDir d(dir);
    d.mkpath("app");
    d.mkpath("songs");
    d.mkpath("share");
    MainWindow::Options o;
    o.settingsFile = d.filePath("app/settings.ini");
    o.journalPath = d.filePath("app/recovery.mgj");
    o.libraryPath = d.filePath("app/library.sqlite");
    o.extensionDir = d.filePath("app/extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.credentialStore = std::make_shared<NoCredentials>();
    if (withSong) o.workspaceDir = d.filePath("songs/song.mgworkspace");
    return o;
}

QString routeFolder(const QString& dir) { return QDir(dir).filePath("app/claude-cli"); }
QString providerFolder(const QString& dir, const QString& song) { return routeFolder(dir) + "/projects/" + song + "/provider/claude-cli/"; }

void put(const QString& file, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(file).absolutePath());
    QFile f(file);
    QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
}

// An answer with its record, as the route leaves them.
void keepAnswer(const QString& dir, const QString& song, const QByteArray& text) {
    put(providerFolder(dir, song) + "replies/call-1.txt", text);
    put(providerFolder(dir, song) + "calls.jsonl",
        R"({"call_number":1,"verb":"ask","model":"claude-opus-5-5","started_at":"2026-12-24T18:02:11Z","failure_code":"","reply_path":"replies/call-1.txt"})"
        "\n");
}

// Every file below the route's folder with its bytes and its time.
QMap<QString, QPair<QByteArray, QDateTime>> filesOf(const QString& dir) {
    QMap<QString, QPair<QByteArray, QDateTime>> all;
    for (QDirIterator it(routeFolder(dir), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
        const QString file = it.next();
        all[file] = {cli::readAll(file), QFileInfo(file).lastModified()};
    }
    return all;
}

// The window behind Tools > Claude Code replies...
struct Replies {
    CliKeptRepliesDialog* d = nullptr;
    explicit Replies(MainWindow& w) {
        auto* a = w.findChild<QAction*>(QStringLiteral("actionCliKeptReplies"));
        if (a && a->isEnabled()) a->trigger();
        for (auto* found : w.findChildren<CliKeptRepliesDialog*>())
            if (found->isVisible()) d = found;
    }
    QListWidget* list() const { return d->findChild<QListWidget*>("cliKeptRepliesList"); }
    QString note() const { return d->findChild<QLabel*>("cliKeptRepliesNote")->text(); }
    QString place() const { return d->findChild<QLabel*>("cliKeptRepliesPlace")->text(); }
    QString shown() const { return d->findChild<QPlainTextEdit*>("cliKeptRepliesText")->toPlainText(); }
    QPushButton* copy() const { return d->findChild<QPushButton*>("cliKeptRepliesCopy"); }
};

// Says yes to the consent and presses Send in the preview.
struct Person {
    QTimer timer;
    Person() {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, &timer, [] {
            QWidget* front = QApplication::activeModalWidget();
            if (!front || front->property("mg4903").toBool()) return;
            if (auto* box = qobject_cast<QMessageBox*>(front)) {
                front->setProperty("mg4903", true);
                for (QAbstractButton* b : box->buttons())
                    if (b->text() == QStringLiteral("Allow")) return b->click();
                if (box->defaultButton()) box->defaultButton()->click();
            } else if (auto* dlg = qobject_cast<CliSendPreviewDialog*>(front)) {
                front->setProperty("mg4903", true);
                dlg->findChild<QDoubleSpinBox*>("cliPreviewFiveHour")->setValue(10);
                dlg->findChild<QDoubleSpinBox*>("cliPreviewWeekly")->setValue(10);
                dlg->findChild<QPushButton*>("cliPreviewUseReadings")->click();
                QTimer::singleShot(0, dlg->findChild<QPushButton*>("cliPreviewSend"), &QPushButton::click);
            }
        });
        timer.start();
    }
};

// One studio that asks the stand-in for a song and gets its answer.
void sendOnce(const QString& dir, QString* song) {
    MainWindow w(options(dir, true));
    w.show();
    auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    QVERIFY(wiring);
    auto route = wiring->cliRoute();
    QVERIFY(route && route->choose(true).ok());
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";
    QVERIFY(route->setSettings(s).ok());
    route->setUsageShareFolder(QDir(dir).filePath("share"));
    qt::CliProgram p;
    p.program = cli::fakeProgram();
    p.prefixArgs = {cli::fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = true;
    p.environmentSource = cli::cleanEnvironment;
    p.helpStoreDir = QDir(dir).filePath("help");
    p.extraEnv = {{"FAKE_CLAUDE_FIXTURE", cli::fixture("success.jsonl").toStdString()}, {"FAKE_CLAUDE_COUNT", QDir(dir).filePath("starts.txt").toStdString()}};
    p.timeoutMs = 120000;
    p.idleTimeoutMs = 60000;
    route->setProgram(p);
    const ws::WorkspaceService* service = w.document()->workspaceService();
    QVERIFY(service);
    *song = QString::fromStdString(service->info().id.str());
    Person person;
    AiVerbPanel panel(*w.document()->workspaceService(), "main");
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    QVERIFY2(panel.confirmSend(), qPrintable(panel.statusText()));
    const QString record = providerFolder(dir, *song) + "calls.jsonl";
    QTRY_VERIFY_WITH_TIMEOUT(cli::readAll(record).contains("reply_path"), 120000);
    QTRY_VERIFY_WITH_TIMEOUT(!route->sending(), 30000);
    QTest::qWait(300);
}
}  // namespace

class TestCliKeptReplies : public QObject {
    Q_OBJECT
private slots:
    // US1-1, US1-2, SC-001
    void answerIsFoundAfterARestart() {
        QTemporaryDir t;
        QString song;
        sendOnce(t.path(), &song);
        if (QTest::currentTestFailed()) return;
        const QByteArray starts = cli::readAll(t.filePath("starts.txt"));
        MainWindow again(options(t.path(), true));
        again.show();
        Replies r(again);
        QVERIFY(r.d);
        QCOMPARE(r.list()->count(), 1);
        const QString entry = r.list()->item(0)->text();
        QVERIFY2(entry.endsWith(QStringLiteral(", Create, claude-opus-5-5, call 1, this song: whole answer")), qPrintable(entry));
        r.list()->setCurrentRow(0);
        QCOMPARE(r.shown(), QStringLiteral("Fake plan text for tests."));
        QVERIFY2(r.place().startsWith(QStringLiteral("File: ")) && r.place().endsWith(QStringLiteral("call-1.txt")), qPrintable(r.place()));
        QCOMPARE(cli::readAll(t.filePath("starts.txt")), starts);  // nothing was started for it
    }
    // US2-6: another model answered, or none was reported. The menu's letter isn't the one of the command palette.
    void bothModelsAreNamed() {
        QTemporaryDir t;
        const QString folder = providerFolder(t.path(), "song-of-yesterday");
        put(folder + "replies/call-1.txt", "one");
        put(folder + "replies/call-2.txt", "two");
        put(folder + "calls.jsonl",
            R"({"call_number":1,"verb":"ask","model":"claude-opus-5-5","model_served":"other-model","started_at":"2026-12-24T18:02:11Z","failure_code":"","reply_path":"replies/call-1.txt"})"
            "\n"
            R"({"call_number":2,"verb":"ask","model":"claude-opus-5-5","model_served":"","started_at":"2026-12-24T18:02:12Z","failure_code":"","reply_path":"replies/call-2.txt"})"
            "\n");
        MainWindow w(options(t.path(), false));
        w.show();
        Replies r(w);
        QVERIFY(r.d);
        QCOMPARE(r.list()->count(), 2);
        QVERIFY(r.list()->item(0)->text().contains(QStringLiteral(", model not reported (asked for claude-opus-5-5), call 2, ")));
        QVERIFY(r.list()->item(1)->text().contains(QStringLiteral(", other-model (asked for claude-opus-5-5), call 1, ")));
        r.d->reject();
        QCOMPARE(w.findChild<QAction*>("actionCliKeptReplies")->text(), QStringLiteral("&Claude Code replies..."));
    }
    // US1-2, US1-3, US1-5, SC-003, SC-004: no song is open; the text keeps its line ends and its spaces.
    void otherSongsAreListedAndNothingChanges() {
        QTemporaryDir t;
        const QByteArray text = "  first line\r\nsecond \xC3\xA9 line\n\n";
        keepAnswer(t.path(), "song-of-yesterday", text);
        put(providerFolder(t.path(), "studio-song") + "replies/call-1.txt", "asked without a song");
        put(providerFolder(t.path(), "studio-song") + "intents.jsonl", "");
        MainWindow w(options(t.path(), false));
        w.show();
        const auto before = filesOf(t.path());
        {
            Replies r(w);
            QVERIFY(r.d);
            QCOMPARE(r.list()->count(), 2);
            QVERIFY(r.note().contains(QStringLiteral("Nothing is sent from here.")));
            int other = -1, none = -1;
            for (int i = 0; i < 2; ++i) {
                const QString e = r.list()->item(i)->text();
                if (e.endsWith(QStringLiteral(", Ask, claude-opus-5-5, call 1, another song: whole answer"))) other = i;
                if (e.endsWith(QStringLiteral(", call 1, no saved song: answer, no record of the call"))) none = i;
            }
            QVERIFY2(other >= 0 && none >= 0, qPrintable(r.list()->item(0)->text() + '\n' + r.list()->item(1)->text()));
            QVERIFY(!r.copy()->isEnabled());
            r.list()->setCurrentRow(other);
            QVERIFY(r.copy()->isEnabled());
            r.copy()->click();
            QCOMPARE(QApplication::clipboard()->text().toUtf8(), text);
            r.list()->setCurrentRow(none);
            QCOMPARE(r.shown(), QStringLiteral("asked without a song"));
            r.d->reject();
        }
        QTest::qWait(100);
        QCOMPARE(filesOf(t.path()), before);
    }
    // An answer of the window New song with AI belongs to the song that was stored from it.
    void answerOfTheNewSongWindowIsThisSongs() {
        QTemporaryDir t;
        MainWindow w(options(t.path(), true));
        w.show();
        const ws::WorkspaceService* open = w.document()->workspaceService();
        QVERIFY(open);
        keepAnswer(t.path(), "id-of-the-window", "a song");
        keepAnswer(t.path(), "id-of-another-window", "a song");
        put(providerFolder(t.path(), "id-of-the-window") + "started.jsonl",
            "{\"event\":\"song_stored\",\"id\":\"\",\"song\":\"" + QByteArray::fromStdString(open->info().id.str()) + "\"}\n");
        Replies r(w);
        QVERIFY(r.d);
        QCOMPARE(r.list()->count(), 2);
        int mine = 0;
        for (int i = 0; i < 2; ++i) mine += r.list()->item(i)->text().contains(QStringLiteral(", this song: ")) ? 1 : 0;
        QCOMPARE(mine, 1);
    }
    // US1-4, US3-2
    void emptyListSaysWhy() {
        QTemporaryDir t;
        MainWindow w(options(t.path(), false));
        w.show();
        {
            Replies r(w);
            QVERIFY(r.d);
            QCOMPARE(r.list()->count(), 0);
            QCOMPARE(r.note(), QStringLiteral("No answers of Claude Code are kept on this computer."));
            r.d->reject();
        }
        put(providerFolder(t.path(), "song-a") + "replies", "a file where a folder belongs");
        Replies r(w);
        QVERIFY(r.d);
        QCOMPARE(r.note(), QStringLiteral("A folder can't be read. The list may be incomplete."));
    }
    // US2-3, US3-1, US3-3
    void partsAndTroubleAreNamed() {
        QTemporaryDir t;
        put(providerFolder(t.path(), "song-a") + "replies/call-1.stream.jsonl",
            R"({"type":"assistant","message":{"model":"claude-opus-5-5","content":[{"type":"text","text":"half an answer"}]}})"
            "\n");
        put(providerFolder(t.path(), "song-b") + "replies/call-2.stream.jsonl", "{\"type\":\"system\"}\n");
        put(providerFolder(t.path(), "song-c") + "replies/call-3.txt", "gone soon");
        put(providerFolder(t.path(), "song-c") + "calls.jsonl", "{\"call_number\":3,\n");
        MainWindow w(options(t.path(), false));
        w.show();
        Replies r(w);
        QVERIFY(r.d);
        QCOMPARE(r.list()->count(), 3);
        QVERIFY(r.note().contains(QStringLiteral("Some records can't be read.")));
        const auto choose = [&](const QString& call) {
            for (int i = 0; i < r.list()->count(); ++i)
                if (r.list()->item(i)->text().contains(call)) r.list()->setCurrentRow(i);
        };
        choose("call 1,");
        QVERIFY2(r.place().startsWith(QStringLiteral("This request failed or was stopped. This is the text that arrived.")), qPrintable(r.place()));
        QCOMPARE(r.shown(), QStringLiteral("half an answer"));
        choose("call 2,");
        QVERIFY2(r.place().contains(QStringLiteral("holds no text of an answer")), qPrintable(r.place()));
        QVERIFY(!r.copy()->isEnabled());
        QVERIFY(QFile::remove(providerFolder(t.path(), "song-c") + "replies/call-3.txt"));
        choose("call 3,");
        QVERIFY2(r.place().startsWith(QStringLiteral("This file can't be read: ")) && r.place().endsWith(QStringLiteral("call-3.txt")), qPrintable(r.place()));
        QVERIFY(r.shown().isEmpty() && !r.copy()->isEnabled());
    }
};

MG_QTEST_MAIN(test_cli_kept_replies, TestCliKeptReplies)
#include "test_cli_kept_replies.moc"
