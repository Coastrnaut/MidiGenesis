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

#include <algorithm>
#include <atomic>
#include <memory>
#include <thread>

#include "../support/protected_folder.h"
#include "../support/studio_accounts.h"
#include "compose_record.h"
#include "midigenesis/qt/provider_parameters.h"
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
// ---- ruling 596: the record of someone who never used Compose with Claude, and of someone who did ----
const char* kPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],"sections":[{"label":"intro","bars":4,"energy":0.3},{"label":"chorus","bars":8,"energy":0.8}],"tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
Start withClaude(const QString& install, int maxRequests = 0) {
    Start how;
    how.workspace = false;
    how.paidAddress = true;  // never reached, the MOCK answers
    how.maxRequests = maxRequests;
    how.install = install;
    return how;
}
// Generate > Compose; what the person reads afterwards.
QString press(MainWindow& w) {
    const int job = w.composeWithProvider("synthwave at 100 bpm in E minor", 3, "Night Drive");
    if (job <= 0) return w.statusBar()->currentMessage();
    if (!w.jobs()->waitFor(job, 60000)) return QStringLiteral("the job did not end");
    QTest::qWait(100);
    const auto& m = w.document()->comp().metadata;
    const auto note = m.find("planNote");
    return note == m.end() ? QStringLiteral("no plan: ") + w.statusBar()->currentMessage() : QString::fromStdString(note->second);
}
QString signOf(const QString& install) { return QDir(install).filePath("compose-calls-begun.txt"); }
bool removeRecord(const QString& install) { return QDir(QDir(install).filePath("compose-calls")).removeRecursively(); }
int paidRows(const QString& install) {
    const auto rows = rowsOf(install);
    return int(std::count_if(rows.begin(), rows.end(), [](const auto& a) { return a.role != ComposeRecord::kLocalRole; }));
}
ws::ReservationRequest oneRequest(const std::string& period, bool free) {
    ws::ReservationRequest r;
    r.sessionLabel = period;
    r.role = free ? ComposeRecord::kLocalRole : "generate_compose";
    r.providerProfile = free ? "local" : "claude";
    r.model = free ? "free-model" : "paid-model";
    return r;
}
// A window that has ended: one paid request with its end, and with `free` one free request without an end.
void leavePaid(const QString& install, bool free) {
    QVERIFY(QDir().mkpath(QDir(install).filePath("compose-calls/running/0123456789ab")));
    // That window checked the limits before its paid request left, as every studio does (MG-4650 FR-014, ruling 480): a settled request
    // from before the first check counts nowhere, so without this moment the paid row would not count against the limit.
    QVERIFY(qt::songCountFrom(QDir(install).filePath("settings.ini"), ai::ProviderKind::Claude).ok());
    auto store = ws::SqliteWorkspaceStore::open(recordOf(install).toStdString(), {});
    QVERIFY(store.ok());
    ws::ProviderBudgetLedger l(*store.value());
    QVERIFY(l.openSession(kOldPeriod, {}).ok());
    auto paid = l.reserve(oneRequest(kOldPeriod, false));
    QVERIFY(paid.ok() && l.markDispatched(paid->id).ok() && l.settle(paid->id, {}).ok());
    if (!free) return;
    auto other = l.reserve(oneRequest(kOldPeriod, true));
    QVERIFY(other.ok() && l.markDispatched(other->id).ok());
}
// What a start shows: the boxes, and every text of the status bar.
QStringList startShows(const Start& how) {
    Person person;
    QStringList said;  // outlives the window
    StudioWindow s;
    s.open(started(how));
    said << (s.w ? s.w->statusBar()->currentMessage() : QString());
    if (s.w) QObject::connect(s.w->statusBar(), &QStatusBar::messageChanged, s.w.get(), [&said](const QString& text) { said << text; });
    letItStart();
    return said + person.texts;
}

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

    // ---- ruling 596 ----

    // Free rows, one of them cut off, beside paid ones: the count of the paid way and the state of the paid row stay as they are.
    void freeRowsCountNowhere() {
        QTemporaryDir t;
        leavePaid(t.path(), true);
        if (QTest::currentTestFailed()) return;
        {
            StudioWindow s;
            s.open(localModel(t.path()));
            if (QTest::currentTestFailed()) return;
            s.runSession();
            if (QTest::currentTestFailed()) return;
        }
        const QStringList said = startShows(withClaude(t.path()));
        if (QTest::currentTestFailed()) return;
        QVERIFY2(said.filter("billed").isEmpty(), qPrintable(said.join('\n')));
        int paid = 0, free = 0;
        for (const auto& a : rowsOf(t.path())) {
            if (a.role == ComposeRecord::kLocalRole) {
                ++free;
                continue;
            }
            ++paid;
            QCOMPARE(a.state, ws::AttemptState::Completed);
        }
        QCOMPARE(paid, 1);
        QCOMPARE(free, 2);
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(withClaude(t.path(), 2));  // room for one more beside the paid one
        if (QTest::currentTestFailed()) return;
        const QString first = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(first));
        const QString second = press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        QVERIFY2(second.contains("your request limit of 2 (your songs without a song folder used 2 in the studio since "), qPrintable(second));
    }
    // Someone who never used Compose with Claude deletes the folder: no word about paid requests, and the first paid one goes.
    void deletedFolderWithoutAPaidRequest() {
        QTemporaryDir t;
        {
            StudioWindow s;
            s.open(localModel(t.path()));
            if (QTest::currentTestFailed()) return;
            s.runSession();
            if (QTest::currentTestFailed()) return;
        }
        QCOMPARE(rowsOf(t.path()).size(), std::size_t(1));
        QVERIFY(!QFileInfo::exists(signOf(t.path())));
        QVERIFY(removeRecord(t.path()));
        const QStringList said = startShows(localModel(t.path()));
        if (QTest::currentTestFailed()) return;
        for (const char* word : {"billed", "Compose with Claude", "cost record", "may have been lost"})
            QVERIFY2(said.filter(word).isEmpty(), qPrintable(said.join('\n')));
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(withClaude(t.path()));
        if (QTest::currentTestFailed()) return;
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QVERIFY(QFileInfo::exists(signOf(t.path())));
    }
    // The folder is there because of free rows: the sign stands before the first paid request leaves.
    void firstPaidRequestWritesTheSign() {
        QTemporaryDir t;
        {
            StudioWindow s;
            s.open(localModel(t.path()));
            if (QTest::currentTestFailed()) return;
            s.runSession();
            if (QTest::currentTestFailed()) return;
        }
        QVERIFY(!QFileInfo::exists(signOf(t.path())));
        StudioWindow s;
        s.requests.answer = kPlan;
        bool signThere = false;
        s.requests.onSend = [&] { signThere = QFileInfo::exists(signOf(t.path())); };
        s.open(withClaude(t.path()));
        if (QTest::currentTestFailed()) return;
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QVERIFY(signThere);
        QCOMPARE(paidRows(t.path()), 1);
    }
    // And when the sign can't be written, the paid request has no row and doesn't leave.
    void noSignNoPaidRequest() {
        QTemporaryDir t;
        {
            StudioWindow s;
            s.open(localModel(t.path()));
            if (QTest::currentTestFailed()) return;
            s.runSession();
            if (QTest::currentTestFailed()) return;
        }
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(withClaude(t.path()));
        if (QTest::currentTestFailed()) return;
        // Made before: a closed folder takes no new folder on Linux and macOS, and the place for the answers is looked at before the sign.
        QVERIFY(QDir(t.path()).mkpath(QStringLiteral("compose-plans")));
        {
            const mg_test::ProtectedFolder closed(t.path());
            if (!closed.applied()) QSKIP("a folder without the right to make files can't be produced here");
            const QString said = press(*s.w);
            QVERIFY2(said.contains(QDir::toNativeSeparators(t.path()) + " cannot be written"), qPrintable(said));
            QCOMPARE(s.requests.count(), 0);
            QCOMPARE(paidRows(t.path()), 0);
        }
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QVERIFY(QFileInfo::exists(signOf(t.path())));
    }
    // Paid rows without the sign: the next start, or the next request of either kind, writes it again; then a deleted folder is no first time.
    void paidRowsBringTheSignBack_data() {
        QTest::addColumn<QString>("by");
        for (const char* by : {"start", "free request", "paid request"}) QTest::newRow(by) << by;
    }
    void paidRowsBringTheSignBack() {
        QFETCH(QString, by);
        QTemporaryDir t;
        leavePaid(t.path(), false);
        if (QTest::currentTestFailed()) return;
        QVERIFY(!QFileInfo::exists(signOf(t.path())));
        if (by == "start") {
            (void)startShows(localModel(t.path()));
        } else {
            StudioWindow s;
            s.requests.answer = kPlan;
            s.open(by == "free request" ? localModel(t.path()) : withClaude(t.path(), 1));
            if (QTest::currentTestFailed()) return;
            if (by == "free request") {
                s.runSession();
            } else {
                const QString said = press(*s.w);  // no first time: the row counts, and the limit of 1 is used
                QVERIFY2(said.contains("your request limit of 1"), qPrintable(said));
                QCOMPARE(s.requests.count(), 0);
            }
        }
        if (QTest::currentTestFailed()) return;
        QVERIFY(QFileInfo::exists(signOf(t.path())));
        QVERIFY(removeRecord(t.path()));
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(withClaude(t.path()));
        if (QTest::currentTestFailed()) return;
        const QString said = press(*s.w);
        QVERIFY2(said.contains("is missing, so it is not known how much of your limits is used"), qPrintable(said));
        QCOMPARE(s.requests.count(), 0);
    }
    // Two windows at the same moment, one with the first free and one with the first paid request: both rows and the sign are there.
    void twoWindowsAtOnce() {
        for (int round = 0; round < 20; ++round) {
            QTemporaryDir t;
            const QString library = QDir(t.path()).filePath("library.sqlite");
            const QString periods[] = {"studio 2026-12-31 10:00:00.000Z 00000000000a", "studio 2026-12-31 10:00:00.000Z 00000000000b"};
            std::atomic<int> ready{0};
            std::string errors[2];
            const auto window = [&](int i) {
                auto record = std::make_shared<ComposeRecord>(library, periods[i]);
                auto port = i == 0 ? record->localPort({}, [&errors](const QString& place) { errors[0] = "not noted: " + place.toStdString(); }) : record->port({});
                ++ready;
                while (ready < 2) std::this_thread::yield();
                auto row = port->reserve(oneRequest(periods[i].toStdString(), i == 0));
                if (!row.ok()) errors[i] = row.error().message;
                else if (auto sent = port->markDispatched(row->id); !sent.ok()) errors[i] = sent.error().message;
            };
            std::thread free(window, 0), paid(window, 1);
            free.join();
            paid.join();
            QCOMPARE(QString::fromStdString(errors[0]), QString());
            QCOMPARE(QString::fromStdString(errors[1]), QString());
            QCOMPARE(rowsOf(t.path()).size(), std::size_t(2));
            QCOMPARE(paidRows(t.path()), 1);
            QVERIFY(QFileInfo::exists(signOf(t.path())));
            QVERIFY(removeRecord(t.path()));
            QVERIFY(ComposeRecord(library, "studio 2026-12-31 11:00:00.000Z 00000000000c").look().state == ComposeRecord::State::Missing);
        }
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
