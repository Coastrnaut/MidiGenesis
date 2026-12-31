// MG-5309: Compose with Claude for a song without a song folder enters every request in a record of its own before it is sent. The
// person's way: the studio window offscreen (tests/support/studio_accounts.h), Generate > Compose at a paid address that is never
// reached, a MOCK adapter behind the window's real provider chain. Every file lies in the test's own temporary folder. Invented keys.
// Nothing reaches a provider. Protocol evidence only, never a real model run. The record is read here as a file, so that these tests
// say what lies on the disk and not what the program believes.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSpinBox>
#include <QStatusBar>
#include <QThread>
#include <QTimer>
#include <QtEndian>
#include <QtTest>

#include <algorithm>
#include <atomic>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/parameters_page.h"
#include "../support/studio_accounts.h"
#include "midigenesis/orchestration/ai_activity.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/workspace/schema.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
const char* kPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],"sections":[{"label":"intro","bars":4,"energy":0.3},{"label":"chorus","bars":8,"energy":0.8}],"tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
const char* kNoPlan = "this is a mock reply, not a plan";
const char* kChildDir = "MG_5309_CHILD_DIR";
const std::string kOldPeriod = "studio 2026-12-27 10:00:00.000Z 0123456789ab";  // of a window that has ended

Start noFolder(int maxRequests = 0) {
    Start how;
    how.workspace = false;
    how.paidAddress = true;  // never reached, the MOCK answers
    how.maxRequests = maxRequests;
    return how;
}
Start started(Start how) {  // as the program starts for a person
    how.launch = Start::Launch::Person;
    return how;
}
QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("not readable");
}
void put(const QString& path, const QByteArray& bytes) {
    QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile f(path);
    QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(path));
    QCOMPARE(f.write(bytes), bytes.size());
}
void copyFolder(const QString& from, const QString& to) {
    QDirIterator it(from, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next(), target = QDir(to).filePath(QDir(from).relativeFilePath(file));
        QVERIFY(QDir().mkpath(QFileInfo(target).absolutePath()));
        QVERIFY2(QFile::copy(file, target), qPrintable(file));
    }
}
// SQL that no part of the program runs: damage, and files of other programs and versions.
void sql(const QString& file, const QStringList& statements) {
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg_5309_raw"));
        db.setDatabaseName(file);
        QVERIFY2(db.open(), qPrintable(db.lastError().text()));
        for (const QString& s : statements) {
            QSqlQuery q(db);
            QVERIFY2(q.exec(s), qPrintable(s + ": " + q.lastError().text()));
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg_5309_raw"));
}
ws::ReservationRequest oneRequest(const std::string& period, const std::string& model) {
    ws::ReservationRequest r;
    r.sessionLabel = period;
    r.role = "generate_compose";
    r.providerProfile = "claude";
    r.model = model;
    r.inputTokens = 4000;
    r.outputTokens = 1000;
    r.costMicros = 27'000;
    return r;
}
QString shown(const QString& path) { return QDir::toNativeSeparators(path); }

// Requests of a window that has ended. `sent`: marked as leaving.
void enterRequests(ws::SqliteWorkspaceStore& store, const std::string& period, int n, bool sent, std::int64_t firstAt = 1'766'826'000'000) {
    std::int64_t at = firstAt;
    ws::ProviderBudgetLedger l(store, ws::processIdGenerator(), [&at] { return ws::UtcTime{at}; });
    QVERIFY(l.openSession(period, {}).ok());
    for (int i = 0; i < n; ++i) {
        auto a = l.reserve(oneRequest(period, "model-" + std::to_string(i + 1)));
        QVERIFY(a.ok());
        if (sent) QVERIFY(l.markDispatched(a->id).ok());
        at += 60'000;
    }
}
// Damages a page of `table`: the first one, or one in the middle, so that the first rows and the last ones can still be read.
void damagePage(const QString& file, const QString& table, bool middle) {
    qint64 page = 0, size = 0;
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg_5309_page"));
        db.setDatabaseName(file);
        QVERIFY(db.open());
        QSqlQuery q(db);
        if (q.exec("SELECT rootpage FROM sqlite_schema WHERE name = '" + table + "'") && q.next()) page = q.value(0).toLongLong();
        if (q.exec("PRAGMA page_size") && q.next()) size = q.value(0).toLongLong();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg_5309_page"));
    QVERIFY(page > 1 && size > 0);
    QFile f(file);
    QVERIFY(f.open(QIODevice::ReadWrite) && f.seek((page - 1) * size));
    if (middle) {  // the first page only names the pages with rows: their number is in bytes 3 and 4, their places start at byte 12
        const QByteArray head = f.read(size);
        QCOMPARE(int(head[0]), 5);
        const int pages = qFromBigEndian<quint16>(head.constData() + 3);
        QVERIFY(pages >= 2);
        page = qFromBigEndian<quint32>(head.constData() + qFromBigEndian<quint16>(head.constData() + 12 + 2 * (pages / 2)));
        QVERIFY(page > 1 && f.seek((page - 1) * size));
    }
    QCOMPARE(f.write(QByteArray(size, '\xff')), size);
}
std::unique_ptr<ws::SqliteWorkspaceStore> songStore(const QString& database) {
    auto s = ws::SqliteWorkspaceStore::open(database.toStdString(), ws::SqliteOptions{});
    return s.ok() ? std::move(s).take() : nullptr;
}

// The record of an install, as it lies on the disk.
struct Record {
    explicit Record(const StudioWindow& s) : app(QFileInfo(s.at("library.sqlite")).absolutePath()) {}
    explicit Record(const QString& folder) : app(folder) {}
    QString app;
    QString folder() const { return QDir(app).filePath("compose-calls"); }
    QString file() const { return QDir(folder()).filePath("calls.sqlite"); }
    QString sign() const { return QDir(app).filePath("compose-calls-begun.txt"); }
    QString running(const std::string& period) const { return QDir(folder()).filePath("running/" + QString::fromStdString(period).right(12)); }
    QStringList putAside() const { return QDir(folder()).entryList({"calls.sqlite.damaged-*"}, QDir::Files, QDir::Name); }

    std::unique_ptr<ws::SqliteWorkspaceStore> store(bool write = false) const {
        ws::SqliteOptions o;
        o.readOnly = !write;
        auto s = ws::SqliteWorkspaceStore::open(file().toStdString(), o);
        return s.ok() ? std::move(s).take() : nullptr;
    }
    // Every request of every window, the oldest period first.
    std::vector<ws::ProviderAttemptRecord> rows() const {
        std::vector<ws::ProviderAttemptRecord> all;
        auto s = QFileInfo::exists(file()) ? store() : nullptr;
        if (!s) return all;
        auto rd = s->read();
        if (!rd.ok()) return all;
        auto periods = rd.value()->sessionBudgets();
        if (!periods.ok()) return all;
        for (const auto& p : periods.value())
            if (auto a = rd.value()->providerAttempts(p.id); a.ok()) all.insert(all.end(), a->begin(), a->end());
        return all;
    }
    bool told(const ws::ProviderAttemptId& id) const {
        auto s = store();
        if (!s) return false;
        auto rd = s->read();
        if (!rd.ok()) return false;
        auto events = rd.value()->eventsFor(id.str());
        if (!events.ok()) return false;
        return std::any_of(events->begin(), events->end(), [](const auto& e) { return e.kind == "compose.interrupted_told"; });
    }
    // Requests that a window left behind when it was killed. `sent`: marked as leaving.
    void leave(const std::string& period, int n, bool sent, std::int64_t firstAt = 1'766'826'000'000) const {
        QVERIFY(QDir().mkpath(folder()));
        auto s = store(true);
        QVERIFY(s);
        put(sign(), "begun\n");
        enterRequests(*s, period, n, sent, firstAt);
    }
};

// Another program's connection that holds the record. `reading`: nobody else can even read it.
struct Holding {
    Holding(const QString& file, bool reading) {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg_5309_held"));
        db.setDatabaseName(file);
        if (!db.open()) return;
        QSqlQuery q(db);
        works_ = (!reading || q.exec(QStringLiteral("PRAGMA locking_mode = EXCLUSIVE"))) && q.exec(QStringLiteral("BEGIN EXCLUSIVE"));
    }
    ~Holding() {
        { QSqlDatabase::database(QStringLiteral("mg_5309_held"), false).close(); }
        QSqlDatabase::removeDatabase(QStringLiteral("mg_5309_held"));
    }
    bool works() const { return works_; }

private:
    bool works_ = false;
};

// The record as each row of the state table (data-model.md) finds it.
void damage(const Record& r, const QString& how) {
    QVERIFY(QDir().mkpath(r.folder()));
    if (how == "not a database") return put(r.file(), QByteArray(8192, 'x'));
    if (how == "another program") return sql(r.file(), {"CREATE TABLE theirs (a INTEGER)"});
    if (how == "no tables with the sign") {
        put(r.sign(), "begun\n");
        return put(r.file(), "");
    }
    const bool later = how == "a damaged later page of requests";
    r.leave("studio 2026-12-27 11:00:00.000Z 0123456789ac", later ? 60 : 1, true);
    if (QTest::currentTestFailed()) return;
    if (how == "no version") return sql(r.file(), {"PRAGMA user_version = 0"});
    if (how == "newer") return sql(r.file(), {"PRAGMA user_version = 999"});
    if (how == "a damaged row")  // a time that is no time; the row belongs to the period of this function
        return sql(r.file(), {"UPDATE provider_attempts SET created_at = 'xxxxxxxxxxxxxxxxxxxxxxxx' WHERE session_budget_id = "
                              "(SELECT id FROM provider_budgets WHERE session_label LIKE '%0123456789ac')"});
    QVERIFY(later || how == "a damaged page of requests");
    damagePage(r.file(), QStringLiteral("provider_attempts"), later);
}

// A store of the schema before this one, without a period: made from the program's own migrations.
void olderStore(const QString& file) {
    QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));
    QStringList all{"PRAGMA journal_mode = WAL", "BEGIN"};
    int version = 0;
    for (const auto& m : ws::migrations()) {
        if (m.version >= ws::kSchemaVersion) break;
        version = m.version;
        for (const auto& s : ws::splitSqlStatements(std::string(m.sql))) all << QString::fromStdString(s);
        all << QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (%1, '%2', '%3', '2026-01-01T00:00:00.000Z')")
                   .arg(m.version)
                   .arg(QString::fromStdString(std::string(m.name)), QString::fromStdString(std::string(m.sha256)));
    }
    all << QStringLiteral("INSERT INTO workspace (singleton, uuid, schema_version, title, created_at, app_version) VALUES "
                          "(1, 'wsp_0123456789abcdef0123456789abcdef0123', %1, 'Compose calls', '2026-01-01T00:00:00.000Z', '0.9.0')").arg(version)
        << "COMMIT";
    sql(file, all);
}

// Answers the question boxes about the record as a person does; every other box is closed and noted, but a progress window is left alone.
class Person : public QObject {
public:
    explicit Person(QMessageBox::StandardButton answer = QMessageBox::Ok) : answer_(answer) {
        connect(&timer_, &QTimer::timeout, this, [this] { look(); });
        timer_.start(20);
    }
    QStringList texts, others;
    QMessageBox::StandardButton other = QMessageBox::NoButton;  // the answer to the other boxes instead of closing them
    std::function<void()> before;  // runs once while the first box is open

private:
    void look() {
        auto* w = QApplication::activeModalWidget();
        if (!w || !w->isVisible() || w->property("mgSeen").toBool()) return;
        // "Opening song workspace" comes only when an opening takes longer than 500 ms. It asks nothing, and closing it cancels the opening.
        if (qobject_cast<QProgressDialog*>(w)) return;
        w->setProperty("mgSeen", true);
        // Outside this timer's own slot: another box may open and be answered before this one.
        QTimer::singleShot(0, w, [this, w] {
            auto* box = qobject_cast<QMessageBox*>(w);
            const QString text = box ? box->text() : QString::fromLatin1(w->metaObject()->className());
            if (!box || !(text.contains("Compose with Claude") || text.contains("cost record"))) {
                others << text;
                if (auto* b = box ? box->button(other) : nullptr) b->click();
                else w->close();
                return;
            }
            texts << text;
            QPointer<QMessageBox> open(box);
            if (before) std::exchange(before, nullptr)();
            if (!open) return;
            if (auto* b = open->button(answer_)) b->click();
            else open->close();
        });
    }
    QMessageBox::StandardButton answer_;
    QTimer timer_;
};
void letItStart() { QTest::qWait(400); }  // what launch() shows comes from a timer

// Generate > Compose with Claude. The sentence that the person reads about the plan: the refusal, or the note of the plan.
QString press(MainWindow& w) {
    const int job = w.composeWithProvider("synthwave at 100 bpm in E minor", 3, "Night Drive");
    if (job <= 0) return w.statusBar()->currentMessage();
    if (!w.jobs()->waitFor(job, 60000)) return QStringLiteral("the job did not end");
    QTest::qWait(100);
    const auto& m = w.document()->comp().metadata;
    const auto note = m.find("planNote");
    return note == m.end() ? QStringLiteral("no plan: ") + w.statusBar()->currentMessage() : QString::fromStdString(note->second);
}
QString newCount(MainWindow& w) {
    auto* page = w.providerStudio();
    page->findChild<QPushButton*>("studioNewCount")->click();
    return page->findChild<QLabel*>("studioNewCountSays")->text();
}
int usedInWindow(MainWindow& w) { return w.spendCount(ai::ProviderKind::Claude)->totals().requestsSent; }

// The file can't be opened by anyone else for as long as this lives.
struct Unreadable {
    explicit Unreadable(const QString& path) : path_(path) {
#ifdef Q_OS_WIN
        held_ = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
#else
        before_ = QFile::permissions(path);
        QFile::setPermissions(path, {});
#endif
    }
    ~Unreadable() {
#ifdef Q_OS_WIN
        if (held_ != INVALID_HANDLE_VALUE) CloseHandle(held_);
#else
        QFile::setPermissions(path_, before_);
#endif
    }
    bool works() const { return !QFile(path_).open(QIODevice::ReadOnly); }

private:
    QString path_;
#ifdef Q_OS_WIN
    HANDLE held_ = INVALID_HANDLE_VALUE;
#else
    QFile::Permissions before_;
#endif
};

// The words of closeout/words-5309.md. `%1`: the file, or the folder.
QString missing(const Record& r) {
    return QStringLiteral("Not sent: the cost record for songs without a song folder (%1) is missing, so it is not known how much of your limits is used. "
                          "Put the file back, or choose Start a new count beside your limits.").arg(shown(r.file()));
}
QString damaged(const Record& r) {
    return QStringLiteral("Not sent: the cost record for songs without a song folder (%1) can't be read, so it is not known how much of your limits is used. "
                          "Put a good copy back, or choose Start a new count beside your limits; the damaged file is kept.").arg(shown(r.file()));
}
QString newer(const Record& r) {
    return QStringLiteral("Not sent: the cost record for songs without a song folder (%1) was written by a newer version of MidiGenesis. Use that version for "
                          "this song, or make a song folder with File > New song...").arg(shown(r.file()));
}
QString busy(const Record& r) {
    return QStringLiteral("Not sent: another MidiGenesis studio was using the cost record for songs without a song folder (%1). Try again.").arg(shown(r.file()));
}
QString notNow(const Record& r) {
    return QStringLiteral("Not sent: the cost record for songs without a song folder (%1) can't be opened at the moment, so it is not known how much of your "
                          "limits is used. Nothing in it was changed. Try again, or make a song folder with File > New song...").arg(shown(r.file()));
}
QString unwritable(const QString& folder) {
    return QStringLiteral("Not sent: this song has no song folder, and the request could not be entered in the cost record for such songs (%1 cannot be "
                          "written). Make sure that MidiGenesis can write to that folder.").arg(shown(folder));
}
QString newCountRefused(const Record& r) {
    return QStringLiteral("Nothing was changed: the cost record for songs without a song folder (%1) can't be opened or written at the moment. Try again.")
        .arg(shown(r.file()));
}
bool newCountStarted(const QString& said) {
    static const QRegularExpression words(
        R"(^A new count of all your songs without a song folder and of this window started at \d{4}-\d\d-\d\d \d\d:\d\d UTC\.$)");
    return words.match(said).hasMatch();
}
const QString kUnclear = QStringLiteral("It can't be shown whether an earlier request may have been billed.");
QString question(const Record& r) {
    return QStringLiteral("The cost record for songs without a song folder (%1) is missing or can't be read. Start a new one? Earlier requests are then no longer "
                          "counted against your limits. A damaged file is kept beside the new one. Nothing is sent.").arg(shown(r.file()));
}

// A new process of this test program that runs one slot in the folder `dir`.
void startChild(QProcess& child, const QString& dir, const char* slot) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromLatin1(kChildDir), dir);
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(dir));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg5309_compose_record"), QString::fromLatin1(slot)});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
}
}  // namespace

class TestMg5309ComposeRecord : public QObject {
    Q_OBJECT
private slots:
    // ---- US1: entered before the send; a request that was cut off is named once ----

    // When the stand-in is called, the request is on the disk already, marked as leaving; its use follows with the answer.
    void enteredBeforeTheSend() {
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const Record r(s);
        std::vector<ws::ProviderAttemptRecord> atTheSend;
        bool signThere = false;
        s.requests.onSend = [&] {
            atTheSend = r.rows();
            signThere = QFileInfo::exists(r.sign());
        };
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QCOMPARE(atTheSend.size(), std::size_t(1));
        QCOMPARE(atTheSend[0].state, ws::AttemptState::Dispatched);
        QCOMPARE(QString::fromStdString(atTheSend[0].role), QString("generate_compose"));
        QVERIFY2(atTheSend[0].providerProfile.rfind("claude", 0) == 0, atTheSend[0].providerProfile.c_str());
        QCOMPARE(QString::fromStdString(atTheSend[0].model), QString(kStudioModel));
        QVERIFY(atTheSend[0].reservedCostMicros.value_or(0) > 0);
        QVERIFY(signThere);
        const auto after = r.rows();
        QCOMPARE(after.size(), std::size_t(1));
        QCOMPARE(after[0].state, ws::AttemptState::Completed);
        QCOMPARE(after[0].inputTokens.value_or(0), std::int64_t(1000));
        QCOMPARE(after[0].outputTokens.value_or(0), std::int64_t(200));
        QCOMPARE(after[0].costMicros.value_or(0), std::int64_t(6000));
    }

    // The second request of one Compose (the repair) has a row of its own before it leaves.
    void repairIsItsOwnRow() {
        StudioWindow s;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const Record r(s);
        std::vector<std::size_t> atTheSend;
        s.requests.onSend = [&] { atTheSend.push_back(r.rows().size()); };
        s.requests.shape = [&](const ai::StructuredRequest&, ai::StructuredResponse& answer) { answer.text = atTheSend.size() == 1 ? kNoPlan : kPlan; };
        (void)press(*s.w);
        QCOMPARE(atTheSend, (std::vector<std::size_t>{1, 2}));
        const auto rows = r.rows();
        QCOMPARE(rows.size(), std::size_t(2));
        for (const auto& a : rows) QCOMPARE(a.state, ws::AttemptState::Completed);
    }

    // The answer came and its use couldn't be entered: the repair isn't sent, and the note says why.
    void useNotEnteredNoRepair() {
        StudioWindow s;
        s.requests.answer = kNoPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const Record r(s);
        s.requests.onSend = [&] {
            sql(r.file(), {"CREATE TRIGGER test_no_use BEFORE UPDATE ON provider_attempts BEGIN SELECT RAISE(ABORT, 'no use (test)'); END"});
        };
        const QString note = press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        QVERIFY2(note.contains(QStringLiteral("The use of this answer could not be entered in the cost record for songs without a song folder (%1), so no second "
                                              "request was sent. The request counts with its highest possible cost.").arg(shown(r.file()))),
                 qPrintable(note));
        const auto rows = r.rows();
        QCOMPARE(rows.size(), std::size_t(1));
        QCOMPARE(rows[0].state, ws::AttemptState::Dispatched);
    }

    void finishedIsNotNamed() {
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(Record(s).rows().size(), std::size_t(1));
        const std::string period = s.w->spendPeriod().toStdString();
        s.w.reset();
        QVERIFY(!QFileInfo::exists(Record(s).running(period)));  // the window took its sign of life with it
        Person person;
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts, QStringList());
    }

    // Entered and never marked as leaving: it can't have been sent, so it costs nothing and isn't named.
    void neverSentIsNotNamed() {
        StudioWindow s;
        const Record r(s);
        r.leave(kOldPeriod, 1, false);
        if (QTest::currentTestFailed()) return;
        Person person;
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts, QStringList());
        const auto rows = r.rows();
        QCOMPARE(rows.size(), std::size_t(1));
        QCOMPARE(rows[0].state, ws::AttemptState::FailedUnsent);
        QCOMPARE(ws::attemptCharge(rows[0]).requests, std::int64_t(0));
    }

    // Neither the request nor the answer is in the record: no file of it holds a marker word, not even in its name.
    void noTextInTheRecord() {
        StudioWindow s;
        s.requests.answer = QString(kPlan).replace("Night Drive", "Quixotic Zephyr").toStdString();
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const Record r(s);
        const int job = s.w->composeWithProvider("a quixotic zephyr at 100 bpm in E minor", 3, "Quixotic song");
        QVERIFY(job > 0 && s.w->jobs()->waitFor(job, 60000));
        QTest::qWait(100);
        QCOMPARE(s.requests.count(), 1);
        int files = 0;
        const auto clean = [&](const QString& path) {
            ++files;
            const QByteArray bytes = bytesOf(path).toLower();
            QVERIFY2(!bytes.contains("quixotic") && !bytes.contains("zephyr") && !path.toLower().contains("quixotic"), qPrintable(path));
            QVERIFY2(!bytes.contains("sk-ant"), qPrintable(path));
        };
        const auto all = [&] {
            for (QDirIterator it(r.folder(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) clean(it.next());
            clean(r.sign());
        };
        all();  // the window is open: also the journal of the store
        s.w.reset();
        all();
        QVERIFY2(files >= 4, qPrintable(QString::number(files)));
    }

    // The part's user path. A child studio is killed while the stand-in holds the answer. The next start names the request, sends nothing,
    // and the limit that it used up refuses the next Compose, also after one more start, which names nothing.
    void killedStudioNamesTheRequest() {
        QTemporaryDir t;
        QProcess child;
        startChild(child, t.path(), "childHoldsARequest");
        if (QTest::currentTestFailed()) return;
        const QString asked = QDir(t.path()).filePath("asked.txt");
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(asked) || child.state() == QProcess::NotRunning, 240000);
        QVERIFY2(QFile::exists(asked), "the child ended before its request left");
        child.kill();
        QVERIFY(child.waitForFinished(30000));

        StudioWindow s;
        const Record r(t.path());
        Person person;
        Start how = started(noFolder(1));
        how.install = t.path();
        s.open(how);
        if (QTest::currentTestFailed()) return;
        letItStart();
        QCOMPARE(person.texts.size(), 1);
        static const QRegularExpression words(
            R"(^MidiGenesis ended before this request of Compose with Claude had a recorded end: claude-test-model, asked \d{4}-\d\d-\d\d \d\d:\d\d UTC\. )"
            R"(It may have been billed\. It counts against your limits for songs without a song folder and is not sent again\.$)");
        QVERIFY2(words.match(person.texts[0]).hasMatch(), qPrintable(person.texts[0]));
        const auto rows = r.rows();
        QCOMPARE(rows.size(), std::size_t(1));
        QCOMPARE(rows[0].state, ws::AttemptState::Uncertain);
        QVERIFY(r.told(rows[0].id));
        for (int start = 0; start < 2; ++start) {
            const QString note = press(*s.w);
            QVERIFY2(note.contains("your request limit of 1 (your songs without a song folder used 1 in the studio since "), qPrintable(note));
            QCOMPARE(s.requests.count(), 0);
            s.w.reset();
            s.open(how);
            if (QTest::currentTestFailed()) return;
            letItStart();
            QCOMPARE(person.texts.size(), 1);
        }
    }
    // The child of killedStudioNamesTheRequest and runningStudioIsLeftAlone (it skips unless MG_5309_CHILD_DIR is set): its request waits in the
    // stand-in until the parent writes go.txt or ends it.
    void childHoldsARequest() {
        const QString dir = qEnvironmentVariable(kChildDir);
        if (dir.isEmpty()) QSKIP("started only by another test of this file");
        const QDir d(dir);
        StudioWindow s;
        s.requests.answer = kPlan;
        s.requests.onSend = [d] {
            put(d.filePath("asked.txt"), "asked");
            for (int i = 0; i < 24000 && !d.exists("go.txt"); ++i) QThread::msleep(10);
        };
        Start how = noFolder(1);
        how.install = dir;
        s.open(how);
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        s.w.reset();
        put(d.filePath("ended.txt"), "ended");
    }

    // A request that was cut off counts with its highest possible use.
    void cutOffRequestCountsFully() {
        StudioWindow s;
        const Record r(s);
        r.leave(kOldPeriod, 1, true);
        if (QTest::currentTestFailed()) return;
        Person person;
        s.open(started(noFolder()));
        letItStart();
        const auto rows = r.rows();
        QCOMPARE(rows.size(), std::size_t(1));
        QCOMPARE(rows[0].state, ws::AttemptState::Uncertain);
        QCOMPARE(QString::fromStdString(rows[0].failureCode), QString("budget.interrupted"));
        const auto charge = ws::attemptCharge(rows[0]);
        QCOMPARE(charge.requests, std::int64_t(1));
        QCOMPARE(charge.inputTokens + charge.outputTokens, std::int64_t(5000));
        QCOMPARE(charge.costMicros.value_or(0), std::int64_t(27'000));
    }

    void namedOnce() {
        StudioWindow s;
        Record(s).leave(kOldPeriod, 1, true);
        if (QTest::currentTestFailed()) return;
        Person person;
        for (int start = 0; start < 2; ++start) {
            s.open(started(noFolder()));
            if (QTest::currentTestFailed()) return;
            letItStart();
            QCOMPARE(person.texts.size(), 1);  // at the first start only
            s.w.reset();
        }
        QCOMPARE(person.others, QStringList());
    }

    // The studio ends while the notice is open: the files as they are at that moment name the request again.
    void namedAgainWhenNotClosed() {
        StudioWindow s, next;
        const Record r(s);
        r.leave(kOldPeriod, 1, true);
        if (QTest::currentTestFailed()) return;
        Person person;
        bool toldWhileOpen = true;
        person.before = [&] {
            toldWhileOpen = r.told(r.rows().at(0).id);
            copyFolder(r.folder(), Record(next).folder());
            QVERIFY(QFile::copy(r.sign(), Record(next).sign()));
        };
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts.size(), 1);
        QVERIFY(!toldWhileOpen);
        QVERIFY(r.told(r.rows().at(0).id));
        s.w.reset();
        next.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts.size(), 2);
        QCOMPARE(person.texts[1], person.texts[0]);
    }

    void tenLinesThenANumber() {
        StudioWindow s;
        Record(s).leave(kOldPeriod, 12, true);
        if (QTest::currentTestFailed()) return;
        Person person;
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts.size(), 1);
        const QString& text = person.texts[0];
        QVERIFY2(text.startsWith("MidiGenesis ended before these requests of Compose with Claude had a recorded end. They may have been billed. They count against "
                                 "your limits for songs without a song folder and are not sent again."),
                 qPrintable(text));
        qsizetype at = 0;
        for (int i = 1; i <= 10; ++i) {  // the oldest first
            const auto line = text.indexOf(QRegularExpression(QStringLiteral("\\nmodel-%1, \\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d UTC").arg(i)), at);
            QVERIFY2(line > at, qPrintable(text));
            at = line;
        }
        QVERIFY2(!text.contains("model-11") && text.endsWith("\nand 2 more"), qPrintable(text));
        s.w.reset();
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts.size(), 1);  // the two others were named by their number
    }

    // FR-013: no start sends anything, whatever the record holds.
    void startsSendNothing() {
        StudioWindow s;
        Record(s).leave(kOldPeriod, 2, true);
        Record(s).leave("studio 2026-12-27 11:00:00.000Z 0123456789ac", 1, false);
        if (QTest::currentTestFailed()) return;
        Person person;
        for (int start = 0; start < 2; ++start) {
            s.open(started(noFolder()));
            letItStart();
            QTest::qWait(1000);
            s.w.reset();
        }
        QCOMPARE(person.texts.size(), 1);
        QCOMPARE(s.requests.count(), 0);
        QCOMPARE(Record(s).rows().size(), std::size_t(3));
    }

    // The smoke test of a build asks nobody: no box, nothing written; the person is told at the next start.
    void unattendedStartKeepsTheNotice() {
        StudioWindow s;
        const Record r(s);
        r.leave(kOldPeriod, 1, true);
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        Person person;
        Start smoke = noFolder();
        smoke.launch = Start::Launch::SmokeTest;
        s.open(smoke);
        letItStart();
        s.w.reset();
        QCOMPARE(person.texts, QStringList());
        QVERIFY(bytesOf(r.file()) == before);
        QVERIFY(!QFileInfo::exists(r.running(kOldPeriod)));
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts.size(), 1);
    }

    // ---- US2: the limits hold across restarts ----

    void usedLimitHoldsAfterRestart_data() {
        QTest::addColumn<QString>("limit");
        QTest::newRow("requests") << "requests";
        QTest::newRow("tokens") << "tokens";
        QTest::newRow("cost") << "cost";
    }
    // One request used 1,200 tokens and 0.006 USD. The limit has room for one request more and not for that use as well.
    void usedLimitHoldsAfterRestart() {
        QFETCH(QString, limit);
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        const auto rows = Record(s).rows();
        QCOMPARE(rows.size(), std::size_t(1));
        Start how = noFolder(limit == "requests" ? 1 : 0);
        if (limit == "tokens") how.maxTokens = rows[0].reservedInputTokens + rows[0].reservedOutputTokens + 1000;
        if (limit == "cost") how.maxCost = double(rows[0].reservedCostMicros.value_or(0) + 5000) / 1e6;
        const QString used = limit == "requests" ? "1" : limit == "tokens" ? "1,200" : "0.006 USD";
        const QString name = limit == "requests" ? "your request limit of 1" : limit == "tokens" ? "your token limit of " : "your cost limit of ";
        for (int start = 0; start < 2; ++start) {
            s.w.reset();
            s.open(how);
            if (QTest::currentTestFailed()) return;
            const QString note = press(*s.w);
            QVERIFY2(note.contains(name) && note.contains(QStringLiteral(" (your songs without a song folder used %1 in the studio since ").arg(used)) &&
                         note.contains(" UTC, this request up to ") && note.contains("choose Start a new count beside it to count these songs again from 0"),
                     qPrintable(note));
            QVERIFY2(!note.contains("the song's cost record"), qPrintable(note));
            QCOMPARE(s.requests.count(), 1);
        }
    }

    // A song folder has its own count, and the songs without one have theirs.
    void songFolderCountsAlone() {
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        s.w.reset();
        Start folder = noFolder(1);
        folder.workspace = true;
        s.open(folder);
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 2);
        QCOMPARE(s.songRecord().size(), std::size_t(1));
        QCOMPARE(Record(s).rows().size(), std::size_t(1));
        s.w.reset();
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        const QString note = press(*s.w);
        QVERIFY2(note.contains("(your songs without a song folder used 1 in the studio since "), qPrintable(note));
        QCOMPARE(s.requests.count(), 2);
    }

    // The song gets a folder later: its own count begins at 0 there, and the shared record keeps what it has.
    void folderLaterCopiesNothing() {
        StudioWindow s;
        Person person;
        person.other = QMessageBox::Discard;  // "The song has unsaved changes."
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(Record(s).rows().size(), std::size_t(1));
        const auto attached = s.w->document()->attachWorkspace(s.at("song.mgworkspace"), "Night Drive");
        QVERIFY2(attached.ok(), attached.ok() ? "" : attached.error().message.c_str());
        QCOMPARE(s.songRecord().size(), std::size_t(0));
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 2);
        QCOMPARE(person.texts + person.others, QStringList{"The song has unsaved changes."});
        QCOMPARE(s.songRecord().size(), std::size_t(1));
        QCOMPARE(Record(s).rows().size(), std::size_t(1));
    }

    void scopeTextNamesTheSharedCount() {
        StudioWindow s;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const QString words = "Songs without a song folder share one count; each song folder has its own, which starts at 0 when you make the folder.";
        QVERIFY(qt::limitScopeText(s.ini()).contains(words));
        auto* scope = s.w->providerStudio()->findChild<QLabel*>("studioLimitScope");
        QVERIFY(scope);
        QVERIFY2(scope->text().contains(words), qPrintable(scope->text()));
        QVERIFY(scope->text().size() > 512);  // too long for a spoken name: the short one is the name, the whole text the description
        QCOMPARE(scope->accessibleName(), QStringLiteral("What the limits count"));
        QCOMPARE(scope->accessibleDescription(), scope->text());
    }

    // ---- US3: without a record nothing is sent, and there is a way on ----

    void unwritableRecordSendsNothing_data() {
        QTest::addColumn<QString>("inTheWay");  // a file lies where the studio needs this folder
        QTest::newRow("the record's folder") << "compose-calls";
        QTest::newRow("the window's sign of life") << "compose-calls/running";
    }
    void unwritableRecordSendsNothing() {
        QFETCH(QString, inTheWay);
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        put(s.at(inTheWay), "a file");
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const QString folder = inTheWay == "compose-calls" ? r.folder() : r.running(s.w->spendPeriod().toStdString());
        const QString said = press(*s.w);
        QVERIFY2(said.contains(unwritable(folder)), qPrintable(said));
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(!QFileInfo::exists(r.file()) && !QFileInfo::exists(r.sign()));
        QVERIFY(QFile::remove(s.at(inTheWay)));
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
    }

    void busyRecordSendsNothing_data() {
        QTest::addColumn<QString>("held");
        QTest::newRow("another studio writes") << "store";
        QTest::newRow("another studio begins it") << "record lock";
    }
    void busyRecordSendsNothing() {
        QFETCH(QString, held);
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        std::unique_ptr<Holding> store;
        std::unique_ptr<ws::ProjectLock> lock;
        if (held == "store") {
            r.leave(kOldPeriod, 0, false);
            store = std::make_unique<Holding>(r.file(), false);
            QVERIFY(store->works());
        } else {
            QVERIFY(QDir().mkpath(r.folder()));
            auto taken = ws::ProjectLock::tryAcquire(r.folder().toStdString(), "test");
            QVERIFY(taken.ok() && taken->lock);
            lock = std::move(taken->lock);
        }
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const QString said = press(*s.w);
        QVERIFY2(said.contains(busy(r)), qPrintable(said));
        QCOMPARE(s.requests.count(), 0);
        QCOMPARE(r.rows().size(), std::size_t(0));
        store.reset();
        lock.reset();
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
    }

    void missingRecordSendsNothing() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        for (int start = 0; start < 2; ++start) {
            s.w.reset();
            for (const char* side : {"", "-wal", "-shm"}) QFile::remove(r.file() + side);
            QVERIFY(!QFileInfo::exists(r.file()) && QFileInfo::exists(r.sign()));
            s.open(noFolder());
            if (QTest::currentTestFailed()) return;
            QCOMPARE(press(*s.w), missing(r));
            QCOMPARE(s.requests.count(), 1);
            QVERIFY(!QFileInfo::exists(r.file()));
        }
    }

    // The record goes while the window that uses it is open: no new one is begun behind the person's back.
    void goneWhileOpenSendsNothing() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        for (const char* side : {"", "-wal", "-shm"}) QFile::remove(r.file() + side);
        QVERIFY(!QFileInfo::exists(r.file()));
        QVERIFY(QFile::remove(r.sign()));  // even without the sign this window knows
        const QString said = press(*s.w);
        QVERIFY2(said.contains(missing(r)), qPrintable(said));
        QCOMPARE(s.requests.count(), 1);
        QVERIFY(!QFileInfo::exists(r.file()));
    }

    void damagedRecordSendsNothing_data() {
        QTest::addColumn<QString>("how");
        for (const char* how : {"not a database", "another program", "no tables with the sign", "no version", "a damaged page of requests", "a damaged later page of requests", "a damaged row"})
            QTest::newRow(how) << how;
    }
    void damagedRecordSendsNothing() {
        QFETCH(QString, how);
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        damage(r, how);
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        QCOMPARE(press(*s.w), damaged(r));
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(bytesOf(r.file()) == before);
        QCOMPARE(r.putAside(), QStringList());
    }

    // A good store without any period, although the sign says that there were entries.
    void emptiedRecordSendsNothing() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        QVERIFY(QDir().mkpath(r.folder()));
        QVERIFY(r.store(true));
        put(r.sign(), "begun\n");
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        QCOMPARE(press(*s.w), missing(r));
        QCOMPARE(s.requests.count(), 0);
    }

    void newerRecordSendsNothing() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        damage(r, "newer");
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        QCOMPARE(press(*s.w), newer(r));
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(bytesOf(r.file()) == before);
        // The way on that the text names: a song folder, whose own record holds the request (SC-003).
        Person person;
        person.other = QMessageBox::Discard;  // "The song has unsaved changes."
        const auto attached = s.w->document()->attachWorkspace(s.at("song.mgworkspace"), "Night Drive");
        QVERIFY2(attached.ok(), attached.ok() ? "" : attached.error().message.c_str());
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        QCOMPARE(s.songRecord().size(), std::size_t(1));
        QVERIFY(bytesOf(r.file()) == before);
    }

    void startNamesTheUnusableRecord_data() {
        QTest::addColumn<QString>("how");
        QTest::addColumn<QString>("words");  // %1: the file
        const QString gone = "The cost record for songs without a song folder (%1) is missing or can't be read, so Compose with Claude sends nothing for such songs. "
                             "At this start it can't be shown whether an earlier request may have been billed. Put a good copy back, or open a song without a song "
                             "folder and choose Start a new count beside your limits.";
        QTest::newRow("missing") << "missing" << gone;
        QTest::newRow("damaged") << "not a database" << gone;
        QTest::newRow("newer") << "newer"
                               << "The cost record for songs without a song folder (%1) was written by a newer version of MidiGenesis, so Compose with Claude sends "
                                  "nothing for such songs here. Use that version, or make a song folder with File > New song...";
        QTest::newRow("can't be opened") << "can't be opened"
                                         << "The cost record for songs without a song folder (%1) can't be opened or written at the moment, so Compose with Claude "
                                            "sends nothing for such songs until that works. At this start it can't be shown whether an earlier request may have been "
                                            "billed.";
        QTest::newRow("busy") << "busy" << "";  // another studio is using it, which is no fault
    }
    // Every start says it again, each state in its own words, and no box opens.
    void startNamesTheUnusableRecord() {
        QFETCH(QString, how);
        QFETCH(QString, words);
        StudioWindow s;
        const Record r(s);
        std::unique_ptr<Unreadable> closed;
        std::unique_ptr<Holding> held;
        if (how == "missing") put(r.sign(), "begun\n");
        else if (how == "can't be opened" || how == "busy") r.leave(kOldPeriod, 0, false);
        else damage(r, how);
        if (how == "can't be opened") closed = std::make_unique<Unreadable>(r.file());
        if (how == "busy") held = std::make_unique<Holding>(r.file(), true);
        if (QTest::currentTestFailed()) return;
        if (closed && !closed->works()) QSKIP("this account can read every file");
        if (held) QVERIFY(held->works());
        Person person;
        for (int start = 0; start < 2; ++start) {
            s.open(started(noFolder()));
            if (QTest::currentTestFailed()) return;
            letItStart();
            const QString said = s.w->statusBar()->currentMessage();
            if (words.isEmpty()) QVERIFY2(!said.contains("cost record"), qPrintable(said));
            else {  // behind what the window says there already, and only once
                QVERIFY2(said.endsWith(words.arg(shown(r.file()))), qPrintable(said));
                QCOMPARE(said.count(shown(r.file())), 1);
            }
            s.w.reset();
        }
        QCOMPARE(person.texts, QStringList());
    }

    // An install that never used Compose with Claude: the start makes and says nothing, and the first request goes.
    void firstRequestEverGoes() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        Person person;
        s.open(started(noFolder(5)));
        if (QTest::currentTestFailed()) return;
        letItStart();
        QCOMPARE(person.texts, QStringList());
        QVERIFY2(!s.w->statusBar()->currentMessage().contains("cost record"), qPrintable(s.w->statusBar()->currentMessage()));
        QVERIFY(!QFileInfo::exists(r.folder()) && !QFileInfo::exists(r.sign()));
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        QCOMPARE(r.rows().size(), std::size_t(1));
    }

    // A model on this computer costs nothing per request: it goes on and leaves the record alone.
    void localModelGoesOn() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        damage(r, "not a database");
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        Start how;
        how.workspace = false;
        how.way = Way::Local;
        s.open(how);
        if (QTest::currentTestFailed()) return;
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QVERIFY(bytesOf(r.file()) == before);
        QVERIFY(!QFileInfo::exists(r.sign()));
    }

    // The record of an older version is brought to the new form with a safety copy, and Compose goes on.
    void olderRecordGoesOn() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        olderStore(r.file());
        if (QTest::currentTestFailed()) return;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QCOMPARE(r.rows().size(), std::size_t(1));
        QVERIFY(!QDir(r.folder() + "/" + QString::fromLatin1(ws::kMigrationBackupDirectoryName)).entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
    }

    // A studio that ended between making the file and its first entry.
    void emptyFileWithoutTheSignIsTheFirstTime() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        put(r.file(), "");
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const QString note = press(*s.w);
        QVERIFY2(s.requests.count() == 1, qPrintable(note));
        QCOMPARE(r.rows().size(), std::size_t(1));
    }

    // Another program keeps the file closed for a moment: nothing is sent and nothing is replaced; then it goes on with the same record.
    void unreadableForAMomentIsKept() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        r.leave(kOldPeriod, 1, false);
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        Person person(QMessageBox::Yes);
        {
            Unreadable closed(r.file());
            if (!closed.works()) QSKIP("this account can read every file");
            QCOMPARE(press(*s.w), notNow(r));
            QCOMPARE(newCount(*s.w), newCountRefused(r));
        }
        QCOMPARE(person.texts, QStringList());
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(bytesOf(r.file()) == before);
        QCOMPARE(r.putAside(), QStringList());
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        QCOMPARE(r.rows().size(), std::size_t(2));
    }

    // The story's own path: refused, one question, Yes; the damaged file is kept beside the new record and the next request goes.
    void newCountReplacesADamagedRecord() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        damage(r, "not a database");
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        QCOMPARE(press(*s.w), damaged(r));
        Person person(QMessageBox::Yes);
        const QString said = newCount(*s.w);
        QVERIFY2(newCountStarted(said), qPrintable(said));
        QCOMPARE(person.texts.size(), 1);
        QVERIFY2(person.texts[0].startsWith(question(r)), qPrintable(person.texts[0]));
        QCOMPARE(r.putAside().size(), 1);
        QVERIFY(bytesOf(QDir(r.folder()).filePath(r.putAside().at(0))) == before);
        QCOMPARE(s.requests.count(), 0);
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        QCOMPARE(r.rows().size(), std::size_t(1));
        const QString note = press(*s.w);  // the new record counts
        QVERIFY2(note.contains("limit of 1"), qPrintable(note));
        QCOMPARE(s.requests.count(), 1);
    }

    // No, and the close button: nothing changes, this window's own count included.
    void newCountRefusedChangesNothing() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(usedInWindow(*s.w), 1);
        for (const char* side : {"", "-wal", "-shm"}) QFile::remove(r.file() + side);
        put(r.file(), "damaged");
        if (QTest::currentTestFailed()) return;
        for (const auto answer : {QMessageBox::No, QMessageBox::NoButton}) {
            Person person(answer);
            QCOMPARE(newCount(*s.w), QString("Nothing was changed."));
            QCOMPARE(person.texts.size(), 1);
        }
        QCOMPARE(usedInWindow(*s.w), 1);
        QCOMPARE(bytesOf(r.file()), QByteArray("damaged"));
        QCOMPARE(r.putAside(), QStringList());
    }

    void newCountLeavesANewerRecord() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(usedInWindow(*s.w), 1);
        sql(r.file(), {"PRAGMA user_version = 999", "PRAGMA wal_checkpoint(TRUNCATE)"});
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(r.file());
        Person person(QMessageBox::Yes);
        const QString said = newCount(*s.w);
        const QString rest = QStringLiteral(" UTC. The cost record for songs without a song folder (%1) was written by a newer version of MidiGenesis and was left as it "
                                            "is, so Compose with Claude still sends nothing for such songs. Use that version, or make a song folder with File > New "
                                            "song...").arg(shown(r.file()));
        QVERIFY2(said.startsWith("A new count of this window started at 2") && said.endsWith(rest), qPrintable(said));
        QCOMPARE(person.texts, QStringList());
        QCOMPARE(usedInWindow(*s.w), 0);
        QVERIFY(bytesOf(r.file()) == before);
        QCOMPARE(press(*s.w), newer(r));
        QCOMPARE(s.requests.count(), 1);
    }

    void newCountLeavesABusyRecord() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        Person person(QMessageBox::Yes);
        {
            Holding held(r.file(), false);
            QVERIFY(held.works());
            QCOMPARE(newCount(*s.w), newCountRefused(r));
        }
        QCOMPARE(person.texts, QStringList());
        QCOMPARE(usedInWindow(*s.w), 1);
        QCOMPARE(r.putAside(), QStringList());
        QVERIFY(newCountStarted(newCount(*s.w)));
        QCOMPARE(usedInWindow(*s.w), 0);
    }

    void newCountFailuresAreSaid_data() {
        QTest::addColumn<QString>("how");
        for (const char* how : {"the file stays open", "a side file stays open", "no new record, damaged", "no new record, missing"}) QTest::newRow(how) << how;
    }
    void newCountFailuresAreSaid() {
        QFETCH(QString, how);
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        put(r.sign(), "begun\n");
        const QString wal = r.file() + "-wal";
        // A folder where the new store needs a file. macOS and Linux can't open the damaged file beside a folder with the first name, so it
        // would not count as damaged there.
#ifdef Q_OS_WIN
        const QString blocked = wal;
#else
        const QString blocked = how.contains("damaged") ? r.file() + "-shm" : wal;
#endif
        const QByteArray bad(8192, 'x');
        if (!how.contains("missing")) put(r.file(), bad);
        if (how.contains("stays open")) put(wal, "a side file");
        else QVERIFY(QDir().mkpath(blocked));
        if (QTest::currentTestFailed()) return;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        QFile open(how == "the file stays open" ? r.file() : wal);
        if (how.contains("stays open")) {
#ifndef Q_OS_WIN
            QSKIP("only Windows refuses to rename an open file");
#endif
            QVERIFY(open.open(QIODevice::ReadOnly));
        }
        Person person(QMessageBox::Yes);
        const QString said = newCount(*s.w);
        QCOMPARE(person.texts.size(), 1);
        if (how.contains("stays open")) {
            QCOMPARE(said, QStringLiteral("Nothing was changed: the damaged cost record (%1) could not be renamed. Another MidiGenesis studio or another program may be "
                                          "using it. Close it and choose Start a new count again.").arg(shown(r.file())));
            QCOMPARE(r.putAside(), QStringList());  // all names as before
            QVERIFY(bytesOf(r.file()) == bad);
            QCOMPARE(bytesOf(wal), QByteArray("a side file"));
            open.close();
            QCOMPARE(press(*s.w), damaged(r));
        } else {
            QCOMPARE(said, QStringLiteral("The new cost record (%1) could not be written, so Compose with Claude still sends nothing for songs without a song folder. %2Make "
                                          "sure that MidiGenesis can write to that folder, and choose Start a new count again.")
                               .arg(shown(r.file()), how.contains("damaged") ? "The damaged file was kept beside it. " : ""));
            QCOMPARE(r.putAside().size(), how.contains("damaged") ? 1 : 0);
            QCOMPARE(press(*s.w), missing(r));
            QVERIFY(QDir().rmdir(blocked));
        }
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(newCountStarted(newCount(*s.w)));  // the way on that the sentence names
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
    }

    // Part of the record can be read: the question names those requests first, and says that there may be others.
    void questionNamesTheCutOffRequest() {
        StudioWindow s;
        const Record r(s);
        r.leave(kOldPeriod, 12, true);
        damage(r, "a damaged row");  // a request of another period
        if (QTest::currentTestFailed()) return;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        Person person(QMessageBox::No);
        QCOMPARE(newCount(*s.w), QString("Nothing was changed."));
        QCOMPARE(person.texts.size(), 1);
        const QString& text = person.texts[0];
        static const QRegularExpression first(
            R"(These requests of Compose with Claude have no recorded end\. They may have been billed:\nmodel-1, \d{4}-\d\d-\d\d \d\d:\d\d UTC\nmodel-2, )");
        QVERIFY2(text.startsWith(question(r)) && text.contains(first), qPrintable(text));
        QVERIFY2(text.contains("\nmodel-10, ") && !text.contains("\nmodel-11, ") && text.contains("\nand 2 more"), qPrintable(text));
        QVERIFY2(text.endsWith(kUnclear), qPrintable(text));
        for (const auto& a : r.rows()) QCOMPARE(a.state, ws::AttemptState::Dispatched);  // the question changes nothing
    }

    void questionSaysWhatItCannotRead_data() {
        QTest::addColumn<QString>("how");
        QTest::newRow("missing") << "missing";
        QTest::newRow("damaged") << "not a database";
    }
    void questionSaysWhatItCannotRead() {
        QFETCH(QString, how);
        StudioWindow s;
        const Record r(s);
        if (how == "missing") put(r.sign(), "begun\n");
        else damage(r, how);
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        Person person(QMessageBox::No);
        (void)newCount(*s.w);
        QCOMPARE(person.texts.size(), 1);
        QVERIFY2(person.texts[0].startsWith(question(r)) && person.texts[0].endsWith(kUnclear), qPrintable(person.texts[0]));
        QVERIFY2(!person.texts[0].contains("These requests"), qPrintable(person.texts[0]));
    }

    // ---- US4: two studios at once ----

    // Another studio's request is on its way while this one starts: it is neither named nor changed, it counts, and its answer is entered.
    void runningStudioIsLeftAlone() {
        QTemporaryDir t;
        const QDir dir(t.path());
        QProcess child;
        startChild(child, t.path(), "childHoldsARequest");
        if (QTest::currentTestFailed()) return;
        QTRY_VERIFY_WITH_TIMEOUT(dir.exists("asked.txt") || child.state() == QProcess::NotRunning, 240000);
        QVERIFY2(dir.exists("asked.txt"), "the child ended before its request left");

        StudioWindow s;
        const Record r(t.path());
        Person person;
        Start how = started(noFolder(1));
        how.install = t.path();
        s.open(how);
        if (QTest::currentTestFailed()) return;
        letItStart();
        QCOMPARE(person.texts, QStringList());
        QCOMPARE(r.rows().size(), std::size_t(1));
        QCOMPARE(r.rows()[0].state, ws::AttemptState::Dispatched);
        const QString note = press(*s.w);
        QVERIFY2(note.contains("(your songs without a song folder used 1 in the studio since "), qPrintable(note));
        QCOMPARE(s.requests.count(), 0);
        put(dir.filePath("go.txt"), "go");
        QVERIFY(child.waitForFinished(120000));
        QVERIFY(dir.exists("ended.txt"));
        QCOMPARE(r.rows().size(), std::size_t(1));
        QCOMPARE(r.rows()[0].state, ws::AttemptState::Completed);
        s.w.reset();
        s.open(how);
        letItStart();
        QCOMPARE(person.texts, QStringList());
    }

    // The window is closed while its request is on its way: its sign of life stays until the answer is entered.
    void answerAfterAWindowClosed() {
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        std::atomic<bool> away{false}, closing{false}, heldAtTheEnd{false};
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        const std::string running = r.running(s.w->spendPeriod().toStdString()).toStdString();
        s.requests.onSend = [&] {
            away = true;
            for (int i = 0; i < 6000 && !closing; ++i) QThread::msleep(10);
            QThread::msleep(500);  // the window is ending meanwhile
            const auto probe = ws::probeLock(running);
            heldAtTheEnd = probe.ok() && probe->held;
        };
        QVERIFY(s.w->composeWithProvider("synthwave at 100 bpm in E minor", 3, "Night Drive") > 0);
        QTRY_VERIFY_WITH_TIMEOUT(away, 60000);
        closing = true;
        s.w.reset();
        QVERIFY(heldAtTheEnd);
        const auto rows = r.rows();
        QCOMPARE(rows.size(), std::size_t(1));
        QVERIFY(rows[0].usageKnown);
        QVERIFY(rows[0].state != ws::AttemptState::Dispatched && rows[0].state != ws::AttemptState::Uncertain);
        QVERIFY(!QFileInfo::exists(QString::fromStdString(running)));
        s.requests.onSend = {};
        Person person;
        s.open(started(noFolder()));
        letItStart();
        QCOMPARE(person.texts, QStringList());
    }

    // Two windows of one install ask at the same moment for the last free request: one goes, 20 times.
    void lastRequestGoesOnce() {
        StudioWindow a, b;
        a.requests.answer = b.requests.answer = kPlan;
        a.open(noFolder(1));
        Start how = noFolder(1);
        how.install = a.d.path();
        b.open(how);
        if (QTest::currentTestFailed()) return;
        for (int i = 1; i <= 20; ++i) {
            const int first = a.w->composeWithProvider("synthwave at 100 bpm in E minor", 3, "One");
            const int second = b.w->composeWithProvider("synthwave at 100 bpm in E minor", 3, "Two");
            QVERIFY(first > 0 && second > 0);
            QVERIFY(a.w->jobs()->waitFor(first, 60000) && b.w->jobs()->waitFor(second, 60000));
            QTest::qWait(50);
            QCOMPARE(a.requests.count() + b.requests.count(), i);
            QTest::qWait(5);  // the new count starts after the last row
            QVERIFY(newCountStarted(newCount(*a.w)) && newCountStarted(newCount(*b.w)));
            QTest::qWait(5);
        }
        QCOMPARE(Record(a).rows().size(), std::size_t(20));
    }

    // Both see the damaged record. While the second one's question is open, the first one replaces it and sends. The Yes of the second then finds a
    // good record: it starts the count again and replaces nothing.
    void twoStudiosReplaceOnce() {
        StudioWindow a, b;
        a.requests.answer = b.requests.answer = kPlan;
        const Record r(a);
        damage(r, "not a database");
        a.open(noFolder());
        Start how = noFolder();
        how.install = a.d.path();
        b.open(how);
        if (QTest::currentTestFailed()) return;
        Person person(QMessageBox::Yes);
        QString first;
        person.before = [&] {
            first = newCount(*a.w);
            (void)press(*a.w);
        };
        const QString second = newCount(*b.w);
        QCOMPARE(person.texts.size(), 2);
        QVERIFY2(newCountStarted(first) && newCountStarted(second), qPrintable(first + " / " + second));
        QCOMPARE(a.requests.count(), 1);
        QCOMPARE(r.rows().size(), std::size_t(1));  // the first one's request is still there
        QCOMPARE(r.putAside().size(), 1);
        (void)press(*b.w);
        QCOMPARE(b.requests.count(), 1);
        QCOMPARE(r.rows().size(), std::size_t(2));
    }

    // ---- US5: Start a new count works without a song folder ----

    // The Yes is there, but another studio is replacing the record: this one waits, and then changes nothing. When a good record lies there
    // by the time it gets its turn, that one stays, and only its count starts again (SC-008).
    void yesWaitsForAnotherReplacement_data() {
        QTest::addColumn<bool>("putBack");
        QTest::newRow("the other one doesn't end") << false;
        QTest::newRow("the other one leaves a good record") << true;
    }
    void yesWaitsForAnotherReplacement() {
        QFETCH(bool, putBack);
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder());
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(r.rows().size(), std::size_t(1));
        sql(r.file(), {"PRAGMA wal_checkpoint(TRUNCATE)"});
        const QByteArray good = bytesOf(r.file());
        for (const char* side : {"", "-wal", "-shm"}) QFile::remove(r.file() + side);
        put(r.file(), "damaged");
        if (QTest::currentTestFailed()) return;
        std::unique_ptr<ws::ProjectLock> other;
        std::unique_ptr<QThread> ends;
        Person person(QMessageBox::Yes);
        person.before = [&] {
            auto taken = ws::ProjectLock::tryAcquire(r.folder().toStdString(), "test");
            QVERIFY(taken.ok() && taken->lock);
            other = std::move(taken->lock);
            if (!putBack) return;
            ends.reset(QThread::create([&] {  // while the window waits for its turn
                QThread::msleep(1500);
                QFile f(r.file());
                if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) f.write(good);
                f.close();
                other.reset();
            }));
            ends->start();
        };
        const QString said = newCount(*s.w);
        if (ends) QVERIFY(ends->wait(30000));
        if (QTest::currentTestFailed()) return;
        QCOMPARE(person.texts.size(), 1);
        QCOMPARE(r.putAside(), QStringList());
        if (putBack) {
            QVERIFY2(newCountStarted(said), qPrintable(said));
            QCOMPARE(r.rows().size(), std::size_t(1));  // the request of the good record
            QCOMPARE(usedInWindow(*s.w), 0);
        } else {
            QCOMPARE(said, newCountRefused(r));
            QCOMPARE(bytesOf(r.file()), QByteArray("damaged"));
            QCOMPARE(usedInWindow(*s.w), 1);
        }
        QCOMPARE(s.requests.count(), 1);
    }

    void newCountWithoutAFolder_data() {
        QTest::addColumn<bool>("parameters");
        QTest::newRow("Provider studio") << false;
        QTest::newRow("Provider parameters") << true;
    }
    void newCountWithoutAFolder() {
        QFETCH(bool, parameters);
        StudioWindow s;
        s.requests.answer = kPlan;
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        if (parameters) connectedModel(s);
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        s.w.reset();
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        const QString refused = press(*s.w);
        QVERIFY2(refused.contains("(your songs without a song folder used 1 in the studio since "), qPrintable(refused));
        QTest::qWait(5);  // the new count starts after the last row
        Person person(QMessageBox::Yes);
        QString said;
        if (parameters) {
            auto* page = parametersPage(s);
            QVERIFY(page);
            page->findChild<QPushButton*>("paramsNewCount")->click();
            said = page->findChild<QLabel*>("paramsNewCountSays")->text();
        } else {
            said = newCount(*s.w);
        }
        QVERIFY2(newCountStarted(said), qPrintable(said));
        QCOMPARE(person.texts, QStringList());  // a good record needs no question
        QCOMPARE(s.requests.count(), 1);
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 2);
        QCOMPARE(Record(s).rows().size(), std::size_t(2));  // what was spent stays entered
    }

    // With a song folder the button is about that song, whatever the state of the shared record.
    void newCountOfASongFolderOnly_data() {
        QTest::addColumn<bool>("bad");
        QTest::newRow("a good shared record") << false;
        QTest::newRow("a damaged shared record") << true;
    }
    void newCountOfASongFolderOnly() {
        QFETCH(bool, bad);
        StudioWindow s;
        const Record r(s);
        s.requests.answer = kPlan;
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 1);
        s.w.reset();
        if (bad) put(r.file(), "damaged");
        const QByteArray before = bytesOf(r.file());
        Start folder = noFolder(1);
        folder.workspace = true;
        s.open(folder);
        if (QTest::currentTestFailed()) return;
        Person person(QMessageBox::Yes);
        const QString said = newCount(*s.w);
        QVERIFY2(said.startsWith("A new count of this song and this window started at "), qPrintable(said));
        QCOMPARE(person.texts, QStringList());
        QVERIFY(bytesOf(r.file()) == before);
        s.w.reset();
        s.open(noFolder(1));
        if (QTest::currentTestFailed()) return;
        const QString refused = press(*s.w);
        if (bad) QCOMPARE(refused, damaged(r));
        else QVERIFY2(refused.contains("(your songs without a song folder used 1 in the studio since "), qPrintable(refused));
        QCOMPARE(s.requests.count(), 1);
    }

    // A song folder: 60 requests are in the list and only the first ones can be read. The limit is 50, so a count of those would make room.
    void requestsReadInPartMakeNoRoom_data() {
        QTest::addColumn<bool>("periods");
        QTest::newRow("the list of requests") << false;
        QTest::newRow("the list of periods") << true;
    }
    void requestsReadInPartMakeNoRoom() {
        QFETCH(bool, periods);
        QTemporaryDir d;
        const QString file = d.filePath("song.sqlite");
        {
            auto made = songStore(file);
            QVERIFY(made && ws::WorkspaceService::create(*made, "Song").ok());
            enterRequests(*made, kOldPeriod, periods ? 1 : 60, true);
            for (int i = 1; periods && i < 60; ++i)  // one request in each period
                enterRequests(*made, QStringLiteral("studio 2026-12-27 10:00:00.000Z %1").arg(i, 12, 16, QLatin1Char('0')).toStdString(), 1, true);
            if (QTest::currentTestFailed()) return;
        }
        ws::ReservationRequest next = oneRequest(kOldPeriod, "model-next");
        next.span.emplace();
        next.span->way = "claude";
        next.span->maxRequests = 50;
        {
            auto good = songStore(file);
            const auto no = ws::ProviderBudgetLedger(*good).reserve(next);
            QVERIFY(!no.ok());
            QCOMPARE(no.error().code, std::string(ws::kSongExceededCode));
        }
        damagePage(file, periods ? QStringLiteral("provider_budgets") : QStringLiteral("provider_attempts"), true);
        if (QTest::currentTestFailed()) return;
        auto bad = songStore(file);
        QVERIFY(bad);
        ws::ProviderBudgetLedger ledger(*bad);
        const auto no = ledger.reserve(next);
        QVERIFY2(!no.ok(), "a request got room from a list that was read only in part");
        QCOMPARE(no.error().code, std::string("ws.store.corrupt"));
        const auto count = ledger.startNewSongCount(kOldPeriod, ws::Actor::user());
        QVERIFY2(!count.ok(), "a new count was started from a list that was read only in part");
        QCOMPARE(count.error().code, std::string("ws.store.corrupt"));
        if (!periods) QVERIFY(!ledger.usage(kOldPeriod).ok());
        auto rd = bad->read();
        QVERIFY(rd.ok());
        const auto events = rd.value()->events(1000);
        QVERIFY(events.ok());
        QVERIFY(std::none_of(events->begin(), events->end(), [](const auto& e) { return e.kind == ws::kSongCountRestartedKind; }));
    }

    // Opening never depends on these lists: the song is there, read-only as every damaged song, and nothing is sent.
    void songOpensWithADamagedList_data() {
        QTest::addColumn<QString>("table");
        QTest::newRow("requests") << "provider_attempts";
        QTest::newRow("events") << "events";
    }
    void songOpensWithADamagedList() {
        QFETCH(QString, table);
        StudioWindow s;
        s.requests.answer = kPlan;
        Start folder = noFolder();
        folder.workspace = true;
        s.open(folder);
        if (QTest::currentTestFailed()) return;
        QVERIFY(s.w->document()->attached());
        const std::string title = s.w->document()->comp().title;
        const QString file = s.database();
        s.w.reset();
        {
            auto store = songStore(file);
            QVERIFY(store);
            if (table == "provider_attempts") enterRequests(*store, kOldPeriod, 60, true);
            else {  // events about the newest version, which Undo reads at the opening
                std::string head;
                {
                    auto rd = store->read();
                    QVERIFY(rd.ok());
                    const auto branches = rd.value()->branches();
                    QVERIFY(branches.ok() && !branches->empty() && branches->front().head);
                    head = branches->front().head->str();
                }
                auto tx = store->write();
                QVERIFY(tx.ok());
                for (int i = 0; i < 60; ++i) {
                    auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
                    QVERIFY(id.ok());
                    QVERIFY(tx.value()->appendEvent(ws::EventRecord{id.value(), "test.note", head, "{\"text\":\"" + std::string(300, 'x') + "\"}", ws::UtcTime{1'766'826'000'000 + i}}).ok());
                }
                QVERIFY(tx.value()->commit().ok());
            }
            if (QTest::currentTestFailed()) return;
        }
        damagePage(file, table, true);
        if (QTest::currentTestFailed()) return;
        const QByteArray before = bytesOf(file);
        Person person;
        s.open(folder);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.w->document()->attached(), qPrintable(s.w->statusBar()->currentMessage()));
        QVERIFY(!s.w->document()->songDamage().problems.isEmpty());
        QCOMPARE(s.w->document()->comp().title, title);
        (void)press(*s.w);
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(bytesOf(file) == before);
    }

    // The activity list counts what a cancelled session still sent. A period that it can't read for that is named, also when it isn't the newest.
    void activityNamesTheUnreadablePeriod() {
        QTemporaryDir d;
        const QString file = d.filePath("song.sqlite");
        const std::string newer = "studio 2026-12-28 10:00:00.000Z 0123456789ac";
        {
            auto made = songStore(file);
            QVERIFY(made);
            auto song = ws::WorkspaceService::create(*made, "Song");
            QVERIFY(song.ok());
            auto person = ws::DocumentBridge::attach(song.value());
            QVERIFY(person.ok() && person->edit(mgtest::modeSong(), "seed").ok());
            orch::SessionService sessions(*made, ws::processIdGenerator());
            const auto id = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
            QVERIFY(id.ok() && sessions.cancel(id.value(), orch::TaskActor::user(), "stop").ok());
            enterRequests(*made, kOldPeriod, 60, true);
            enterRequests(*made, newer, 1, true);
            if (QTest::currentTestFailed()) return;
        }
        damagePage(file, QStringLiteral("provider_attempts"), true);
        if (QTest::currentTestFailed()) return;
        auto store = songStore(file);
        QVERIFY(store);
        auto song = ws::WorkspaceService::open(*store);
        QVERIFY(song.ok());
        orch::SessionService sessions(*store, ws::processIdGenerator());
        const auto a = orch::buildAiActivity(song.value(), sessions);
        QVERIFY2(a.ok(), a.ok() ? "" : a.error().message.c_str());
        QVERIFY(a->cost && a->cost->label == newer);
        QCOMPARE(std::count_if(a->notes.begin(), a->notes.end(), [](const std::string& n) { return n.rfind("budget period " + kOldPeriod + " could not be read: ", 0) == 0; }), 1);
    }
};

MG_QTEST_MAIN(test_mg5309_compose_record, TestMg5309ComposeRecord)
#include "test_mg5309_compose_record.moc"
