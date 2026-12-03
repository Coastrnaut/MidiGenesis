// MG-020 project persistence: atomic save, hash check, undo, recovery journal with simulated interruption.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>

#include "midigenesis/core/project.h"

using namespace mg;

namespace {
Composition sample(int notes) {
    Composition c;
    c.title = "Persist";
    Track t; t.id = c.allocateId(); t.role = TrackRole::Lead;
    for (int i = 0; i < notes; ++i) t.notes.push_back({c.allocateId(), i * 240, 200, 60 + (i % 12), 90});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestProject : public QObject {
    Q_OBJECT
private slots:
    void sha256KnownVectors() {
        QCOMPARE(QString::fromStdString(sha256Hex(std::string())), QString("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
        QCOMPARE(QString::fromStdString(sha256Hex(std::string("abc"))), QString("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
        QCOMPARE(QString::fromStdString(sha256Hex(std::string(1000, 'a'))), QString("41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3"));
    }
    void saveLoadRoundTrip() {
        QTemporaryDir dir;
        std::string p = dir.filePath("song.mgproj").toStdString();
        auto c = sample(10);
        QVERIFY(saveProject(p, c).ok());
        auto back = loadProject(p);
        QVERIFY(back.ok());
        QCOMPARE(QString::fromStdString(toJson(back.value()).dump()), QString::fromStdString(toJson(c).dump()));
    }
    // MG-138: round-1 projects naming a removed neural engine still open unchanged (legacy content is preserved, not rewritten).
    void legacyNeuralEngineProjectRoundTrip() {
        QTemporaryDir dir;
        std::string p = dir.filePath("legacy.mgproj").toStdString();
        auto c = sample(4);
        QVERIFY(!c.tracks.empty());
        c.tracks[0].engine = "neural:legacy_continuation";
        QVERIFY(saveProject(p, c).ok());
        auto back = loadProject(p);
        QVERIFY(back.ok());
        QCOMPARE(back.value().tracks[0].engine, std::string("neural:legacy_continuation"));
        QCOMPARE(QString::fromStdString(toJson(back.value()).dump()), QString::fromStdString(toJson(c).dump()));
    }
    void corruptedOrTruncatedRefused() {
        QTemporaryDir dir;
        std::string p = dir.filePath("song.mgproj").toStdString();
        QVERIFY(saveProject(p, sample(5)).ok());
        auto text = readText(p).value();
        { std::ofstream o(p, std::ios::binary | std::ios::trunc); o << text.substr(0, text.size() / 2); }
        auto r = loadProject(p);
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("project.hash_mismatch"));
        QVERIFY(!loadProject(dir.filePath("missing.mgproj").toStdString()).ok());
    }
    void interruptionPreservesLastValidFile() {
        QTemporaryDir dir;
        std::string p = dir.filePath("song.mgproj").toStdString();
        auto v1 = sample(4);
        QVERIFY(saveProject(p, v1).ok());
        // Simulated interruption: a stale temp file left by a crashed writer must not affect the real file.
        { std::ofstream o(p + ".tmp", std::ios::binary); o << "garbage-partial-write"; }
        auto still = loadProject(p);
        QVERIFY(still.ok());
        QCOMPARE(still.value().tracks[0].notes.size(), std::size_t(4));
        // Next save replaces atomically and keeps a backup of the previous valid version.
        QVERIFY(saveProject(p, sample(8)).ok());
        QCOMPARE(loadProject(p).value().tracks[0].notes.size(), std::size_t(8));
        QCOMPARE(loadProject(p + ".bak").value().tracks[0].notes.size(), std::size_t(4));
        // Writing into a non-existent directory fails without touching anything.
        QVERIFY(!saveProject(dir.filePath("nope/x.mgproj").toStdString(), v1).ok());
    }
    void undoRedo() {
        UndoHistory h(3);
        QVERIFY(!h.canUndo());
        h.push(sample(1), "a");
        h.push(sample(2), "b");
        h.push(sample(3), "c");
        QCOMPARE(h.undo()->tracks[0].notes.size(), std::size_t(2));
        QCOMPARE(h.redo()->tracks[0].notes.size(), std::size_t(3));
        h.undo();
        h.push(sample(9), "d");  // branch truncates redo
        QVERIFY(!h.canRedo());
        h.push(sample(10), "e");
        QCOMPARE(h.size(), std::size_t(3));  // capacity bound
    }
    void journalRecoversLastCompleteSnapshot() {
        QTemporaryDir dir;
        RecoveryJournal j(dir.filePath("journal.mgj").toStdString());
        QVERIFY(!j.recoverLatest().ok());
        QVERIFY(j.append(sample(2)).ok());
        QVERIFY(j.append(sample(3)).ok());
        { std::ofstream o(j.path(), std::ios::binary | std::ios::app); o << "MGJ1 99999 deadbeef\n{\"partial"; }  // torn write
        auto r = j.recoverLatest();
        QVERIFY(r.ok());
        QCOMPARE(r.value().tracks[0].notes.size(), std::size_t(3));
        QVERIFY(j.clear().ok());
        QVERIFY(!j.recoverLatest().ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_project, TestProject)
#include "test_project.moc"
