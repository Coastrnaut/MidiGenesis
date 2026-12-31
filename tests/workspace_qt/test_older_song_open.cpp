// MG-1834: an older song opens in this build with the same notes and MIDI, or is refused clearly; a portable archive
// opens on a "second machine" (another root folder) with the same canonical hashes, or is refused clearly.
// Proof tests over MG-352 (migration), MG-353/354 (portable archive) and MG-333 (classic project import), on real
// SQLite files. The older song is built at format 1 from the embedded migrations and filled with every row of a song
// written by this build, in the columns format 1 has (the way an older build would have stored it). The comparison per
// version is the score hash and the bytes of the default standard MIDI export; a planted change proves it can fail.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

std::atomic<int> g_conn{0};

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct RawDb {
    QString name;
    explicit RawDb(const QString& path) : name(QStringLiteral("older_raw_%1").arg(++g_conn)) {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        db.open();
    }
    ~RawDb() {
        { QSqlDatabase::database(name, false).close(); }
        QSqlDatabase::removeDatabase(name);
    }
    QSqlDatabase db() const { return QSqlDatabase::database(name, false); }
    bool exec(const QString& sql) {
        QSqlQuery q(db());
        if (!q.exec(sql)) {
            qWarning() << sql << q.lastError().text();
            return false;
        }
        return true;
    }
    QStringList column(const QString& sql, int index = 0) {
        QStringList out;
        QSqlQuery q(db());
        if (!q.exec(sql)) return out;
        while (q.next()) out << q.value(index).toString();
        return out;
    }
};

mg::Composition song() {
    mg::Composition c;
    c.title = "Older song";
    for (int t = 0; t < 2; ++t) {
        mg::Track track;
        track.id = c.allocateId();
        track.name = t == 0 ? "Lead" : "Bass";
        track.channel = t;
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240 + 60 * t;
            n.pitch = (t == 0 ? 64 : 40) + (i % 5);
            n.velocity = 70 + i;
            track.notes.push_back(n);
        }
        c.tracks.push_back(track);
    }
    return c;
}

bool edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return false;
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.reason = "edit";
    return s.commit(r, Actor::user()).ok();
}

QByteArray midiBytes(const mg::Composition& c) {
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(c));
    return QByteArray(reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(bytes.size()));
}

// One version as compared: content (envelope) hash, score hash and the default standard MIDI bytes of its notes.
struct VersionPrint {
    std::string envelope, score;
    QByteArray midi;
};
using SongPrint = std::map<std::string, VersionPrint>;  // by revision id

SongPrint printOf(WorkspaceStore& store) {
    SongPrint out;
    const auto fail = [&](const char* step, const mg::Error& e) {
        qWarning("printOf %s: %s: %s", step, e.code.c_str(), e.message.c_str());
        return SongPrint{};
    };
    std::optional<HistoryManifest> history;
    {
        auto rd = store.read();
        if (!rd.ok()) return fail("read", rd.error());
        auto h = buildHistoryManifest(*rd.value());
        if (!h.ok()) return fail("history", h.error());
        history = h.value();
    }
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return fail("open", svc.error());
    for (const auto& r : history->revisions) {
        auto snap = svc->snapshotAt(r.id);
        if (!snap.ok()) return fail("snapshotAt", snap.error());
        out[r.id] = VersionPrint{r.envelope, r.score, midiBytes(snap->envelope.score)};
    }
    return out;
}

// Versions whose notes or MIDI differ between `expected` and `actual` (missing ones count); content hashes optional.
QStringList mismatches(const SongPrint& expected, const SongPrint& actual, bool compareEnvelope) {
    QStringList out;
    for (const auto& [id, want] : expected) {
        const auto it = actual.find(id);
        if (it == actual.end()) {
            out << QString::fromStdString(id + " missing");
            continue;
        }
        if (it->second.score != want.score) out << QString::fromStdString(id + " score hash");
        if (compareEnvelope && it->second.envelope != want.envelope) out << QString::fromStdString(id + " content hash");
        if (it->second.midi != want.midi) out << QString::fromStdString(id + " MIDI bytes");
    }
    if (actual.size() != expected.size()) out << QStringLiteral("version count %1 != %2").arg(actual.size()).arg(expected.size());
    return out;
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}

// The source song: three versions on main and one on a second branch, written by this build.
bool writeSource(const QString& path) {
    auto store = SqliteWorkspaceStore::open(u8(path));
    if (!store.ok()) return false;
    auto svc = WorkspaceService::create(*store.value(), "Older song");
    if (!svc.ok()) return false;
    WorkspaceService& s = svc.value();
    if (!edit(s, "main", [](mg::Composition& c) { c = song(); })) return false;
    if (!edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[2].pitch += 2; })) return false;
    if (!s.createBranch("Alt idea", BranchKind::Alternative, "main", Actor::user()).ok()) return false;
    if (!edit(s, "Alt idea", [](mg::Composition& c) { c.tracks[1].notes[5].duration = 720; })) return false;
    if (!edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[7].velocity = 101; })) return false;
    return store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok();
}

// A format-1 workspace file holding every row of `source` in the columns format 1 has.
bool buildFormatOne(const QString& path, const QString& source) {
    RawDb raw(path);
    if (!raw.db().isOpen()) return false;
    if (!raw.exec(QStringLiteral("PRAGMA journal_mode = WAL"))) return false;
    if (!raw.exec(QStringLiteral("BEGIN"))) return false;
    const auto& first = migrations().front();
    if (first.version != 1) return false;
    for (const auto& stmt : splitSqlStatements(std::string(first.sql)))
        if (!raw.exec(QString::fromStdString(stmt))) return false;
    QSqlQuery rec(raw.db());
    rec.prepare(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (?, ?, ?, ?)"));
    rec.addBindValue(first.version);
    rec.addBindValue(QString::fromStdString(std::string(first.name)));
    rec.addBindValue(QString::fromStdString(std::string(first.sha256)));
    rec.addBindValue(QStringLiteral("2026-01-01T00:00:00.000Z"));
    if (!rec.exec()) return false;
    if (!raw.exec(QStringLiteral("COMMIT"))) return false;
    if (!raw.exec(QStringLiteral("ATTACH DATABASE '%1' AS src").arg(QString(source).replace(QLatin1Char('\''), QStringLiteral("''")))))
        return false;
    if (!raw.exec(QStringLiteral("BEGIN"))) return false;
    const QStringList tables =
        raw.column(QStringLiteral("SELECT name FROM main.sqlite_master WHERE type = 'table' AND name NOT LIKE 'sqlite_%' "
                                  "AND name <> 'schema_migrations' ORDER BY name"));
    if (tables.isEmpty()) return false;
    for (const QString& t : tables) {
        const QStringList oldCols = raw.column(QStringLiteral("PRAGMA main.table_info(%1)").arg(t), 1);
        const QStringList srcCols = raw.column(QStringLiteral("PRAGMA src.table_info(%1)").arg(t), 1);
        QStringList cols;
        for (const QString& c : oldCols)
            if (srcCols.contains(c)) cols << c;
        if (cols.size() != oldCols.size()) {
            qWarning() << "format-1 column missing in the source:" << t;
            return false;
        }
        const QString list = cols.join(QStringLiteral(", "));
        if (!raw.exec(QStringLiteral("INSERT INTO main.%1 (%2) SELECT %2 FROM src.%1").arg(t, list))) return false;
    }
    if (!raw.exec(QStringLiteral("UPDATE main.workspace SET schema_version = 1"))) return false;
    if (!raw.exec(QStringLiteral("COMMIT"))) return false;
    return raw.exec(QStringLiteral("DETACH DATABASE src"));
}

}  // namespace

class TestOlderSongOpen : public QObject {
    Q_OBJECT

private slots:
    // backlog.cap_0329.ac01_open_older_project_later_build
    void olderFormatOpensUnchanged() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        const QString source = d.filePath(QStringLiteral("current/song.db"));
        QVERIFY(QDir().mkpath(d.filePath(QStringLiteral("current"))));
        QVERIFY(writeSource(source));
        SongPrint expected;
        {
            auto store = SqliteWorkspaceStore::open(u8(source));
            QVERIFY(store.ok());
            expected = printOf(*store.value());
        }
        QCOMPARE(expected.size(), std::size_t{5});  // initial version + three on main + one on the second branch

        // The same song in the oldest stored format, opened by this build (migrated, MG-352).
        QVERIFY(QDir().mkpath(d.filePath(QStringLiteral("old"))));
        const QString old = d.filePath(QStringLiteral("old/song.db"));
        QVERIFY(buildFormatOne(old, source));
        {
            RawDb raw(old);
            QCOMPARE(raw.column(QStringLiteral("PRAGMA user_version")).value(0).toInt(), 1);
        }
        SongPrint opened;
        {
            auto store = SqliteWorkspaceStore::open(u8(old));
            QVERIFY2(store.ok(), store.ok() ? "" : (store.error().code + ": " + store.error().message).c_str());
            opened = printOf(*store.value());
            auto svc = WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            QVERIFY(svc->verifyGraph(true).value().ok());
        }
        const QStringList diff = mismatches(expected, opened, false);
        QVERIFY2(diff.isEmpty(), qPrintable(diff.join(QStringLiteral("; "))));
        {
            RawDb raw(old);
            QCOMPARE(raw.column(QStringLiteral("PRAGMA user_version")).value(0).toInt(), kSchemaVersion);
        }

        // Planted: a note changed after opening is reported by the same comparison (it can fail).
        {
            SongPrint changed = opened;
            auto store = SqliteWorkspaceStore::open(u8(old));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            const std::string lastId = std::prev(changed.end())->first;
            mg::Composition c = svc->snapshotAt(lastId)->envelope.score;
            QVERIFY(!c.tracks.empty() && !c.tracks[0].notes.empty());
            c.tracks[0].notes[0].pitch += 1;
            changed[lastId].midi = midiBytes(c);
            QVERIFY(!mismatches(expected, changed, false).isEmpty());
        }

        // A newer format is refused clearly, writable and read-only, with the file unchanged.
        const QString newer = d.filePath(QStringLiteral("current/newer.db"));
        QVERIFY(QFile::copy(source, newer));
        {
            RawDb raw(newer);
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = %1").arg(kSchemaVersion + 1)));
        }
        const QByteArray before = fileHash(newer);
        QVERIFY(!before.isEmpty());
        for (bool readOnly : {false, true}) {
            SqliteOptions options;
            options.readOnly = readOnly;
            auto store = SqliteWorkspaceStore::open(u8(newer), options);
            QVERIFY(!store.ok());
            QCOMPARE(QString::fromStdString(store.error().code), QStringLiteral("ws.schema.newer"));
            QVERIFY(!store.error().message.empty());
            QCOMPARE(fileHash(newer), before);
        }

        // A classic project file (.mgproj) imports with the same notes and MIDI (MG-333).
        const QString project = d.filePath(QStringLiteral("current/classic.mgproj"));
        QVERIFY(mg::saveProject(u8(project), song()).ok());
        auto loaded = mg::loadProject(u8(project));
        QVERIFY(loaded.ok());
        auto read = readLegacy(u8(project), LegacyFormat::Project);
        QVERIFY2(read.ok(), read.ok() ? "" : read.error().message.c_str());
        QVERIFY(QDir().mkpath(d.filePath(QStringLiteral("imported"))));
        auto store = SqliteWorkspaceStore::open(u8(d.filePath(QStringLiteral("imported/song.db"))));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), read->title);
        QVERIFY(svc.ok());
        auto outcome = importLegacy(svc.value(), read.value(), std::nullopt, Actor::user());
        QVERIFY2(outcome.ok(), outcome.ok() ? "" : outcome.error().message.c_str());
        auto snap = svc->snapshotAt(outcome->main.revision.str());
        QVERIFY(snap.ok());
        QCOMPARE(QString::fromStdString(snap->revision.scoreHash), QString::fromStdString(read->scoreHash));
        QCOMPARE(midiBytes(snap->envelope.score), midiBytes(loaded.value()));
    }

    // backlog.cap_0329.ac02_open_portable_archive_second_machine
    void archiveOpensOnSecondRoot() {
        QTemporaryDir first;
        QTemporaryDir second;  // the "second machine": another root folder and path
        QVERIFY(first.isValid() && second.isValid());
        const QString source = first.filePath(QStringLiteral("song.db"));
        QVERIFY(writeSource(source));
        const QString archive = first.filePath(QStringLiteral("song.mgarchive"));
        SongPrint expected;
        {
            auto store = SqliteWorkspaceStore::open(u8(source));
            QVERIFY(store.ok());
            expected = printOf(*store.value());
            ArchiveRequest req;
            req.target = u8(archive);
            auto exported = exportArchive(*store.value(), req, sqliteStoreOpener());
            QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().message.c_str());
        }
        QCOMPARE(expected.size(), std::size_t{5});

        // A carried copy (the file as it arrives on the other machine).
        const QString carried = second.filePath(QStringLiteral("song.mgarchive"));
        QVERIFY(QFile::copy(archive, carried));
        const QString target = second.filePath(QStringLiteral("received"));
        auto imported = importArchiveAsNewWorkspace(u8(carried), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(imported.ok(), imported.ok() ? "" : (imported.error().code + ": " + imported.error().message).c_str());
        {
            auto store = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
            QVERIFY(store.ok());
            const QStringList diff = mismatches(expected, printOf(*store.value()), true);
            QVERIFY2(diff.isEmpty(), qPrintable(diff.join(QStringLiteral("; "))));
            auto svc = WorkspaceService::open(*store.value());
            QVERIFY(svc.ok());
            for (const char* branch : {"main", "Alt idea"}) {
                auto mine = svc->snapshot(branch);
                QVERIFY2(mine.ok(), branch);
                const auto it = expected.find(mine->revision.id.str());
                QVERIFY2(it != expected.end(), branch);
                QCOMPARE(midiBytes(mine->envelope.score), it->second.midi);
            }
            // Planted: a note changed in the received branch head is reported by the same comparison (it can fail).
            SongPrint changed = expected;  // equal to the received song, checked above
            auto head = svc->snapshot("main");
            QVERIFY(head.ok());
            mg::Composition c = head->envelope.score;
            QVERIFY(!c.tracks.empty() && !c.tracks[0].notes.empty());
            c.tracks[0].notes[0].pitch += 1;
            changed[head->revision.id.str()].midi = midiBytes(c);
            QVERIFY(!mismatches(expected, changed, true).isEmpty());
        }

        // One byte of the stored song data changed on the way: refused clearly, nothing created.
        QFile f(carried);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QByteArray bytes = f.readAll();
        f.close();
        qsizetype at = bytes.indexOf(QByteArray("SQLite format 3", 15));
        at = at >= 0 ? at + 100 : bytes.size() / 2;
        QVERIFY(at < bytes.size());
        bytes[at] = static_cast<char>(bytes[at] ^ 0x5A);
        const QString altered = second.filePath(QStringLiteral("altered.mgarchive"));
        QFile out(altered);
        QVERIFY(out.open(QIODevice::WriteOnly));
        QCOMPARE(out.write(bytes), bytes.size());
        out.close();
        const QString refusedTarget = second.filePath(QStringLiteral("refused"));
        auto refused = importArchiveAsNewWorkspace(u8(altered), u8(refusedTarget), "song.db", sqliteStoreOpener());
        QVERIFY(!refused.ok());
        QVERIFY2(QString::fromStdString(refused.error().code).startsWith(QStringLiteral("ws.archive.")), refused.error().code.c_str());
        QVERIFY(!refused.error().message.empty());
        qInfo("altered archive refused: %s", refused.error().code.c_str());
        QVERIFY(!QDir(refusedTarget).exists());
    }
};

MG_QTEST_GUILESS_MAIN(test_older_song_open, TestOlderSongOpen)
#include "test_older_song_open.moc"
