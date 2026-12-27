// MG-1394 (CAP-0104, backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety): a song file really written by an older
// build (the committed cross-version archive, file version 10) is put into a temporary folder and opened in the studio,
// which upgrades it and keeps a safety copy. After a later edit the File menu action offers that copy, and the restored
// song has the versions and score bytes that the old file had; the copy and the open song stay as they were. Refusals
// create nothing. Files are compared by raw read-only SQL and SHA-256, not by the restore code. No real song folder is used.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr int kOldFileVersion = 10;

MainWindow::Options opts(const QTemporaryDir& d, const QString& workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    return o;
}
QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}
QStringList names(const QString& folder) {
    return QDir(folder).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name);
}
// Every version of a song file: sequence, id and the SHA-256 of the stored score bytes, oldest first (raw engine).
QStringList versionsOf(const QString& file) {
    static int n = 0;
    const QString name = QStringLiteral("raw_%1").arg(++n);
    QStringList out;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(file);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!db.open()) return {QStringLiteral("cannot open")};
        QSqlQuery q(db);
        if (!q.exec(QStringLiteral("SELECT r.sequence, r.id, b.data FROM revisions r JOIN blobs b ON b.hash = r.score_hash ORDER BY r.sequence")))
            out << QStringLiteral("cannot read");
        while (q.next())
            out << q.value(0).toString() + ' ' + q.value(1).toString() + ' ' +
                       QString::fromLatin1(QCryptographicHash::hash(q.value(2).toByteArray(), QCryptographicHash::Sha256).toHex());
        q.finish();
        db.close();
    }
    QSqlDatabase::removeDatabase(name);
    return out;
}
int fileVersion(const QString& file) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return -1;
    const QByteArray h = f.read(64);
    return h.size() < 64 ? -1 : (uchar(h[60]) << 24 | uchar(h[61]) << 16 | uchar(h[62]) << 8 | uchar(h[63]));
}
QString songFile(const QString& folder) { return QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }
// The old song's file as `folder`/<song file>, unpacked from the committed archive.
bool plantOldSong(const QString& folder) {
    QTemporaryDir unpack;
    auto a = ws::inspectArchive(MG_FIXTURE_DIR "/r6/archive/v1-main-01.mgarchive", unpack.filePath("a").toStdString(), ws::sqliteStoreOpener());
    if (!a.ok()) {
        qWarning() << a.error().message.c_str();
        return false;
    }
    return QDir().mkpath(folder) && QFile::copy(QString::fromStdString(a->backupDirectory) + "/backup.sqlite", songFile(folder)) &&
           QFile::setPermissions(songFile(folder), QFile::ReadOwner | QFile::WriteOwner);
}
QString onlyCopy(const QString& song) {
    const QString root = QDir(song).filePath(QString::fromLatin1(ws::kMigrationBackupDirectoryName));
    const QStringList n = names(root);
    return n.size() == 1 ? QDir(root).filePath(n.front()) : QString();
}
bool writeText(const QString& path, const QByteArray& text) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text) == text.size();
}
bool copyFolder(const QString& from, const QString& to) {
    if (!QDir().mkpath(to)) return false;
    for (const auto& n : names(from))
        if (!QFile::copy(QDir(from).filePath(n), QDir(to).filePath(n))) return false;
    return true;
}
// MG-5235: the person says yes to the upgrade of the old song.
bool openUpgraded(MainWindow& w, const QString& song) {
    w.document()->setUpgradeDecider([](const QString&) { return true; });
    return w.openSongWorkspace(song, QStringLiteral("Untitled")).ok() && w.document()->attached();
}
bool addNote(StudioDocument& doc) {
    return doc.apply(QStringLiteral("later edit"), [](Composition& c) {
        c.tracks.at(0).notes.at(0).velocity = c.tracks[0].notes[0].velocity == 33 ? 34 : 33;
        return okStatus();
    });
}
}  // namespace

class TestRestoreUpgradeCopy : public QObject {
    Q_OBJECT
private slots:
    void restoresTheSongFromBeforeTheUpgrade();
    void refusalsCreateNothing();
    void statusAndListOnlyWithCopies();
    void commandLineRestoresTheCopy();
};

void TestRestoreUpgradeCopy::restoresTheSongFromBeforeTheUpgrade() {
    QTemporaryDir d;
    const QString song = d.filePath("song"), target = d.filePath("before-upgrade");
    QVERIFY(plantOldSong(song));
    QCOMPARE(fileVersion(songFile(song)), kOldFileVersion);
    const QStringList old = versionsOf(songFile(song));
    QVERIFY(!old.isEmpty() && old.front().startsWith("1 rev_"));

    MainWindow w(opts(d, QString()));
    QVERIFY(openUpgraded(w, song));
    QVERIFY(addNote(*w.document()));
    QTRY_VERIFY(versionsOf(songFile(song)).size() > old.size());  // the edit is stored (a later autosave may add more)
    const QString copy = onlyCopy(song);
    QVERIFY(!copy.isEmpty());
    const QByteArray copyHash = fileHash(copy + "/backup.sqlite"), manifestHash = fileHash(copy + "/manifest.json");

    // The menu action: the list (keyboard only), the new folder's name, the result.
    auto* action = w.findChild<QAction*>("actionRestoreBackup");
    QVERIFY(action && action->isEnabled());
    QStringList rows;
    QString said, listName;
    QTimer driver;
    connect(&driver, &QTimer::timeout, &w, [&] {
        QWidget* top = QApplication::activeModalWidget();
        if (auto* list = qobject_cast<QInputDialog*>(top)) {
            if (!rows.isEmpty()) return;
            auto* box = list->findChild<QComboBox*>();
            if (!box) return;
            for (int i = 0; i < box->count(); ++i) rows << box->itemText(i);
            listName = list->labelText();
            QTest::keyClick(box, Qt::Key_Down);
            QTest::keyClick(box, Qt::Key_Return);
        } else if (auto* files = qobject_cast<QFileDialog*>(top)) {
            if (files->fileMode() != QFileDialog::AnyFile) return files->reject();  // the backup folder choice: not expected
            auto* name = files->findChild<QLineEdit*>("fileNameEdit");
            if (!name || name->text() == target) return;
            name->setText(target);
            QTest::keyClick(name, Qt::Key_Return);
        } else if (auto* message = qobject_cast<QMessageBox*>(top)) {
            said = message->text();
            message->accept();
        }
    });
    driver.start(20);
    action->trigger();
    driver.stop();
    QCOMPARE(rows.size(), 2);
    QCOMPARE(rows[0], QStringLiteral("A backup folder that I choose"));
    QVERIFY2(rows[1].startsWith("Copy from before the upgrade of ") && rows[1].endsWith("(file version 10)"), qPrintable(rows[1]));
    QCOMPARE(listName, QStringLiteral("Restore from:"));
    QVERIFY2(said.startsWith("Restored ") && !said.contains(d.path()), qPrintable(said));

    // The restored song is the old one; the later edit is only in the open song; the copy is untouched.
    QCOMPARE(versionsOf(songFile(target)), old);
    QCOMPARE(fileVersion(songFile(target)), ws::kSchemaVersion);
    const QStringList now = versionsOf(songFile(song));
    QVERIFY(now.size() > old.size());
    QCOMPARE(now.mid(0, old.size()), old);  // the open song keeps its old versions and the later edit
    QCOMPARE(fileHash(copy + "/backup.sqlite"), copyHash);
    QCOMPARE(fileHash(copy + "/manifest.json"), manifestHash);
    QCOMPARE(names(copy), (QStringList{"backup.sqlite", "manifest.json"}));

    StudioDocument again;
    QVERIFY(again.attachWorkspace(target).ok());
    QVERIFY(!again.comp().tracks.empty());
    QVERIFY(addNote(again));  // a song to continue with
    QVERIFY(again.shutdown().ok());
}

void TestRestoreUpgradeCopy::refusalsCreateNothing() {
    QTemporaryDir d;
    const QString song = d.filePath("song");
    QVERIFY(plantOldSong(song));
    MainWindow w(opts(d, QString()));
    QVERIFY(openUpgraded(w, song));
    const QString copy = onlyCopy(song);
    QVERIFY(!copy.isEmpty());
    const QByteArray copyHash = fileHash(copy + "/backup.sqlite");
    const QString id = QDir(copy).dirName(), target = d.filePath("restored");
    // Each case works on its own damaged copy of the copy, under the same folder name.
    const auto refuse = [&](const char* what, const char* code, const std::function<bool(const QString&)>& plant) {
        const QString planted = d.filePath(QStringLiteral("planted-") + what + '/' + id);
        QVERIFY(copyFolder(copy, planted) && plant(planted));
        const QStringList before = names(d.path());
        const QString msg = w.restoreBackup(planted, target);
        QVERIFY2(msg.contains(code) && !msg.contains(d.path()) && msg.contains("Nothing was created"), qPrintable(what + (": " + msg)));
        QCOMPARE(names(d.path()), before);
    };
    refuse("byte", "ws.migration.hash", [](const QString& c) {
        QFile f(c + "/backup.sqlite");
        if (!f.open(QIODevice::ReadWrite) || !f.seek(f.size() / 2)) return false;
        const char b = f.peek(1).at(0);
        return f.putChar(static_cast<char>(b ^ 0x5a));
    });
    refuse("missing", "ws.migration.missing", [](const QString& c) { return QFile::remove(c + "/backup.sqlite"); });
    refuse("extra", "ws.migration.missing", [](const QString& c) { return writeText(c + "/note.txt", "x"); });
    refuse("newer", "ws.restore.schema", [](const QString& c) {
        QFile f(c + "/manifest.json");
        if (!f.open(QIODevice::ReadOnly)) return false;
        QByteArray t = f.readAll();
        f.close();
        t.replace("\"fromVersion\": 10", "\"fromVersion\": 998").replace("\"toVersion\": 12", "\"toVersion\": 999");
        return t.contains("998") && writeText(c + "/manifest.json", t);
    });
    refuse("version", "ws.migration.manifest", [](const QString& c) {
        QFile f(c + "/manifest.json");
        if (!f.open(QIODevice::ReadOnly)) return false;
        QByteArray t = f.readAll();
        f.close();
        t.replace("\"fromVersion\": 10", "\"fromVersion\": 9");
        return t.contains(": 9") && writeText(c + "/manifest.json", t);
    });
    // The good copy: a target inside it or an existing folder is refused, and it stays good.
    QVERIFY(w.restoreBackup(copy, copy + "/restored").contains("ws.restore.target"));
    QVERIFY(w.restoreBackup(copy, copy + "/deeper/restored").contains("ws.restore.target"));
    QVERIFY(w.restoreBackup(copy, copy).contains("ws.restore.exists"));
    QVERIFY(QDir().mkpath(target) && writeText(target + "/mine.txt", "mine"));
    QVERIFY(w.restoreBackup(copy, target).contains("ws.restore.exists"));
    QCOMPARE(names(target), QStringList{"mine.txt"});
    QCOMPARE(names(copy), (QStringList{"backup.sqlite", "manifest.json"}));
    QCOMPARE(fileHash(copy + "/backup.sqlite"), copyHash);
    QVERIFY(w.restoreBackup(copy, d.filePath("good")).startsWith("Restored "));
    QCOMPARE(fileHash(copy + "/backup.sqlite"), copyHash);
}

void TestRestoreUpgradeCopy::statusAndListOnlyWithCopies() {
    QTemporaryDir d;
    {
        MainWindow fresh(opts(d, d.filePath("new-song")));
        QVERIFY(fresh.document()->attached());
        QVERIFY(!fresh.document()->backupStatusText().contains("upgrade"));
        QString folder = "x";
        QVERIFY(fresh.chooseUpgradeCopy(&folder));  // no list: it would wait for an answer
        QVERIFY(folder.isEmpty());
    }
    const QString song = d.filePath("song");
    QVERIFY(plantOldSong(song));
    MainWindow w(opts(d, QString()));
    QVERIFY(openUpgraded(w, song));
    const QString copy = onlyCopy(song), root = QFileInfo(copy).path();
    auto one = ws::listMigrationCopies(song.toStdString());
    QVERIFY(one.ok() && one->size() == 1 && one->front().manifest);
    const QString date = QString::fromStdString(ws::formatUtc(one->front().manifest->createdAt)).left(10);
    const QString status = w.document()->backupStatusText();
    QVERIFY2(status.contains("1 copy from before a file upgrade kept (newest " + date) && status.contains("Restore Backup as New Workspace"), qPrintable(status));

    // A second, older copy and a damaged one: newest first, the damaged one last and marked; a staging folder is left out.
    const QString older = root + "/pre-v9-to-v10-20250101T000000000Z-00000001";
    QVERIFY(copyFolder(copy, older));
    auto m = *one->front().manifest;
    m.id = QFileInfo(older).fileName().toStdString();
    m.createdAt = ws::parseUtc("2025-01-01T00:00:00.000Z").value();
    m.fromVersion = 9;
    m.toVersion = 10;
    QVERIFY(writeText(older + "/manifest.json", QByteArray::fromStdString(ws::migrationManifestToJson(m))));
    QVERIFY(copyFolder(copy, root + "/pre-v8-to-v9-short") && QFile::resize(root + "/pre-v8-to-v9-short/backup.sqlite", 100));
    QVERIFY(QDir(root).mkdir(".staging-x"));
    auto all = ws::listMigrationCopies(song.toStdString());
    QVERIFY(all.ok());
    QCOMPARE(all->size(), std::size_t(3));
    QCOMPARE(QDir::cleanPath(QDir::fromNativeSeparators(QString::fromStdString(all->at(0).directory))), QDir::cleanPath(copy));
    QCOMPARE(all->at(1).manifest->fromVersion, 9);
    QVERIFY(all->at(2).problem && !all->at(2).manifest);

    // Cancel at the list stops the action; the first row leaves the folder choice to the musician.
    for (const bool cancel : {true, false}) {
        QStringList rows;
        QTimer::singleShot(0, &w, [&] {
            QTRY_VERIFY(qobject_cast<QInputDialog*>(QApplication::activeModalWidget()));
            auto* list = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
            auto* box = list->findChild<QComboBox*>();
            for (int i = 0; i < box->count(); ++i) rows << box->itemText(i);
            QTest::keyClick(box, cancel ? Qt::Key_Escape : Qt::Key_Return);
        });
        QString folder = "x";
        QCOMPARE(w.chooseUpgradeCopy(&folder), !cancel);
        QVERIFY(folder.isEmpty());
        QCOMPARE(rows.size(), 4);
        QVERIFY(rows[2].contains("(file version 9)") && rows[3].endsWith(" - damaged"));
    }
}

void TestRestoreUpgradeCopy::commandLineRestoresTheCopy() {
    QTemporaryDir d;
    const QString song = d.filePath("song"), target = d.filePath("from-cli");
    QVERIFY(plantOldSong(song));
    const QStringList old = versionsOf(songFile(song));
    {
        StudioDocument doc;
        doc.setUpgradeDecider([](const QString&) { return true; });  // MG-5235
        QVERIFY(doc.attachWorkspace(song).ok());
        QVERIFY(addNote(doc));
        QVERIFY(doc.shutdown().ok());
    }
    const QString copy = onlyCopy(song);
    const QByteArray copyHash = fileHash(copy + "/backup.sqlite");
    QProcess p;
    p.start(QStringLiteral(MG_WS_EXE), {"restore", copy, "--into", target, "--json"});
    QVERIFY(p.waitForFinished(120000));
    QVERIFY2(p.exitCode() == 0, p.readAllStandardError().constData());
    QCOMPARE(versionsOf(songFile(target)), old);
    QCOMPARE(fileHash(copy + "/backup.sqlite"), copyHash);
}

MG_QTEST_MAIN(test_restore_upgrade_copy, TestRestoreUpgradeCopy)
#include "test_restore_upgrade_copy.moc"
