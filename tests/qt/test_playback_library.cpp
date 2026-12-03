// MG-099 transport (logical; the real-device smoke is reported separately) and MG-105 batch export + SQLite library.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QtTest>
#include <set>

#include "midigenesis/qt/library.h"
#include "midigenesis/qt/playback.h"

using namespace mg;
using namespace mg::qt;

namespace {
Composition phrase() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t; t.id = c.allocateId(); t.role = TrackRole::Piano; t.channel = 0;
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 400, 60 + i, 100});
    c.tracks.push_back(t);
    return c;
}
gen::ComposeRequest small(std::uint64_t seed) { gen::ComposeRequest r; r.preset = "ambient"; r.form = "a:4,b:4"; r.seed = seed; return r; }
}  // namespace

class TestPlaybackLibrary : public QObject {
    Q_OBJECT
private slots:
    void transportSeekLoopStop() {
        PreviewPlayer p;
        auto ph = phrase();
        QVERIFY(p.load(ph).ok());
        QVERIFY(std::abs(p.duration() - (ph.timeMap.tickToSeconds(ph.endTick()) + 1.0)) < 0.001);  // notes + 1 s tail
        QVERIFY(p.play(false).ok());
        QVERIFY(p.isPlaying());
        QByteArray chunk = p.source()->read(44100 * 4);  // 1 s of 16-bit stereo
        QCOMPARE(chunk.size(), 44100 * 4);
        QVERIFY(std::abs(p.position() - 1.0) < 1e-3);
        p.seek(2.5);
        QVERIFY(std::abs(p.position() - 2.5) < 1e-3);
        p.setLoop(1.0, 1.5);
        p.seek(1.4);
        p.source()->read(44100 * 4 / 5);                 // 0.2 s -> wraps inside the loop
        QVERIFY(p.position() >= 1.0 && p.position() < 1.5);
        p.stop();
        QVERIFY(!p.isPlaying());
        QCOMPARE(p.position(), 0.0);
        QByteArray after = p.source()->read(4096);       // stopped: silence only, nothing keeps sounding
        QVERIFY(std::all_of(after.begin(), after.end(), [](char ch) { return ch == 0; }));
        p.setLoop(0, 0);
        QVERIFY(p.play(false).ok());
        p.seek(10.0);                                    // clamped to the end
        QVERIFY(p.position() <= p.duration());
        PreviewPlayer empty;
        QVERIFY(!empty.play(false).ok());                // nothing loaded
    }
    void libraryCrudMigrationAndConfirmation() {
        QTemporaryDir dir;
        LibraryDb db;
        QVERIFY(db.open(dir.filePath("lib.sqlite")).ok());
        QCOMPARE(db.schemaVersion(), 2);
        LibraryEntry e; e.id = "song"; e.title = "Night"; e.preset = "synthwave"; e.score = 0.7; e.path = "x";
        auto id1 = db.add(e), id2 = db.add(e);
        QVERIFY(id1.ok() && id2.ok());
        QCOMPARE(id1.value(), QString("song"));
        QCOMPARE(id2.value(), QString("song-2"));          // duplicate id resolved
        QVERIFY(db.setFavorite("song", true).ok());
        QVERIFY(db.addTag("song-2", "draft").ok());
        LibraryQuery fav; fav.favoritesOnly = true;
        QCOMPARE(db.search(fav).value().size(), std::size_t(1));
        LibraryQuery tag; tag.tag = "draft";
        QCOMPARE(db.search(tag).value().front().id, QString("song-2"));
        QVERIFY(!db.remove("song", false).ok());          // deletion requires explicit confirmation
        QCOMPARE(db.count(), 2);
        QVERIFY(db.remove("song", true).ok());
        QCOMPARE(db.count(), 1);
        LibraryQuery inj; inj.text = "x' OR '1'='1";
        QCOMPARE(db.search(inj).value().size(), std::size_t(0));  // parameterized queries
        std::vector<LibraryEntry> many;
        for (int i = 0; i < 10000; ++i) { LibraryEntry m; m.id = QString("bulk%1").arg(i); m.title = QString("Bulk %1").arg(i); m.preset = i % 2 ? "jazz" : "ambient"; m.score = (i % 100) / 100.0; m.path = "p"; many.push_back(m); }
        QVERIFY(db.addMany(many).ok());
        QElapsedTimer t; t.start();
        LibraryQuery big; big.preset = "jazz"; big.minScore = 0.9; big.sortBy = "score"; big.limit = 10000;
        auto r = db.search(big);
        QVERIFY(r.ok());
        QCOMPARE(r.value().size(), std::size_t(500));
        QVERIFY(t.elapsed() < 1000);
        db.close();
        // migration from a v1 database (no tags/favorite columns)
        {
            QSqlDatabase legacy = QSqlDatabase::addDatabase("QSQLITE", "legacy");
            legacy.setDatabaseName(dir.filePath("v1.sqlite"));
            QVERIFY(legacy.open());
            QSqlQuery q(legacy);
            QVERIFY(q.exec("CREATE TABLE schema_version(v INTEGER)"));
            QVERIFY(q.exec("INSERT INTO schema_version VALUES(1)"));
            QVERIFY(q.exec("CREATE TABLE compositions(id TEXT PRIMARY KEY, title TEXT, preset TEXT, path TEXT, status TEXT, seed INTEGER, score REAL, created TEXT)"));
            QVERIFY(q.exec("INSERT INTO compositions VALUES('old','Old','ambient','p','done',1,0.5,'2026-01-01T00:00:00')"));
            legacy.close();
        }
        QSqlDatabase::removeDatabase("legacy");
        LibraryDb migrated;
        QVERIFY(migrated.open(dir.filePath("v1.sqlite")).ok());
        QCOMPARE(migrated.schemaVersion(), 2);
        QVERIFY(migrated.setFavorite("old", true).ok());
        QCOMPARE(migrated.count(), 1);
    }
    void batchExportCancelRecoverAndTraversal() {
        QTemporaryDir dir;
        LibraryDb db;
        QVERIFY(db.open(dir.filePath("lib.sqlite")).ok());
        std::vector<BatchItem> items;
        for (int i = 0; i < 4; ++i) items.push_back({QString("song %1").arg(i), small(static_cast<std::uint64_t>(i + 1))});
        items.push_back({"../../escape", small(9)});
        items.push_back({"song 0", small(10)});  // duplicate name
        exporter::BundleOptions opt; opt.renderAudio = false; opt.includeVariations = false;
        auto out = runBatchExport(items, dir.path(), db, 3, nullptr, opt);
        QCOMPARE(out.size(), items.size());
        std::set<QString> ids, dirs;
        for (auto& o : out) {
            QVERIFY2(o.ok, o.error.toUtf8().constData());
            QVERIFY(ids.insert(o.id).second);
            QVERIFY(dirs.insert(o.directory).second);
            QVERIFY(QDir::cleanPath(o.directory).startsWith(QDir::cleanPath(dir.path())));  // no traversal
        }
        QVERIFY(!pathInside(dir.path(), "../x").ok() || pathInside(dir.path(), "../x").value().startsWith(QDir::cleanPath(dir.path())));
        LibraryQuery all; all.limit = 100;
        QCOMPARE(db.search(all).value().size(), items.size());
        std::atomic<bool> cancel{true};
        auto cancelled = runBatchExport(items, dir.path() + "/c", db, 2, &cancel, opt);
        for (auto& o : cancelled) QVERIFY(!o.ok);
        LibraryEntry stuck; stuck.id = "crashjob"; stuck.status = "running"; stuck.title = "t"; stuck.path = "p";
        QVERIFY(db.add(stuck).ok());
        QCOMPARE(db.markInterruptedJobs(), 1);  // recovery after a crash
        LibraryQuery q; q.text = "crashjob";
        QCOMPARE(db.search(q).value().front().status, QString("interrupted"));
    }
};

MG_QTEST_GUILESS_MAIN(test_playback_library, TestPlaybackLibrary)
#include "test_playback_library.moc"
