// MG-4878: a request of the composer session to a model on this computer, from a song without a song folder, is entered in MG-5309's
// record before it goes; when the studio then ends without closing, the next start says that an answer may have been lost. The person's
// way: the studio window offscreen (tests/support/studio_accounts.h), a MOCK behind the window's real provider chain. The end by force is
// real: a second process of this test is killed. Every file lies in the test's own temporary folder; nothing reaches a provider.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QFile>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QStatusBar>
#include <QThread>
#include <QTimer>
#include <QtTest>

#include <memory>

#include "../support/studio_accounts.h"
#include "midigenesis/workspace/private_present.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
const char* kChildDir = "MG_4878_CHILD_DIR";
const std::string kOldPeriod = "studio 2026-12-27 10:00:00.000Z 0123456789ab";  // of a window that has ended

Start localModel(const QString& install = {}) {
    Start how;
    how.way = Way::Local;
    how.workspace = false;
    how.install = install;
    return how;
}
Start started(Start how) {  // as the program starts for a person
    how.launch = Start::Launch::Person;
    return how;
}
void put(const QString& path, const QByteArray& bytes) {
    QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile f(path);
    QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(path));
    QCOMPARE(f.write(bytes), bytes.size());
}
void letItStart() { QTest::qWait(400); }  // what launch() shows comes from a timer

QString recordOf(const QString& install) { return QDir(install).filePath("compose-calls/calls.sqlite"); }
std::vector<ws::ProviderAttemptRecord> rowsOf(const QString& install) {
    std::vector<ws::ProviderAttemptRecord> all;
    if (!QFileInfo::exists(recordOf(install))) return all;
    ws::SqliteOptions o;
    o.readOnly = true;
    auto s = ws::SqliteWorkspaceStore::open(recordOf(install).toStdString(), o);
    if (!s.ok()) return all;
    auto rd = s.value()->read();
    if (!rd.ok()) return all;
    auto periods = rd.value()->sessionBudgets();
    if (!periods.ok()) return all;
    for (const auto& p : periods.value())
        if (auto a = rd.value()->providerAttempts(p.id); a.ok()) all.insert(all.end(), a->begin(), a->end());
    return all;
}

// Notes every box and answers it: with the button of this text, else by closing it.
class Person : public QObject {
public:
    explicit Person(QString button = {}) : button_(std::move(button)) {
        connect(&timer_, &QTimer::timeout, this, [this] { look(); });
        timer_.start(20);
    }
    QStringList titles, texts;
    QString button_;
    QStringList about(const QString& word) const { return texts.filter(word); }

private:
    void look() {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box || !box->isVisible() || box->property("mgSeen").toBool()) return;
        box->setProperty("mgSeen", true);
        titles << box->windowTitle();
        texts << box->text();
        QTimer::singleShot(0, box, [this, box] {
            for (auto* b : box->buttons())
                if (!button_.isEmpty() && b->text().remove(QLatin1Char('&')) == button_) return b->click();
            box->close();
        });
    }
    QTimer timer_;
};
const QString kLost = QStringLiteral("may have been lost");

int waiting(StudioWindow& s) { return s.w->composerSession()->service()->unsavedAnswers(); }
void rejectAll(StudioWindow& s) {
    auto* session = s.w->composerSession()->service();
    for (int i = 0; i < 20 && waiting(s) > 0; ++i) {
        const auto rows = session->proposalRows();
        for (int row = 0; row < int(rows.size()); ++row)
            if (rows[std::size_t(row)].approvable) {
                QVERIFY2(session->rejectRow(row), qPrintable(session->statusText()));
                break;
            }
    }
    QCOMPARE(waiting(s), 0);
}

// A studio in a process of its own that is ended by force once it has written ready.txt.
void endByForce(const QString& dir, const char* slot) {
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromLatin1(kChildDir), dir);
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(dir));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4878_local_requests"), QString::fromLatin1(slot)});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    const QString ready = QDir(dir).filePath("ready.txt");
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 240000);
    const bool there = QFile::exists(ready) && child.state() != QProcess::NotRunning;
    child.kill();
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(there, "the child ended before it was ready");
}
void waitToBeKilled(const QString& dir) {
    put(QDir(dir).filePath("ready.txt"), "ready");
    for (int i = 0; i < 24000; ++i) QThread::msleep(10);
}
}  // namespace

class TestMg4878LocalRequests : public QObject {
    Q_OBJECT
private slots:
    // US1-1, US1-3: an answer waited for a decision.
    void endedWithAnUndecidedAnswer() {
        QTemporaryDir t;
        endByForce(t.path(), "childWithAnAnswer");
        if (QTest::currentTestFailed()) return;
        QCOMPARE(rowsOf(t.path()).size(), std::size_t(1));
        Person person;
        for (int start = 0; start < 2; ++start) {
            StudioWindow s;
            s.open(started(localModel(t.path())));
            if (QTest::currentTestFailed()) return;
            letItStart();
            const QStringList said = person.about(kLost);
            QCOMPARE(said.size(), 1);  // at the first start only
            static const QRegularExpression words(
                R"(^MidiGenesis ended before you had decided about an answer of the model on this computer, so the answer may have been lost: )"
                R"(claude-test-model, asked \d{4}-\d\d-\d\d \d\d:\d\d UTC\. .*It cost nothing, and nothing is sent again\.$)");
            QVERIFY2(words.match(said[0]).hasMatch(), qPrintable(said[0]));
            QVERIFY(person.titles.contains("Model on this computer"));
            QCOMPARE(s.requests.count(), 0);
        }
    }
    // US1-2: the request was on its way.
    void endedDuringTheRequest() {
        QTemporaryDir t;
        endByForce(t.path(), "childDuringTheRequest");
        if (QTest::currentTestFailed()) return;
        Person person;
        StudioWindow s;
        s.open(started(localModel(t.path())));
        if (QTest::currentTestFailed()) return;
        letItStart();
        QCOMPARE(person.about(kLost).size(), 1);
        QVERIFY2(!person.texts.join(' ').contains("billed"), qPrintable(person.texts.join('\n')));
        QCOMPARE(s.requests.count(), 0);
    }
    // US1-4
    void decidedAnswersAreNotNamed() {
        QTemporaryDir t;
        endByForce(t.path(), "childWithADecidedAnswer");
        if (QTest::currentTestFailed()) return;
        QCOMPARE(rowsOf(t.path()).size(), std::size_t(1));
        Person person;
        StudioWindow s;
        s.open(started(localModel(t.path())));
        if (QTest::currentTestFailed()) return;
        letItStart();
        QCOMPARE(person.about(kLost), QStringList());
    }
    // US1-5
    void noNoticeAfterANormalEnd() {
        QTemporaryDir t;
        Person person;
        for (int start = 0; start < 2; ++start) {
            StudioWindow s;
            s.open(started(localModel(t.path())));
            if (QTest::currentTestFailed()) return;
            letItStart();
            if (start == 0) s.runSession();
            if (QTest::currentTestFailed()) return;
            s.w.reset();
        }
        QCOMPARE(person.about(kLost), QStringList());
    }
    // US1-6: one cut-off request of each kind, of the same window.
    void claudeHasItsOwnNotice() {
        StudioWindow s;
        const QString app = s.d.path();
        QVERIFY(QDir().mkpath(QDir(app).filePath("compose-calls/running/0123456789ab")));
        put(QDir(app).filePath("compose-calls-begun.txt"), "begun\n");
        {
            auto store = ws::SqliteWorkspaceStore::open(recordOf(app).toStdString(), {});
            QVERIFY(store.ok());
            ws::ProviderBudgetLedger l(*store.value());
            QVERIFY(l.openSession(kOldPeriod, {}).ok());
            for (const char* role : {"generate_compose", "composer_session"}) {
                ws::ReservationRequest r;
                r.sessionLabel = kOldPeriod;
                r.role = role;
                r.providerProfile = "p";
                r.model = std::string("model-of-") + role;
                auto a = l.reserve(r);
                QVERIFY(a.ok());
                QVERIFY(l.markDispatched(a->id).ok());
            }
        }
        Person person;
        s.open(started(localModel()));
        if (QTest::currentTestFailed()) return;
        letItStart();
        const QStringList paid = person.about("may have been billed"), free = person.about(kLost);
        QCOMPARE(paid.size(), 1);
        QCOMPARE(free.size(), 1);
        QVERIFY2(paid[0].contains("model-of-generate_compose") && !paid[0].contains("composer_session"), qPrintable(paid[0]));
        QVERIFY2(free[0].contains("model-of-composer_session") && !free[0].contains("generate_compose"), qPrintable(free[0]));
    }
    // US2-1: the row is there before the request goes; no text of the song or the answer is in the files.
    void oneRowPerRequest() {
        StudioWindow s;
        const QString app = s.d.path();
        std::vector<ws::ProviderAttemptRecord> atTheSend;
        s.requests.answer = "WORDOFTHEANSWER";
        s.requests.onSend = [&] { atTheSend = rowsOf(app); };
        s.open(localModel());
        if (QTest::currentTestFailed()) return;
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 1);
        QCOMPARE(atTheSend.size(), std::size_t(1));
        QCOMPARE(atTheSend[0].state, ws::AttemptState::Dispatched);
        const auto rows = rowsOf(app);
        QCOMPARE(rows.size(), std::size_t(1));
        QCOMPARE(rows[0].state, ws::AttemptState::Completed);
        QCOMPARE(QString::fromStdString(rows[0].role), QString("composer_session"));
        QCOMPARE(QString::fromStdString(rows[0].model), QString(kStudioModel));
        for (const char* side : {"", "-wal"}) {
            QFile f(recordOf(app) + side);
            if (!f.exists()) continue;
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QByteArray bytes = f.readAll();
            QVERIFY(!bytes.contains("WORDOFTHEANSWER") && !bytes.contains("Session fixture"));
        }
    }
    // US2-3: the free model is asked all the same, and the person reads it once.
    void goesOnWithoutARecord() {
        StudioWindow s;
        put(s.d.filePath("compose-calls"), "a file is no folder");
        s.open(localModel());
        if (QTest::currentTestFailed()) return;
        QStringList said;
        connect(s.w->statusBar(), &QStatusBar::messageChanged, this, [&said](const QString& text) { said << text; });
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 1);
        QTRY_COMPARE(said.filter("couldn't be noted").size(), 1);
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 2);
        QTest::qWait(200);
        QCOMPARE(said.filter("couldn't be noted").size(), 1);
    }
    // US2-4
    void aFolderKeepsItsOwnRecord() {
        StudioWindow s;
        Start how = localModel();
        how.workspace = true;
        s.open(how);
        if (QTest::currentTestFailed()) return;
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.songRecord().size(), std::size_t(1));
        QVERIFY(rowsOf(s.d.path()).empty());
    }
    // US2-2
    void privatePartsNameTheLastOne() {
        StudioWindow s;
        s.open(localModel());
        if (QTest::currentTestFailed()) return;
        const auto notice = [&s] { return QString::fromStdString(ws::privateMarkNotice(s.w->document()->earlierSends())); };
        QVERIFY2(!notice().contains("model on this computer"), qPrintable(notice()));
        s.runSession();
        if (QTest::currentTestFailed()) return;
        static const QRegularExpression words(R"(recorded for all such songs together; the last one: \d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ to claude-test-model\.)");
        QVERIFY2(words.match(notice()).hasMatch(), qPrintable(notice()));
    }
    // US3: closing asks before an undecided answer goes.
    void closingAsks() {
        QTemporaryDir t;
        {
            StudioWindow s;
            s.open(localModel(t.path()));
            if (QTest::currentTestFailed()) return;
            s.runSession();
            if (QTest::currentTestFailed()) return;
            const int before = waiting(s);
            QVERIFY(before > 0);
            {
                Person person("Go back");
                QVERIFY(!s.w->close());
                QCOMPARE(person.about("they are lost").size(), 1);
            }
            QCOMPARE(waiting(s), before);
            {
                Person person("Discard the answer");
                s.w->setCloseDecider([] { return 1; });
                QVERIFY(s.w->close());
                QCOMPARE(person.about("they are lost").size(), 1);
            }
            s.w.reset();
        }
        Person person;
        StudioWindow next;
        next.open(started(localModel(t.path())));
        if (QTest::currentTestFailed()) return;
        letItStart();
        QCOMPARE(person.about(kLost), QStringList());
    }

    // ---- the second processes; each skips unless MG_4878_CHILD_DIR is set ----
    void childWithAnAnswer() { child(false, false); }
    void childDuringTheRequest() { child(true, false); }
    void childWithADecidedAnswer() { child(false, true); }

private:
    void child(bool during, bool decided) {
        const QString dir = qEnvironmentVariable(kChildDir);
        if (dir.isEmpty()) QSKIP("started only by another test of this file");
        StudioWindow s;
        if (during) s.requests.onSend = [dir] { waitToBeKilled(dir); };
        s.open(localModel(dir));
        if (QTest::currentTestFailed()) return;
        s.runSession();
        if (QTest::currentTestFailed()) return;
        QVERIFY(waiting(s) > 0);
        if (decided) rejectAll(s);
        if (QTest::currentTestFailed()) return;
        waitToBeKilled(dir);
    }
};

MG_QTEST_MAIN(test_mg4878_local_requests, TestMg4878LocalRequests)
#include "test_mg4878_local_requests.moc"
