// MG-2321 (extends MG-105, backlog.r8_048.ac01): a batch export names each take's index (its position in the batch) and
// origin (queued name and seed) in the outcome and the library tags, and writes the same MIDI as a single export of the
// origin request. Planted revert: with the MG-105 code (no take index or origin) takeIndexAndOrigin fails at its first
// comparison.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/library.h"

using namespace mg;
using namespace mg::qt;

namespace {
gen::ComposeRequest small(std::uint64_t seed) { gen::ComposeRequest r; r.preset = "ambient"; r.form = "a:4,b:4"; r.seed = seed; return r; }
std::vector<BatchItem> takes() {
    return {{"song 0", small(11)}, {"song 1", small(12)}, {"song 0", small(13)}, {"a,b", small(14)}, {"../../escape", small(15)}, {"last", small(16)}};
}
exporter::BundleOptions quick() { exporter::BundleOptions o; o.renderAudio = false; o.includeVariations = false; return o; }
QByteArray sha(const QString& file) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QByteArray::fromStdString(sha256Hex(f.readAll().toStdString()));
}
}  // namespace

class TestMg2321BatchTakeOrigin : public QObject {
    Q_OBJECT
private slots:
    void takeIndexAndOrigin() {
        QTemporaryDir dir;
        LibraryDb db;
        QVERIFY(db.open(dir.filePath("lib.sqlite")).ok());
        const auto items = takes();
        const auto out = runBatchExport(items, dir.filePath("out"), db, 3, nullptr, quick());
        QCOMPARE(out.size(), items.size());
        for (std::size_t i = 0; i < items.size(); ++i) {
            QCOMPARE(out[i].takeIndex, static_cast<int>(i));
            QCOMPARE(out[i].originName, items[i].name);
            QCOMPARE(out[i].originSeed, static_cast<qint64>(items[i].request.seed));
            QVERIFY2(out[i].ok, out[i].error.toUtf8().constData());
            LibraryQuery q;
            q.tag = QString("take:%1").arg(static_cast<int>(i));
            const auto hits = db.search(q).value();
            QCOMPARE(hits.size(), std::size_t(1));  // exactly this take
            QCOMPARE(hits.front().id, out[i].id);
            QVERIFY(hits.front().tags.contains("origin:" + QString(items[i].name).replace(',', '_')));
        }
        QVERIFY(out[0].directory != out[2].directory);  // two "song 0" takes, told apart by index and folder
        std::atomic<bool> cancel{true};
        const auto cancelled = runBatchExport(items, dir.filePath("cancelled"), db, 2, &cancel, quick());
        for (std::size_t i = 0; i < cancelled.size(); ++i) {
            QVERIFY(!cancelled[i].ok);
            QCOMPARE(cancelled[i].takeIndex, static_cast<int>(i));
            QCOMPARE(cancelled[i].originName, items[i].name);
        }
    }
    // MG-4278: the result of each song says which part another engine wrote; without one it says nothing.
    void engineSwapsOfEachSong() {
        QTemporaryDir dir;
        LibraryDb db;
        QVERIFY(db.open(dir.filePath("lib.sqlite")).ok());
        gen::ComposeRequest swapped, plain;
        swapped.preset = plain.preset = "baroque_fugue";
        swapped.form = "A:8,B:2";  // the piano's engine needs four bars
        plain.form = "A:8,B:8";
        swapped.seed = plain.seed = 7;
        const auto out = runBatchExport({{"swapped", swapped}, {"plain", plain}}, dir.filePath("out"), db, 2, nullptr, quick());
        QCOMPARE(out.size(), std::size_t(2));
        QVERIFY(out[0].ok && out[1].ok);
        QCOMPARE(out[0].engineSwaps.size(), std::size_t(1));
        QCOMPARE(out[0].engineSwaps[0].asked, std::string("cnf_fugal_exposition"));
        QCOMPARE(out[0].engineSwaps[0].played, std::string("comp_block"));
        QVERIFY(out[1].engineSwaps.empty());
    }
    void originIdenticalExport() {
        QTemporaryDir dir;
        LibraryDb db;
        QVERIFY(db.open(dir.filePath("lib.sqlite")).ok());
        const auto items = takes();
        const auto out = runBatchExport(items, dir.filePath("batch"), db, 3, nullptr, quick());
        QDir().mkpath(dir.filePath("single"));
        for (std::size_t i = 0; i < items.size(); ++i) {
            QVERIFY(out[i].ok);
            auto c = gen::composeSong(items[i].request);
            QVERIFY(c.ok());
            auto b = exporter::exportBundle(c.value(), &items[i].request, dir.filePath("single").toStdString(), "t" + std::to_string(i), quick());
            QVERIFY2(b.ok(), b ? "" : b.error().message.c_str());
            const QByteArray want = sha(QString::fromStdString(b.value().directory) + "/full_composition.mid");
            QVERIFY(!want.isEmpty());
            QCOMPARE(sha(out[i].directory + "/full_composition.mid"), want);
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_mg2321_batch_take_origin, TestMg2321BatchTakeOrigin)
#include "test_mg2321_batch_take_origin.moc"
