// MG-5235: a song file of an older version is upgraded only after the person said so. The person's way: the studio window
// (offscreen, with the questions that launch() turns on) opens a song folder at the start, from the start screen's recent
// songs and over another song; the question box is answered by a timer with its own buttons and keys. The command line and
// the tool server ask nothing; they write one line. Every song is made here from the committed version-10 archive, in the
// test's own temporary folder; "unchanged" is the SHA-256 of the song file and no folder migration-backups. Nothing is
// contacted. The file builds on the code before MG-5235 too (spec SC-005), so it uses only what a person sees.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
// The texts of the spec (W1 to W5), written out here a second time on purpose.
const QString kQuestion = QStringLiteral("This song was saved by an older version of MidiGenesis.");
const QString kUpgrade = QStringLiteral("Upgrade and open");
const QString kDontOpen = QStringLiteral("Don't open");
const QString kCancelled = QStringLiteral("Opening the song workspace was cancelled; nothing was changed.");
const QString kNotOpened = QStringLiteral("The song was not opened. Its song file was not changed.");
const QString kCannotAsk = QStringLiteral(
    "This song was saved by an older version of MidiGenesis and has to be upgraded before it can be opened. This window can't ask you, so the "
    "song was not opened. Its song file was not changed.");
QString questionDetails(const QString& song) {
    return QStringLiteral("To open it here, its song file has to be upgraded. After that, older versions of MidiGenesis can't open this song any "
                          "more.\n\nBefore the upgrade, a copy of the song file as it is now is kept in this folder:\n%1\n\nIf you don't open it, "
                          "the song file stays exactly as it is.")
        .arg(QDir::toNativeSeparators(QDir(song).absoluteFilePath(QStringLiteral("migration-backups"))));
}

QString songFile(const QString& song) { return QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }
QByteArray hashOf(const QString& file) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}
QStringList copiesOf(const QString& song) {
    const QDir root(QDir(song).filePath(QStringLiteral("migration-backups")));
    QStringList out;
    for (const QString& n : root.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) out << root.absoluteFilePath(n);
    return out;
}
// The song file as it is on the disk, and that no copy was made.
struct Before {
    QString song;
    QByteArray hash;
    explicit Before(const QString& s) : song(s), hash(hashOf(songFile(s))) {}
    bool same() const { return !hash.isEmpty() && hashOf(songFile(song)) == hash && !QFileInfo::exists(QDir(song).filePath("migration-backups")); }
};

// One statement list on a song file through the test's own connection; the file holds everything afterwards.
bool runSql(const QString& file, const std::function<bool(QSqlDatabase&)>& work) {
    static int n = 0;
    const QString name = QStringLiteral("mg5235_%1").arg(++n);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(file);
        ok = db.open() && work(db);
        QSqlQuery checkpoint(db);
        (void)checkpoint.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)"));
        checkpoint.finish();
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}
int fileVersion(const QString& song) {
    int v = -1;
    (void)runSql(songFile(song), [&v](QSqlDatabase& db) {
        QSqlQuery q(db);
        if (q.exec(QStringLiteral("PRAGMA user_version")) && q.next()) v = q.value(0).toInt();
        return true;
    });
    return v;
}
// Version 10 to 11 with the program's own pinned statements for version 11, as the program of that time did it.
bool raiseToEleven(const QString& song) {
    const auto& all = ws::migrations();
    const auto m = std::find_if(all.begin(), all.end(), [](const ws::Migration& x) { return x.version == 11; });
    if (m == all.end()) return false;
    return runSql(songFile(song), [&m](QSqlDatabase& db) {
        QSqlQuery q(db);
        for (const auto& s : ws::splitSqlStatements(std::string(m->sql)))
            if (!q.exec(QString::fromStdString(s))) return false;
        q.prepare(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (11, ?, ?, '2026-11-01T10:00:00.000Z')"));
        q.addBindValue(QString::fromStdString(std::string(m->name)));
        q.addBindValue(QString::fromStdString(std::string(m->sha256)));
        return q.exec();
    });
}
// The song folder `song` with a song file of version 10 (the committed archive) or 11.
bool plantOldSong(const QString& song, int version = 11) {
    QTemporaryDir unpack;
    auto a = ws::inspectArchive(MG_FIXTURE_DIR "/r6/archive/v1-main-01.mgarchive", unpack.filePath("a").toStdString(), ws::sqliteStoreOpener());
    if (!a.ok()) return false;
    if (!QDir().mkpath(song) || !QFile::copy(QString::fromStdString(a->backupDirectory) + "/backup.sqlite", songFile(song)) ||
        !QFile::setPermissions(songFile(song), QFile::ReadOwner | QFile::WriteOwner))
        return false;
    return (version == 10 || raiseToEleven(song)) && fileVersion(song) == version;
}

// As after a crash of the older program: its last change, the song's title `title`, is only in the journal beside the song file.
QString journalFile(const QString& song) { return songFile(song) + QStringLiteral("-wal"); }
bool holds(const QString& file, const QByteArray& text) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) && f.readAll().contains(text);
}
bool plantCrashedSong(const QString& song, const QByteArray& title) {
    const QString running = song + QStringLiteral(".running");  // the older program's folder; its files are copied while they are open
    if (!plantOldSong(running) || !QDir().mkpath(song)) return false;
    const bool planted = runSql(songFile(running), [&](QSqlDatabase& db) {
        QSqlQuery q(db);
        if (!q.exec(QStringLiteral("PRAGMA journal_mode = WAL")) || !q.next() || q.value(0).toString() != QStringLiteral("wal")) return false;
        q.finish();
        if (!q.exec(QStringLiteral("PRAGMA wal_autocheckpoint = 0"))) return false;
        q.finish();
        q.prepare(QStringLiteral("UPDATE workspace SET title = ?"));
        q.addBindValue(QString::fromUtf8(title));
        return q.exec() && q.numRowsAffected() == 1 && QFile::copy(songFile(running), songFile(song)) &&
               QFile::copy(journalFile(running), journalFile(song));
    });
    return planted && QDir(running).removeRecursively() && !holds(songFile(song), title) && holds(journalFile(song), title);
}
QString titleIn(const QString& file) {
    QString title;
    (void)runSql(file, [&title](QSqlDatabase& db) {
        QSqlQuery q(db);
        if (q.exec(QStringLiteral("SELECT title FROM workspace")) && q.next()) title = q.value(0).toString();
        return true;
    });
    return title;
}

MainWindow::Options opts(const QTemporaryDir& d, const QString& song = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = song;
    o.shell = QStringLiteral("studio2");
    o.workspaceRecoveryPrompt = true;  // the window asks its questions, as launch() sets it
    return o;
}

enum class Answer { Upgrade, DontOpen, Enter, Escape, Close };

// Answers the question about the upgrade as told and notes what it said and what the song's folder looked like then. The question
// about an unsaved song gets `unsaved`; any other box gets Escape.
struct Person {
    QStringList order;  // the questions in their order
    int asked = 0;      // the upgrade question
    QString details, title, standard;
    QStringList buttons;
    bool untouched = true;  // the song file had its bytes and there was no copy each time the question was shown
    QPointer<QMessageBox> last;
    QTimer timer;
    Person(const Before& before, Answer answer, QMessageBox::StandardButton unsaved = QMessageBox::Discard) {
        QObject::connect(&timer, &QTimer::timeout, [this, before, answer, unsaved] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == last) return;
            last = box;
            if (box->text() != kQuestion) {
                if (QAbstractButton* b = box->button(unsaved)) {
                    order << QStringLiteral("unsaved song");
                    b->click();
                } else {
                    order << box->text();
                    QTest::keyClick(box, Qt::Key_Escape);
                }
                return;
            }
            order << QStringLiteral("upgrade");
            ++asked;
            untouched = untouched && before.same();
            details = box->informativeText();
            title = box->windowTitle();
            buttons.clear();
            QAbstractButton* upgrade = nullptr;
            QAbstractButton* dontOpen = nullptr;
            for (QAbstractButton* b : box->buttons()) {
                const QString t = b->text().remove(QLatin1Char('&'));
                buttons << t;
                if (t == kUpgrade) upgrade = b;
                if (t == kDontOpen) dontOpen = b;
            }
            standard = box->defaultButton() ? box->defaultButton()->text().remove(QLatin1Char('&')) : QString();
            if (answer == Answer::Upgrade && upgrade) return upgrade->click();
            if (answer == Answer::DontOpen && dontOpen) return dontOpen->click();
            if (answer == Answer::Enter) return QTest::keyClick(box, Qt::Key_Return);
            if (answer == Answer::Close) return (void)box->close();
            QTest::keyClick(box, Qt::Key_Escape);
        });
        timer.start(20);
    }
};

// Start screen > the song in the recent list > Open. What the start screen said, "" when the song was opened.
QString openRecent(MainWindow& w, const QTemporaryDir& d, const QString& song) {
    {
        QSettings recent(d.filePath("settings.recent.ini"), QSettings::IniFormat);
        shell::RecentSongs list;
        list.add(song.toStdString());
        recent.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), QString::fromStdString(list.encode()));
        recent.sync();
    }
    w.show();
    w.findChild<QAction*>("actionStartScreen")->trigger();
    StartScreenDialog* start = w.studioShell()->startScreen();
    if (!start || start->recentList()->count() < 1) return QStringLiteral("no recent song on the start screen");
    start->recentList()->setCurrentRow(0);
    if (!start->openRecentButton()->isEnabled()) return QStringLiteral("the recent song cannot be opened");
    start->openRecentButton()->click();
    const QString said = start->isVisible() ? start->announcementLabel()->text() : QString();
    if (start->isVisible()) start->reject();
    return said;
}

Composition unsavedSong() {
    Composition c;
    c.title = "Not saved";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.notes.push_back({c.allocateId(), 0, 480, 72, 90});
    c.tracks.push_back(t);
    return c;
}
int firstPitch(MainWindow& w) {
    const Composition& c = w.document()->comp();
    return c.tracks.empty() || c.tracks[0].notes.empty() ? -1 : c.tracks[0].notes[0].pitch;
}

struct Run {
    int exitCode = -1;
    QByteArray out;
    QStringList err;  // lines
    QStringList notes() const { return err.filter(QStringLiteral("this song's file was upgraded")); }
    QStringList others() const {
        QStringList o = err;
        for (const auto& n : notes()) o.removeAll(n);
        return o;
    }
};
Run runProgram(const QString& program, const QStringList& args, const QString& folder) {
    Run r;
    QProcess p;
    p.setWorkingDirectory(folder);
    p.start(program, args);
    if (!p.waitForStarted(60000)) return r;
    p.closeWriteChannel();  // the tool server ends at the end of its input
    if (!p.waitForFinished(120000)) {
        p.kill();
        p.waitForFinished(10000);
        return r;
    }
    r.exitCode = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    r.out = p.readAllStandardOutput();
    r.err = QString::fromUtf8(p.readAllStandardError()).remove(QLatin1Char('\r')).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    return r;
}
// "" when `line` is W5 for the only copy of `song`, with its full path; else what is wrong.
QString wrongLine(const QString& line, const QString& start, int from, const QString& song) {
    const QString head = start + QStringLiteral("note: this song's file was upgraded from version %1 to version %2; older versions of MidiGenesis can't open it "
                                                "any more. A copy from before the upgrade is in ").arg(from).arg(ws::kSchemaVersion);
    if (!line.startsWith(head)) return QStringLiteral("not the line of the spec: ") + line;
    const QFileInfo named(line.mid(head.size()));
    const QStringList copies = copiesOf(song);
    if (copies.size() != 1) return QStringLiteral("%1 copies").arg(copies.size());
    if (!named.isAbsolute() || named.canonicalFilePath() != QFileInfo(copies.front()).canonicalFilePath()) return QStringLiteral("not the copy: ") + line;
    return {};
}
}  // namespace

class TestMg5235AskBeforeUpgrade : public QObject {
    Q_OBJECT
private slots:
    void startWithSong_data();
    void startWithSong();
    void recentSong();
    void otherSongStays();
    void presentAndNewSongs();
    void heldOrDamaged();
    void copyFails();
    void nobodyToAsk();
    void leftoverJournal_data();
    void leftoverJournal();
    void leftoverJournalUpgraded();
    void commandLineSaysIt();
    void toolServerSaysIt();
};

void TestMg5235AskBeforeUpgrade::startWithSong_data() {
    QTest::addColumn<int>("version");
    QTest::newRow("version 10") << 10;
    QTest::newRow("version 11") << 11;
}

// US1.2, US1.3, US1.4, US1.6: the start with a song asks; Esc leaves everything; the yes upgrades once.
void TestMg5235AskBeforeUpgrade::startWithSong() {
    QFETCH(int, version);
    QTemporaryDir d;
    const QString song = d.filePath("old.mgworkspace");
    QVERIFY(plantOldSong(song, version));
    const Before before(song);
    {
        Person person(before, Answer::Escape);
        MainWindow w(opts(d, song));
        QCOMPARE(person.asked, 1);
        QVERIFY(person.untouched);
        QCOMPARE(person.details, questionDetails(song));
        std::sort(person.buttons.begin(), person.buttons.end());
        QCOMPARE(person.buttons, (QStringList{kDontOpen, kUpgrade}));
        QCOMPARE(person.standard, kDontOpen);
#ifndef Q_OS_MACOS  // macOS shows no title on a message box
        QCOMPARE(person.title, QStringLiteral("Upgrade this song?"));
#endif
        QVERIFY(!w.document()->attached());
        QCOMPARE(w.statusBar()->currentMessage(), kCancelled);
    }
    QVERIFY(before.same());
    QCOMPARE(fileVersion(song), version);
    {
        Person person(before, Answer::Upgrade);
        MainWindow w(opts(d, song));
        QCOMPARE(person.asked, 1);
        QVERIFY(person.untouched);
        QVERIFY(w.document()->attached());
        QVERIFY(!w.document()->workspaceReadOnly());
        QVERIFY(w.close());
    }
    QCOMPARE(fileVersion(song), ws::kSchemaVersion);
    const QStringList copies = copiesOf(song);
    QCOMPARE(copies.size(), 1);
    QVERIFY(QFileInfo(copies.front()).fileName().startsWith(QStringLiteral("pre-v%1-to-v%2-").arg(version).arg(ws::kSchemaVersion)));
    QVERIFY(ws::verifyMigrationBackupFolder(copies.front().toStdString()).ok());
    Person person(before, Answer::Escape);
    MainWindow w(opts(d, song));
    QCOMPARE(person.asked, 0);
    QVERIFY(w.document()->attached());
}

// US1.1, US1.4: the start screen's recent song; each way to say no leaves the file, then the yes opens it.
void TestMg5235AskBeforeUpgrade::recentSong() {
    QTemporaryDir d;
    const QString song = d.filePath("old.mgworkspace");
    QVERIFY(plantOldSong(song));
    const Before before(song);
    MainWindow w(opts(d));
    for (const Answer no : {Answer::DontOpen, Answer::Enter, Answer::Escape, Answer::Close}) {
        Person person(before, no);
        const QString said = openRecent(w, d, song);
        QCOMPARE(person.asked, 1);
        QVERIFY(person.untouched);
        QCOMPARE(person.details, questionDetails(song));
        QCOMPARE(said, kNotOpened);
        QVERIFY(!w.document()->attached());
        QVERIFY2(before.same(), qPrintable(QStringLiteral("answer %1").arg(int(no))));
    }
    Person person(before, Answer::Upgrade);
    QCOMPARE(openRecent(w, d, song), QString());
    QCOMPARE(person.asked, 1);
    QVERIFY(w.document()->attached());
    QCOMPARE(copiesOf(song).size(), 1);
}

// US1.5, FR-006: the question about the unsaved song comes first, and that song is still there after Don't open.
void TestMg5235AskBeforeUpgrade::otherSongStays() {
    QTemporaryDir d;
    const QString song = d.filePath("old.mgworkspace");
    QVERIFY(plantOldSong(song));
    const Before before(song);
    MainWindow w(opts(d));
    QVERIFY(w.document()->setComposition(unsavedSong(), "not saved anywhere"));
    {
        Person person(before, Answer::DontOpen, QMessageBox::Cancel);
        (void)openRecent(w, d, song);
        QCOMPARE(person.order, QStringList(QStringLiteral("unsaved song")));
    }
    Person person(before, Answer::DontOpen, QMessageBox::Discard);
    (void)openRecent(w, d, song);
    QCOMPARE(person.order, QStringList({QStringLiteral("unsaved song"), QStringLiteral("upgrade")}));
    QVERIFY(!w.document()->attached());
    QCOMPARE(firstPitch(w), 72);
    QVERIFY(before.same());
}

// US1.6, SC-003: no question for a new song, a song of the present version and an empty song file.
void TestMg5235AskBeforeUpgrade::presentAndNewSongs() {
    QTemporaryDir d;
    const QString song = d.filePath("new.mgworkspace"), empty = d.filePath("empty.mgworkspace");
    QVERIFY(QDir().mkpath(empty));
    QFile file(songFile(empty));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    Person person(Before(song), Answer::Escape);
    for (const QString& s : {song, song, empty}) {
        MainWindow w(opts(d, s));
        QVERIFY(w.document()->attached());
        QVERIFY(!w.document()->workspaceReadOnly());
        QVERIFY(w.close());
    }
    QCOMPARE(person.asked, 0);
    QCOMPARE(fileVersion(song), ws::kSchemaVersion);
    QVERIFY(copiesOf(song).isEmpty() && copiesOf(empty).isEmpty());
}

// FR-006: nobody is asked about a song that wouldn't be upgraded: held by another program, or damaged.
void TestMg5235AskBeforeUpgrade::heldOrDamaged() {
    QTemporaryDir d;
    const QString held = d.filePath("held.mgworkspace"), damaged = d.filePath("damaged.mgworkspace");
    QVERIFY(plantOldSong(held) && plantOldSong(damaged));
    QVERIFY(runSql(songFile(damaged), [](QSqlDatabase& db) {  // one byte of one stored score
        QSqlQuery q(db);
        if (!q.exec(QStringLiteral("SELECT b.hash, b.data FROM revisions r JOIN blobs b ON b.hash = r.score_hash LIMIT 1")) || !q.next()) return false;
        const QString hash = q.value(0).toString();
        QByteArray data = q.value(1).toByteArray();
        q.finish();
        data[data.size() / 2] = static_cast<char>(data[data.size() / 2] ^ 0x01);
        q.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
        q.addBindValue(data);
        q.addBindValue(hash);
        return q.exec() && q.numRowsAffected() == 1;
    }));
    const auto other = ws::ProjectLock::tryAcquire(QDir(held).absolutePath().toStdString(), "another program");
    QVERIFY(other.ok() && other.value().lock);
    for (const QString& song : {held, damaged}) {
        const Before before(song);
        Person person(before, Answer::Upgrade);
        MainWindow w(opts(d, song));
        QCOMPARE(person.asked, 0);
        QVERIFY(!w.document()->attached());
        QVERIFY(before.same());
    }
}

// US1.7, FR-010: after the yes, a copy that can't be made stops the upgrade.
void TestMg5235AskBeforeUpgrade::copyFails() {
    QTemporaryDir d;
    const QString song = d.filePath("old.mgworkspace");
    QVERIFY(plantOldSong(song));
    QFile inTheWay(QDir(song).filePath("migration-backups"));  // a file where the folder has to be
    QVERIFY(inTheWay.open(QIODevice::WriteOnly) && inTheWay.write("x") == 1);
    inTheWay.close();
    const QByteArray hash = hashOf(songFile(song));
    Person person(Before(song), Answer::Upgrade);
    MainWindow w(opts(d, song));
    QCOMPARE(person.asked, 1);
    QVERIFY(!w.document()->attached());
    QCOMPARE(hashOf(songFile(song)), hash);
    QCOMPARE(fileVersion(song), 11);
}

// FR-007: a window that asks no questions, and a document without a window, don't upgrade the song and say why.
void TestMg5235AskBeforeUpgrade::nobodyToAsk() {
    QTemporaryDir d;
    const QString song = d.filePath("old.mgworkspace");
    QVERIFY(plantOldSong(song));
    const Before before(song);
    {
        MainWindow::Options o = opts(d, song);
        o.workspaceRecoveryPrompt = false;
        Person person(before, Answer::Upgrade);
        MainWindow w(o);
        QCOMPARE(person.asked, 0);
        QVERIFY(!w.document()->attached());
        QVERIFY2(w.statusBar()->currentMessage().contains(kCannotAsk), qPrintable(w.statusBar()->currentMessage()));
    }
    QVERIFY(before.same());
    StudioDocument doc;
    const Status st = doc.attachWorkspace(song);
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.open.upgrade_not_asked"));
    QCOMPARE(QString::fromStdString(st.error().message), kCannotAsk);
    QVERIFY(before.same());
}

void TestMg5235AskBeforeUpgrade::leftoverJournal_data() {
    QTest::addColumn<QString>("way");
    QTest::newRow("don't open") << "don't open";
    QTest::newRow("window that can't ask") << "window";
    QTest::newRow("document without a window") << "document";
}

// SC-002, W1: the older program crashed and its last change is only in the journal. A song that isn't opened keeps both files byte for
// byte. New beside them are at most the lock file and the engine's index of the journal, which holds no music and is made anew when needed.
void TestMg5235AskBeforeUpgrade::leftoverJournal() {
    QFETCH(QString, way);
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    QVERIFY(plantCrashedSong(song, "Title in the journal"));
    const QDir folder(song);
    const auto names = [&folder] { return folder.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name); };
    const QStringList namesBefore = names();
    const Before before(song);
    const QByteArray journal = hashOf(journalFile(song));
    if (way == QStringLiteral("document")) {
        StudioDocument doc;
        const Status st = doc.attachWorkspace(song);
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.open.upgrade_not_asked"));
    } else {
        MainWindow::Options o = opts(d, song);
        o.workspaceRecoveryPrompt = way != QStringLiteral("window");
        Person person(before, Answer::DontOpen);
        MainWindow w(o);
        QCOMPARE(person.asked, o.workspaceRecoveryPrompt ? 1 : 0);
        QVERIFY(person.untouched);
        QVERIFY(!w.document()->attached());
        QCOMPARE(hashOf(journalFile(song)), journal);
        QVERIFY(w.close());
    }
    QVERIFY(before.same());  // the song file, and no migration-backups
    QCOMPARE(hashOf(journalFile(song)), journal);
    QStringList added = names();
    for (const QString& n : namesBefore) added.removeAll(n);
    qInfo("mg5235 leftover journal, %s: new files: %s", qPrintable(way), qPrintable(added.join(", ")));
    added.removeAll(QString::fromLatin1(ws::kLockFileName));
    added.removeAll(QFileInfo(songFile(song)).fileName() + QStringLiteral("-shm"));
    QVERIFY2(added.isEmpty(), qPrintable(added.join(", ")));
}

// The yes: the change in the journal is in the upgraded song and in the copy from before the upgrade.
void TestMg5235AskBeforeUpgrade::leftoverJournalUpgraded() {
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    QVERIFY(plantCrashedSong(song, "Title in the journal"));
    {
        Person person(Before(song), Answer::Upgrade);
        MainWindow w(opts(d, song));
        QCOMPARE(person.asked, 1);
        QVERIFY(person.untouched);
        QVERIFY(w.document()->attached());
        QVERIFY(w.close());
    }
    QCOMPARE(fileVersion(song), ws::kSchemaVersion);
    QCOMPARE(titleIn(songFile(song)), QStringLiteral("Title in the journal"));
    const QStringList copies = copiesOf(song);
    QCOMPARE(copies.size(), 1);
    const auto copy = ws::verifyMigrationBackupFolder(copies.front().toStdString());
    QVERIFY(copy.ok());
    QCOMPARE(copy->fromVersion, 11);
    QCOMPARE(titleIn(QDir(copies.front()).filePath(QString::fromLatin1(ws::kMigrationBackupDatabaseFile))), QStringLiteral("Title in the journal"));
}

// US2, FR-008, SC-004: a command that upgrades the song says it in one line; the output and the exit code don't change.
void TestMg5235AskBeforeUpgrade::commandLineSaysIt() {
    QTemporaryDir d;
    const QString program = QStringLiteral(MG_WS_EXE);
    const struct {
        const char* name;
        int version;
        QStringList args;  // SONG stands for the song's folder
    } commands[] = {
        {"backup", 11, {"backup", "SONG", "--json"}},
        {"backup-10", 10, {"backup", "SONG"}},
        {"archive", 11, {"export", "SONG", "--out", "OUT", "--json"}},
        {"studio", 11, {"studio", "branch", "create", "--project", "SONG", "--name", "NAME", "--json"}},
    };
    for (const auto& c : commands) {
        const QString song = d.filePath(QString::fromLatin1(c.name) + ".mgworkspace");
        QVERIFY(plantOldSong(song, c.version));
        const auto args = [&](const QString& turn) {
            QStringList a = c.args;
            a.replaceInStrings(QStringLiteral("SONG"), song);
            a.replaceInStrings(QStringLiteral("OUT"), d.filePath(QString::fromLatin1(c.name) + turn + ".mgarchive"));
            a.replaceInStrings(QStringLiteral("NAME"), QStringLiteral("mg5235-") + turn);
            return a;
        };
        const Run first = runProgram(program, args("1"), d.path());
        QVERIFY2(first.exitCode == 0, qPrintable(QString::fromLatin1(c.name) + ": " + first.err.join(" / ")));
        QCOMPARE(fileVersion(song), ws::kSchemaVersion);
        QVERIFY2(first.notes().size() == 1, qPrintable(QStringLiteral("%1: %2 lines about the upgrade").arg(QString::fromLatin1(c.name)).arg(first.notes().size())));
        const QString wrong = wrongLine(first.notes().front(), QString(), c.version, song);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
        QVERIFY(!first.out.isEmpty() && !first.out.contains("was upgraded"));
        const Run second = runProgram(program, args("2"), d.path());
        QCOMPARE(second.exitCode, 0);
        QVERIFY(second.notes().isEmpty());
        QCOMPARE(first.others(), second.others());  // only that one line more
    }
    // A relative folder: the line still has the full path.
    const QString near = d.filePath("near.mgworkspace");
    QVERIFY(plantOldSong(near));
    const Run relative = runProgram(program, {"backup", "near.mgworkspace"}, d.path());
    QVERIFY2(relative.exitCode == 0 && relative.notes().size() == 1, qPrintable(relative.err.join(" / ")));
    const QString wrong = wrongLine(relative.notes().front(), QString(), 11, near);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    // A command that only reads, and a trial run: no line, the song file unchanged.
    const QString read = d.filePath("read.mgworkspace");
    QVERIFY(plantOldSong(read));
    const Before before(read);
    const Run info = runProgram(program, {"info", read}, d.path());
    QVERIFY(info.exitCode != 0 && info.notes().isEmpty());
    QVERIFY(before.same());
    const Run trial = runProgram(program, {"studio", "branch", "create", "--project", read, "--name", "mg5235", "--dry-run", "--json"}, d.path());
    QVERIFY2(trial.exitCode == 0, qPrintable(trial.err.join(" / ")));
    QVERIFY(trial.notes().isEmpty());
    QVERIFY(before.same());
}

// US2: the tool server with a grant opens the song for writing at its start.
void TestMg5235AskBeforeUpgrade::toolServerSaysIt() {
    QTemporaryDir d;
    const QString song = d.filePath("old.mgworkspace"), program = QStringLiteral(MG_WS_MCP_EXE);
    QVERIFY(plantOldSong(song));
    const Before before(song);
    const Run reader = runProgram(program, {"--workspace", song}, d.path());
    QVERIFY(reader.exitCode != 0 && reader.notes().isEmpty());
    QVERIFY(before.same());
    const Run first = runProgram(program, {"--workspace", song, "--grant-propose"}, d.path());
    QVERIFY2(first.exitCode == 0, qPrintable(first.err.join(" / ")));
    QVERIFY2(first.notes().size() == 1, qPrintable(QStringLiteral("%1 lines about the upgrade").arg(first.notes().size())));
    const QString wrong = wrongLine(first.notes().front(), QStringLiteral("midigenesis_ws_mcp: "), 11, song);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    QVERIFY(first.out.isEmpty());  // the output belongs to the protocol
    const Run second = runProgram(program, {"--workspace", song, "--grant-propose"}, d.path());
    QCOMPARE(second.exitCode, 0);
    QVERIFY(second.notes().isEmpty());
}

MG_QTEST_MAIN(test_mg5235_ask_before_upgrade, TestMg5235AskBeforeUpgrade)
#include "test_mg5235_ask_before_upgrade.moc"
