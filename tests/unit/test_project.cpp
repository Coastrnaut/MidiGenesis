// MG-020 project persistence: atomic save, hash check, undo, recovery journal with simulated interruption.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>
#include <filesystem>
#include <iterator>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "../support/held_file.h"
#ifdef _WIN32
#include <winioctl.h>
#endif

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
// Makes the file `size` bytes long; the new space reads as zeros and takes no room on the disk. Without the mark, Windows writes all the
// zeros (257 MiB here) as soon as something is added behind them, which can take minutes on a busy disk. A disk without such files writes them.
void growWithEmptySpace(const std::string& path, std::uintmax_t size) {
#ifdef _WIN32
    const HANDLE h = CreateFileW(pathFromUtf8(path).c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD unused = 0;
        (void)DeviceIoControl(h, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &unused, nullptr);
        CloseHandle(h);
    }
#endif
    std::filesystem::resize_file(pathFromUtf8(path), size);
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
    // MG-3913: a damaged or torn record no longer hides the later autosaves.
    void journalReadsPastDamagedRecords() {
        auto record = [](const std::string& body) {
            return "MGJ1 " + std::to_string(body.size()) + " " + sha256Hex(body) + "\n" + body + "\n";
        };
        const std::string a = toJson(sample(2)).dump(), b = toJson(sample(5)).dump();
        const std::string goodB = record(b);
        struct Damage {
            const char* name;
            std::string bytes;
        };
        const std::string hashOfA = sha256Hex(a);
        const Damage damages[] = {
            {"wrong hash", "MGJ1 " + std::to_string(a.size()) + " " + std::string(64, '0') + "\n" + a + "\n"},
            {"wrong length", "MGJ1 " + std::to_string(a.size() - 3) + " " + hashOfA + "\n" + a + "\n"},
            {"torn header", "MGJ1 12"},
            {"torn body", "MGJ1 " + std::to_string(a.size()) + " " + hashOfA + "\n" + a.substr(0, a.size() / 2)},
            {"body with MGJ1", "MGJ1 40 " + std::string(64, 'f') + "\n{\"title\":\"MGJ1 9 abc\nMGJ1 5 00\n\"}"},
        };
        for (const Damage& d : damages) {
            QTemporaryDir dir;
            const std::string path = dir.filePath("journal.mgj").toStdString();
            { std::ofstream o(path, std::ios::binary); o << record(a) << d.bytes << goodB; }
            auto r = RecoveryJournal(path).recoverLatest();
            QVERIFY2(r.ok(), d.name);
            QVERIFY2(r.value().tracks[0].notes.size() == std::size_t(5), d.name);  // the later save B, not A
        }
        // Undamaged: append writes exactly the record bytes and recovers the newest content, as before.
        {
            QTemporaryDir dir;
            RecoveryJournal j(dir.filePath("journal.mgj").toStdString());
            QVERIFY(j.append(sample(2)).ok());
            QVERIFY(j.append(sample(5)).ok());
            std::ifstream in(j.path(), std::ios::binary);
            const std::string written((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            QCOMPARE(written, record(a) + goodB);
            QCOMPARE(j.recoverLatest().value().tracks[0].notes.size(), std::size_t(5));
        }
        // Every record damaged: nothing is offered (journal.empty), and a false header is never accepted.
        {
            QTemporaryDir dir;
            const std::string path = dir.filePath("journal.mgj").toStdString();
            { std::ofstream o(path, std::ios::binary); o << damages[0].bytes << damages[4].bytes << damages[3].bytes; }
            auto r = RecoveryJournal(path).recoverLatest();
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString("journal.empty"));
        }
    }
    // MG-4202: a whole record that lost only its line break counts, whatever follows it. The songs have 2, 5 and 7 notes.
    void journalCountsARecordWithoutItsLineBreak() {
        auto header = [](std::size_t length, const std::string& hash) { return "MGJ1 " + std::to_string(length) + " " + hash + "\n"; };
        auto record = [&](const std::string& body, const std::string& end) { return header(body.size(), sha256Hex(body)) + body + end; };
        const std::string older = toJson(sample(2)).dump(), a = toJson(sample(5)).dump(), b = toJson(sample(7)).dump();
        Composition named = sample(5);
        named.title = "MGJ1 9 abc\nMGJ1 5 00";  // written as one line: a line break in a title is two characters
        const std::string titled = toJson(named).dump();
        const std::string cutA = record(a, "");
        const std::string damagedB = header(b.size(), std::string(64, '0')) + b + "\n";
        const std::string tornB = header(b.size(), sha256Hex(b)) + b.substr(0, b.size() / 2);
        struct Case {
            const char* name;
            std::string bytes;
            std::size_t notes;
        };
        const Case cases[] = {
            {"scenario 1: a torn record behind it", cutA + tornB, 5},
            {"scenario 1: a torn header behind it", cutA + "MGJ1 12", 5},
            {"a later autosave with a wrong check sum behind it", cutA + damagedB, 5},
            {"scenario 2: a whole record behind it", cutA + record(b, "\n"), 7},
            {"scenario 3: an older record in front", record(older, "\n") + cutA + tornB, 5},
            {"scenario 4: other bytes behind it", cutA + "}}} no record", 5},
            {"last in the file", record(older, "\n") + cutA, 5},
            {"several in a row", record(older, "") + cutA + record(b, "") + damagedB, 7},
            {"a header text in its title", record(titled, "") + tornB, 5},
            {"a header text in its title, a whole record right behind it", record(titled, "") + record(b, "\n"), 7},
            {"its line break was changed", record(a, "#") + tornB, 5},
            {"a length that ends inside the next record", record(older, "\n") + header(b.size() + 20, sha256Hex(a)) + a + "\n" + damagedB, 2},
            {"length 0 behind it", cutA + header(0, sha256Hex(std::string())) + "\n", 5},
        };
        for (const Case& c : cases) {
            QTemporaryDir dir;
            const std::string path = dir.filePath("journal.mgj").toStdString();
            { std::ofstream o(path, std::ios::binary); o << c.bytes; }
            auto r = RecoveryJournal(path).recoverLatest();
            QVERIFY2(r.ok(), c.name);
            QVERIFY2(r.value().tracks[0].notes.size() == c.notes, c.name);
        }
    }
    // MG-4202: the work stays bounded by the length of the file. Reading every claimed length, or looking for the line
    // break of every header text on one line, takes far longer than the limit here.
    void longDamagedJournalIsReadQuickly() {
        const std::string body = toJson(sample(5)).dump();
        const std::string good = "MGJ1 " + std::to_string(body.size()) + " " + sha256Hex(body) + "\n" + body + "\n";
        constexpr std::size_t kHeaders = 20000, kLine = 5 + 8 + 1 + 64 + 1;  // each header claims all that is behind it
        std::string claims = good;
        claims.reserve(good.size() + kHeaders * kLine);
        for (std::size_t i = 1; i <= kHeaders; ++i) {
            const std::string length = std::to_string((kHeaders - i) * kLine);
            claims += "MGJ1 " + std::string(8 - length.size(), '0') + length + " " + std::string(64, 'f') + "\n";
        }
        std::string oneLine = good;
        oneLine.reserve(good.size() + 600000 * 5);
        for (int i = 0; i < 600000; ++i) oneLine += "MGJ1 ";
        for (const std::string* file : {&claims, &oneLine}) {
            QTemporaryDir dir;
            const std::string path = dir.filePath("journal.mgj").toStdString();
            { std::ofstream o(path, std::ios::binary); o << *file; }
            QElapsedTimer clock;
            clock.start();
            auto r = RecoveryJournal(path).recoverLatest();
            const qint64 ms = clock.elapsed();
            QVERIFY(r.ok());
            QCOMPARE(r.value().tracks[0].notes.size(), std::size_t(5));
            QVERIFY2(ms < 10000, qPrintable(QString("%1 ms").arg(ms)));
        }
    }
    // MG-4496: a recovery file of more than 256 MiB still gives its newest song. The front of the file is empty space.
    void largeJournalGivesItsNewestSong() {
        QTemporaryDir dir;
        RecoveryJournal j(dir.filePath("journal.mgj").toStdString());
        QVERIFY(j.append(sample(2)).ok());
        growWithEmptySpace(j.path(), std::uintmax_t(257) * 1024 * 1024);
        QVERIFY(j.append(sample(3)).ok());
        auto r = j.recoverLatest();
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().code.c_str());
        QCOMPARE(r.value().tracks[0].notes.size(), std::size_t(3));
        QVERIFY(j.append(sample(4)).ok());  // the next save cuts the file down
        QVERIFY(std::filesystem::file_size(j.path()) < 1024 * 1024);
        QCOMPARE(j.recoverLatest().value().tracks[0].notes.size(), std::size_t(4));
    }
    // MG-4496: the same song again adds nothing.
    void unchangedSongIsNotWrittenAgain() {
        QTemporaryDir dir;
        RecoveryJournal j(dir.filePath("journal.mgj").toStdString());
        QVERIFY(j.append(sample(2)).ok());
        const auto once = std::filesystem::file_size(j.path());
        QVERIFY(j.append(sample(2)).ok());
        QCOMPARE(std::filesystem::file_size(j.path()), once);
        QVERIFY(j.append(sample(3)).ok());
        QVERIFY(j.append(sample(2)).ok());  // back to the first song: it is the newest again
        QVERIFY(std::filesystem::file_size(j.path()) > 2 * once);
        QCOMPARE(j.recoverLatest().value().tracks[0].notes.size(), std::size_t(2));
        { std::ofstream o(j.path(), std::ios::binary | std::ios::app); o << "MGJ1 99999 deadbeef\n{\"partial"; }
        const auto torn = std::filesystem::file_size(j.path());
        QVERIFY(j.append(sample(2)).ok());  // a torn end is not "the same song"
        QVERIFY(std::filesystem::file_size(j.path()) > torn);
    }
    // MG-4496: the trimmed file holds the newest older song and the new one, so a torn end still leaves a whole song.
    void trimmedJournalKeepsTwoSongs() {
        const auto large = [](const std::string& path, int notes) {
            RecoveryJournal j(path);
            if (!j.append(sample(9)).ok()) return false;
            growWithEmptySpace(path, kRecoveryTrimBytes);
            const std::string body = toJson(sample(notes)).dump();
            std::ofstream o(path, std::ios::binary | std::ios::app);
            o << "MGJ1 " << body.size() << " " << sha256Hex(body) << "\n" << body << "\n";
            return bool(o.flush());
        };
        QTemporaryDir dir;
        const std::string path = dir.filePath("journal.mgj").toStdString();
        QVERIFY(large(path, 5));
        QVERIFY(RecoveryJournal(path).append(sample(7)).ok());
        QVERIFY(std::filesystem::file_size(path) < 1024 * 1024);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files).size(), 1);  // no copy or temporary file stays behind
        QCOMPARE(RecoveryJournal(path).recoverLatest().value().tracks[0].notes.size(), std::size_t(7));
        std::filesystem::resize_file(path, std::filesystem::file_size(path) - 10);
        QCOMPARE(RecoveryJournal(path).recoverLatest().value().tracks[0].notes.size(), std::size_t(5));

        // Another program holds the file open, so on Windows it can't be replaced: the new song is saved all the same.
        const std::string held = dir.filePath("held.mgj").toStdString();
        QVERIFY(large(held, 5));
        {
            std::ifstream reader(held, std::ios::binary);
            QVERIFY(reader.good());
            QVERIFY(RecoveryJournal(held).append(sample(7)).ok());
        }
        QCOMPARE(RecoveryJournal(held).recoverLatest().value().tracks[0].notes.size(), std::size_t(7));
#ifdef _WIN32
        QVERIFY(std::filesystem::file_size(held) > kRecoveryTrimBytes);  // added to, not cut: nothing of it was removed (FR-004)
#endif

        // No whole song in a large file: nothing of it is thrown away.
        const std::string damaged = dir.filePath("damaged.mgj").toStdString();
        { std::ofstream o(damaged, std::ios::binary); o << "MGJ1 5 00\nabcde\n"; }
        growWithEmptySpace(damaged, kRecoveryTrimBytes);
        QVERIFY(RecoveryJournal(damaged).append(sample(7)).ok());
        QVERIFY(std::filesystem::file_size(damaged) > kRecoveryTrimBytes);
        QCOMPARE(RecoveryJournal(damaged).recoverLatest().value().tracks[0].notes.size(), std::size_t(7));
    }
    // MG-4496 FR-007: a song whose record is larger than what reading takes back is refused with journal.too_large, and the file
    // stays byte for byte as it was. The reading limit is made small for the test; the product's is kMaxProjectFileBytes (256 MiB).
    void tooLargeSongIsRefused() {
        QTemporaryDir dir;
        const std::string path = dir.filePath("journal.mgj").toStdString();
        const std::size_t limit = toJson(sample(40)).dump().size();  // sample(40)'s record is larger: its header comes on top
        Json::Limits small = projectJsonLimits();
        small.maxBytes = limit;
        RecoveryJournal j(path, small);
        QVERIFY(j.append(sample(2)).ok());
        const auto bytes = [&] {
            std::ifstream in(path, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        };
        const std::string before = bytes();
        const Status st = j.append(sample(40));
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("journal.too_large"));
        QCOMPARE(bytes(), before);
        QCOMPARE(j.recoverLatest().value().tracks[0].notes.size(), std::size_t(2));
    }
    // MG-4496 FR-009 (ruling 510, R3): the end of a file above the reading limit that another program holds for a moment is read after
    // the wait, as a save waits (MG-5245). Windows: the hold refuses even reading; Linux and macOS: nothing is in the way.
    // The reading limit is made small, so the file is small, too: what counts is the wait, not the size. The wait ends when the file is
    // free, never by its own limit (2.5 s in the product), so a slow machine changes nothing.
    void heldLargeJournalIsWaitedFor() {
        QTemporaryDir dir;
        const std::string path = dir.filePath("journal.mgj").toStdString();
        Json::Limits small = projectJsonLimits();
        small.maxBytes = 64 * 1024;
        QVERIFY(RecoveryJournal(path).append(sample(2)).ok());
        std::filesystem::resize_file(path, small.maxBytes + 1);
        {
            const std::string body = toJson(sample(3)).dump();
            std::ofstream o(path, std::ios::binary | std::ios::app);
            o << "MGJ1 " << body.size() << " " << sha256Hex(body) << "\n" << body << "\n";
        }
        const mg::platform::HeldFileWait untilFree(std::chrono::minutes(4));
        mg::test::HeldFile held(path, mg::test::Shares::Nothing, std::chrono::milliseconds(300));
        QVERIFY(held.held());
        const auto r = RecoveryJournal(path, small).recoverLatest();
        if constexpr (mg::test::kHoldsBlock) QVERIFY(mg::test::HeldFile::Clock::now() >= held.until());  // not read before it was free
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().code.c_str());
        QCOMPARE(r.value().tracks[0].notes.size(), std::size_t(3));
    }
    // MG-4496 FR-007 (ruling 510, R2): a song within the byte limit that reading still couldn't give back, because it has more elements
    // than a project file may have, is refused the same way, before any cut, so the earlier readable song stays. The element limit is
    // made small for the test; the product's is kMaxProjectJsonElements (12,000,000).
    void tooManyElementsIsRefusedBeforeTheCut() {
        QTemporaryDir dir;
        const std::string path = dir.filePath("journal.mgj").toStdString();
        Json::Limits few = projectJsonLimits();
        few.maxElements = 200;  // sample(2) has fewer elements, sample(40) more (each note alone is several)
        {
            RecoveryJournal first(path);
            QVERIFY(first.append(sample(9)).ok());
        }
        growWithEmptySpace(path, kRecoveryTrimBytes);  // large enough that the next save would cut
        {
            const std::string body = toJson(sample(2)).dump();
            std::ofstream o(path, std::ios::binary | std::ios::app);
            o << "MGJ1 " << body.size() << " " << sha256Hex(body) << "\n" << body << "\n";
        }
        const auto size = std::filesystem::file_size(path);
        RecoveryJournal j(path, few);
        const Status st = j.append(sample(40));
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("journal.too_large"));
        QCOMPARE(std::filesystem::file_size(path), size);  // not cut, nothing added
        QCOMPARE(j.recoverLatest().value().tracks[0].notes.size(), std::size_t(2));
    }
};

MG_QTEST_GUILESS_MAIN(test_project, TestProject)
#include "test_project.moc"
