// MG-4114: a damage message names the version and its date (specs/4114-mg-4114-damage-names-version-and-date). The real
// studio window (offscreen) opens a song folder whose newest version's stored music has one changed byte: the shown
// failure keeps its code and text and adds the newest version using the music (number, id, date, name, part, count).
// Planted: hash only (no words); this check fails.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <optional>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options studio(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    return o;
}

Composition song(int pitch) {
    Composition c;
    c.title = "Damage";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), b * 480, 400, pitch + b % 3, 90});
    c.tracks = {t};
    return c;
}

struct Made {
    std::string music, words;
};

// A, B, A, B, A on main; the newest named "Chorus"; then one changed byte in A's stored music.
std::optional<Made> makeDamagedSong(const QString& folder) {
    {
        StudioDocument doc;
        if (!doc.attachWorkspace(folder).ok() || !doc.shutdown().ok()) return std::nullopt;
    }
    const QString db = QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName));
    Made m;
    {
        auto store = ws::sqliteStoreOpener()(db.toStdString(), false);
        if (!store.ok()) return std::nullopt;
        auto svc = ws::WorkspaceService::open(*store.value());
        if (!svc.ok()) return std::nullopt;
        for (int pitch : {60, 67, 60, 67, 60}) {
            auto head = svc->snapshot("main").value();
            ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song(pitch)).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
            if (!svc->commit(req, ws::Actor::user()).ok()) return std::nullopt;
        }
        auto head = svc->snapshot("main").value();
        if (!svc->nameVersion(head.revision.id.str(), "Chorus", ws::Actor::user()).ok()) return std::nullopt;
        const std::string t = ws::formatUtc(head.revision.createdAt);
        m.music = head.revision.scoreHash;
        m.words = "version #" + std::to_string(head.revision.sequence) + " (" + head.revision.id.str() + ") of " + t.substr(0, 10) + " " +
                  t.substr(11, 8) + " UTC, named 'Chorus', its music; 3 versions use it (newest named)";
    }
    bool ok = false;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4114_window"));
        c.setDatabaseName(db);
        if (c.open()) {
            QSqlQuery q(c);
            q.prepare(QStringLiteral("SELECT data FROM blobs WHERE hash = ?"));
            q.addBindValue(QString::fromStdString(m.music));
            if (q.exec() && q.next()) {
                QByteArray data = q.value(0).toByteArray();
                data[data.size() - 1] = static_cast<char>(data[data.size() - 1] ^ 0x01);
                QSqlQuery u(c);
                u.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
                u.addBindValue(data);
                u.addBindValue(QString::fromStdString(m.music));
                ok = u.exec() && u.numRowsAffected() == 1;
            }
            c.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4114_window"));
    if (!ok) return std::nullopt;
    return m;
}

}  // namespace

class TestDamageNamesVersion : public QObject {
    Q_OBJECT
private slots:
    void windowNamesVersion() {
        QTemporaryDir d;
        const QString folder = d.filePath("song");
        const auto m = makeDamagedSong(folder);
        QVERIFY(m);
        MainWindow w(studio(d, folder));
        w.show();
        QTest::qWait(0);  // MG-4049 says it again when the window is up, after the line that names the page
        const QString shown = w.statusBar()->currentMessage();
        if (!w.document()->workspaceService()) {  // the song was not opened (the window's open before MG-4049)
            QVERIFY2(shown.contains(QStringLiteral("Song workspace not opened (ws.blob.")), qPrintable(shown));
        } else {  // MG-4049: a song with a damaged newest version opens read-only and says why
            QVERIFY2(w.document()->workspaceReadOnly(), qPrintable(shown));
            QVERIFY2(shown.contains(QStringLiteral("opened read-only")), qPrintable(shown));
        }
        // either way the words name the version beside the hash
        QVERIFY2(shown.contains(QString::fromStdString(m->music)) && shown.contains(QString::fromStdString("; " + m->words)), qPrintable(shown));
    }
    // MG-4050: the song's own record can't be read, so its history can't be checked. The window's check names that as a problem of the
    // song (it passed the song as sound before), whatever the open then does, and nothing is written into the song.
    void windowNamesUnreadableHistory() {
        QTemporaryDir d;
        const QString folder = d.filePath("song"), db = QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName));
        {
            StudioDocument made;
            QVERIFY(made.attachWorkspace(folder).ok() && made.shutdown().ok());
        }
        {
            QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4050_window"));
            c.setDatabaseName(db);
            QVERIFY(c.open());
            QSqlQuery q(c);
            QVERIFY(q.exec(QStringLiteral("UPDATE workspace SET created_at = 'xxxxxxxxxxxxxxxxxxxxxxxx' WHERE singleton = 1")) && q.numRowsAffected() == 1);
            c.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg4050_window"));
        const auto bytes = [&] {
            QFile f(db);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        const QByteArray before = bytes();
        StudioDocument doc;
        const Status opened = doc.attachWorkspace(folder);
        QStringList problems = doc.songDamage().problems;
        QVERIFY2(problems.join('\n').contains(QStringLiteral("history: ws.store.corrupt: the history cannot be read (")), qPrintable(problems.join('\n')));
        QVERIFY(!opened.ok() || doc.workspaceReadOnly());
        QVERIFY(!before.isEmpty());
        QCOMPARE(bytes(), before);
    }
};

MG_QTEST_MAIN(test_damage_names_version, TestDamageNamesVersion)
#include "test_damage_names_version.moc"
