// MG-1632 (CAP-0228 AC-3, backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed): No, Escape and the close
// button keep the recovery journal, and Discard asks for confirmation. The real dialogs are answered by key presses,
// the close button or a button from a timer; the oracle is the journal file's bytes. Also: after keeping, the window
// autosaves to recovery-2.mgj and never writes the kept journal, which a new window offers again. (The song workspace
// question's Escape and close button open read-only through its explicit escape button; that this writes nothing is
// test_studio_recovery's openReadOnlyWritesNothing.) Offscreen, scratch folders, nothing sent.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QDir>
#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QPointer>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "recovery_prompt.h"
#include "../support/held_file.h"

#include <chrono>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

Composition song(int offset) {
    Composition c;
    c.title = "Journal";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

QByteArray bytes(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}

// Leaves a journal behind, as a crashed session does (the window goes away without a clean close).
void crash(QTemporaryDir& d) {
    MainWindow w(opts(d));
    w.document()->setComposition(song(0), "work");
    QVERIFY(w.document()->autosave().ok());
}

// Answers the modal dialogs as they appear, one step per new dialog: "esc", "enter", "close", "no", "discard" (the
// offer's standard buttons) or a button's objectName (the confirmation).
class Answerer : public QObject {
public:
    explicit Answerer(QStringList steps) : steps_(std::move(steps)) {
        connect(&timer_, &QTimer::timeout, this, [this] { tick(); });
        timer_.start(10);
    }
    int answered() const { return answered_; }

private:
    void tick() {
        QWidget* w = QApplication::activeModalWidget();
        if (!w || w == last_ || steps_.isEmpty()) return;
        last_ = w;
        const QString step = steps_.takeFirst();
        ++answered_;
        if (step == "esc") QTest::keyClick(w, Qt::Key_Escape);
        else if (step == "enter") QTest::keyClick(w, Qt::Key_Return);
        else if (step == "close") w->close();
        else if (step == "no" || step == "discard") {
            auto* box = qobject_cast<QMessageBox*>(w);
            if (auto* b = box ? box->button(step == "no" ? QMessageBox::No : QMessageBox::Discard) : nullptr) b->click();
        } else if (auto* b = w->findChild<QAbstractButton*>(step)) b->click();
    }
    QStringList steps_;
    QTimer timer_;
    QPointer<QWidget> last_;
    int answered_ = 0;
};
// Another studio: holds named locks on its own thread (on Windows a named lock is the thread's own) until it is released or goes
// away, so a check that fails first still ends the thread (fourth reading).
class OtherStudio {
public:
    explicit OtherStudio(const std::vector<std::string>& names) {
        std::promise<bool> taken;
        std::future<bool> got = taken.get_future();
        std::future<void> released = release_.get_future();
        thread_ = std::thread([names, &taken, released = std::move(released)]() mutable {
            std::vector<std::unique_ptr<platform::NamedProcessLock>> locks;
            bool all = true;
            for (const std::string& n : names) {
                locks.push_back(std::make_unique<platform::NamedProcessLock>(n));
                all = locks.back()->acquire(false) && all;
            }
            taken.set_value(all);
            released.wait();
        });
        held_ = got.get();
    }
    ~OtherStudio() { release(); }
    OtherStudio(const OtherStudio&) = delete;
    OtherStudio& operator=(const OtherStudio&) = delete;
    void release() {
        if (!thread_.joinable()) return;
        release_.set_value();
        thread_.join();
    }
    bool held() const { return held_; }

private:
    std::promise<void> release_;
    std::thread thread_;
    bool held_ = false;
};
std::string lockOf(const QString& path) { return StudioDocument::journalLockNameFor(path); }
struct NoBeforeMarkHook {  // takes the test hook away again, also when a check fails
    ~NoBeforeMarkHook() { StudioDocument::setBeforeMarkForTest({}); }
};
}  // namespace

class TestRecoveryJournalKept : public QObject {
    Q_OBJECT
private slots:
    void escapeKeepsJournal() { keeps({"esc"}, 1); }
    void noKeepsJournal() { keeps({"no"}, 1); }
    void closeButtonKeepsJournal() { keeps({"close"}, 1); }
    void discardThenEscapeKeeps() { keeps({"discard", "esc"}, 2); }
    void discardThenEnterKeeps() { keeps({"discard", "enter"}, 2); }
    void discardThenCloseKeeps() { keeps({"discard", "close"}, 2); }

    void confirmedDiscardDeletes() {
        QTemporaryDir d;
        crash(d);
        const QString journal = d.filePath("recovery.mgj");
        QVERIFY(QFile::exists(journal));
        MainWindow w(opts(d));
        Answerer a({"discard", "recoveryConfirmDiscard"});
        QVERIFY(!w.checkRecovery());
        QCOMPARE(a.answered(), 2);
        QVERIFY(!QFile::exists(journal));
        QCOMPARE(w.statusText(), QString("Discarded the recovery journal."));
        MainWindow next(opts(d));
        QVERIFY(!next.document()->hasRecovery());
    }

    void restoreRestores() {
        QTemporaryDir d;
        crash(d);
        MainWindow w(opts(d));
        Answerer a({"enter"});  // Enter = Yes (restore), the default button
        QVERIFY(w.checkRecovery());
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(1));
        QVERIFY(w.statusText().startsWith("Restored"));
    }

    // MG-4202: the newest autosave lost only its line break and the one behind it is torn. Yes restores the newest whole one.
    void restoreOffersARecordWithoutItsLineBreak() {
        QTemporaryDir d;
        crash(d);  // the older autosave: the lowest note is 60
        const QString journal = d.filePath("recovery.mgj");
        QVERIFY(RecoveryJournal(journal.toStdString()).append(song(5)).ok());
        QFile f(journal);
        QVERIFY(f.resize(f.size() - 1));
        QVERIFY(f.open(QIODevice::Append));
        QVERIFY(f.write("MGJ1 99999 deadbeef\n{\"tracks\":[") > 0);
        f.close();
        MainWindow w(opts(d));
        Answerer a({"enter"});  // Enter = Yes (restore)
        QVERIFY(w.checkRecovery());
        QCOMPARE(a.answered(), 1);
        QCOMPARE(w.document()->comp().tracks.size(), std::size_t(1));
        QCOMPARE(w.document()->comp().tracks[0].notes[0].pitch, 65);
    }

    // MG-4496 (ruling 510, R1): a recovery file that gives no song is named and moved aside under a new name, byte for byte; this window
    // goes on with recovery.mgj and never writes or deletes the moved file.
    void unreadableJournalIsSaidAndMovedAside() {
        QTemporaryDir d;
        const QString journal = d.filePath("recovery.mgj");
        QFile f(journal);
        QVERIFY(f.open(QIODevice::WriteOnly));
        const QByteArray damaged = "MGJ1 99999 deadbeef\n{\"tracks\":[";
        QCOMPARE(f.write(damaged), qint64(damaged.size()));
        f.close();
        MainWindow w(opts(d));
        QVERIFY(!w.checkRecovery());
        QVERIFY(!QFile::exists(journal));
        const QStringList aside = QDir(d.path()).entryList({"recovery.unreadable-*.mgj"}, QDir::Files);
        QCOMPARE(aside.size(), 1);
        const QString moved = d.filePath(aside.first());
        QCOMPARE(bytes(moved), damaged);
        QVERIFY2(w.statusText().contains("can't be read") && w.statusText().contains(aside.first()), qPrintable(w.statusText()));
        w.document()->setComposition(song(5), "new work");
        QVERIFY(w.document()->autosave().ok());
        QCOMPARE(QDir::cleanPath(w.document()->journalPath()), QDir::cleanPath(journal));  // the usual name, not recovery-2.mgj
        QVERIFY(QFile::exists(journal));
        w.setCloseDecider([] { return 1; });
        QVERIFY(w.close());
        QCOMPARE(bytes(moved), damaged);
        QVERIFY(!QFile::exists(d.filePath("recovery-2.mgj")));
    }

    // MG-4496 (second reading, F1): a recovery file with a whole song that another program holds longer than the window's wait is read
    // once, kept under its name, said, and offered at the next start; it is never moved aside. Windows only blocks the reading.
    void heldGoodSongIsKeptAndOfferedLater() {
        for (const int ms : {350, 1200}) {
            QTemporaryDir d;
            crash(d);  // a whole song: the lowest note is 60
            const QString journal = d.filePath("recovery.mgj");
            const QByteArray before = bytes(journal);
            {
                const platform::HeldFileWait wait(std::chrono::milliseconds(250));  // the window thread's limit
                // T1 (third reading): the window is made first; making it doesn't look at the file, and the hold starts right
                // before the start's one reading, so that the hold outlasts the wait.
                MainWindow w(opts(d));
                int offered = 0;
                w.setRecoveryOfferDecider([&] {
                    ++offered;
                    return JournalOffer::Keep;
                });
                mg::test::HeldFile held(std::filesystem::path(journal.toStdWString()), mg::test::Shares::Nothing, std::chrono::milliseconds(ms));
                QVERIFY(held.held());
                const bool restored = w.checkRecovery();
                QVERIFY(!restored);
                if constexpr (mg::test::kHoldsBlock) {
                    QCOMPARE(offered, 0);
                    QVERIFY2(w.statusText().contains("can't be opened now") && w.statusText().contains("recovery.mgj"), qPrintable(w.statusText()));
                } else {
                    QCOMPARE(offered, 1);
                }
                QVERIFY(QDir(d.path()).entryList({"recovery.unreadable-*"}, QDir::Files).isEmpty());
                QVERIFY(QFileInfo(w.document()->journalPath()).fileName() != "recovery.mgj");  // it writes beside the kept file
                held.wait();
            }  // gone without a clean close
            QCOMPARE(bytes(journal), before);
            MainWindow next(opts(d));
            next.setRecoveryOfferDecider([] { return JournalOffer::Restore; });
            QVERIFY2(next.checkRecovery(), qPrintable(QString::number(ms) + " ms: " + next.statusText()));
            QCOMPARE(next.document()->comp().tracks[0].notes[0].pitch, 60);
        }
    }

    // MG-4496 (second reading, F1): a damaged file that can't be moved aside (another program holds it, letting others read and write but not
    // rename) stays unchanged, is said with row 1b's words, and the window writes beside it.
    void damagedHeldFileCantBeMoved() {
        QTemporaryDir d;
        const QString journal = d.filePath("recovery.mgj");
        const QByteArray damaged = "MGJ1 99999 deadbeef\n{\"tracks\":[";
        {
            QFile f(journal);
            QVERIFY(f.open(QIODevice::WriteOnly));
            QCOMPARE(f.write(damaged), qint64(damaged.size()));
        }
        {
            const platform::HeldFileWait wait(std::chrono::milliseconds(250));
            MainWindow w(opts(d));  // T1: made before the hold starts
            mg::test::HeldFile held(std::filesystem::path(journal.toStdWString()), mg::test::Shares::ReadWrite, std::chrono::milliseconds(1500));
            QVERIFY(held.held());
            QVERIFY(!w.checkRecovery());
            if constexpr (mg::test::kHoldsBlock) {
                QVERIFY2(w.statusText().contains("can't be moved aside") && w.statusText().contains("recovery.mgj"), qPrintable(w.statusText()));
                QVERIFY(QDir(d.path()).entryList({"recovery.unreadable-*"}, QDir::Files).isEmpty());
                w.document()->setComposition(song(5), "new work");
                QVERIFY(w.document()->autosave().ok());
                QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery-2.mgj"));
                QVERIFY(QFile::exists(d.filePath("recovery-2.mgj")));
                QCOMPARE(bytes(journal), damaged);
            } else {
                QCOMPARE(QDir(d.path()).entryList({"recovery.unreadable-*"}, QDir::Files).size(), 1);
            }
            held.wait();
        }
    }

    // MG-4496 (ruling 511, N3): a recovery file of a newer version stays under its name and is named; the file a window wrote beside it is
    // offered at a later start, but not while a running window uses it.
    void besideFileOfferedAtALaterStart() {
        QTemporaryDir d;
        const QString journal = d.filePath("recovery.mgj");
        std::string body = toJson(song(0)).dump();
        const auto at = body.find("\"schemaVersion\":");
        QVERIFY(at != std::string::npos);
        body.replace(at, body.find_first_of(",}", at) - at, "\"schemaVersion\":9999");
        {
            QFile f(journal);
            QVERIFY(f.open(QIODevice::WriteOnly));
            const std::string record = "MGJ1 " + std::to_string(body.size()) + " " + sha256Hex(body) + "\n" + body + "\n";
            QCOMPARE(f.write(record.data(), qint64(record.size())), qint64(record.size()));
        }
        const QByteArray newer = bytes(journal);
        {
            MainWindow a(opts(d));
            int offered = 0;
            a.setRecoveryOfferDecider([&] {
                ++offered;
                return JournalOffer::Keep;
            });
            QVERIFY(!a.checkRecovery());
            QCOMPARE(offered, 0);
            QVERIFY2(a.statusText().contains("newer version") && a.statusText().contains("recovery.mgj"), qPrintable(a.statusText()));
            a.document()->setComposition(song(5), "work");
            QVERIFY(a.document()->autosave().ok());
            QCOMPARE(QFileInfo(a.document()->journalPath()).fileName(), QString("recovery-2.mgj"));
            MainWindow b(opts(d));  // a still runs and uses recovery-2.mgj
            int offeredToB = 0;
            b.setRecoveryOfferDecider([&] {
                ++offeredToB;
                return JournalOffer::Keep;
            });
            QVERIFY(!b.checkRecovery());
            QCOMPARE(offeredToB, 0);
        }  // both go away without a clean close, as in a crash
        QCOMPARE(bytes(journal), newer);
        QVERIFY(QDir(d.path()).entryList({"recovery.unreadable-*"}, QDir::Files).isEmpty());
        MainWindow next(opts(d));
        next.setRecoveryOfferDecider([] { return JournalOffer::Restore; });
        QVERIFY2(next.checkRecovery(), qPrintable(next.statusText()));
        QCOMPARE(next.document()->comp().tracks[0].notes[0].pitch, 65);
        QCOMPARE(bytes(journal), newer);
    }

    // MG-4496 (third reading, B1): the mark of a journal path follows the named lock. While another thread holds it (on Windows a named
    // lock is the thread's own, as another studio's would be), a window doesn't take the file over, doesn't offer its song and takes
    // the next number for its own autosaves; once it is free, the file is offered.
    void journalMarkFollowsTheNamedLock() {
        QTemporaryDir d;
        const QString beside = d.filePath("recovery-2.mgj");
        QVERIFY(RecoveryJournal(beside.toStdString()).append(song(5)).ok());
        OtherStudio other({lockOf(beside), lockOf(d.filePath("recovery-3.mgj"))});  // a song, and a name not written yet
        QVERIFY(other.held());
        {
            MainWindow w(opts(d));
            int offered = 0;
            w.setRecoveryOfferDecider([&] {
                ++offered;
                return JournalOffer::Keep;
            });
            QVERIFY(!w.checkRecovery());
            QCOMPARE(offered, 0);  // another studio uses it
            QVERIFY(!w.document()->useJournal(beside));
            QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery.mgj"));  // the path stays as it was
            QVERIFY(QFileInfo::exists(d.filePath("recovery-2.mgj")));
        }
        {
            MainWindow w(opts(d));
            QVERIFY(!QFileInfo::exists(d.filePath("recovery-3.mgj")));
            QVERIFY(w.document()->keepJournalForLater());  // recovery-2.mgj exists, recovery-3.mgj is another studio's
            QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery-4.mgj"));
        }
        other.release();
        MainWindow next(opts(d));
        next.setRecoveryOfferDecider([] { return JournalOffer::Restore; });
        QVERIFY2(next.checkRecovery(), qPrintable(next.statusText()));
        QCOMPARE(next.document()->comp().tracks[0].notes[0].pitch, 65);
    }

    // MG-4496 (third reading): two files beside the usual one hold songs. The one written last is offered, the other stays unchanged
    // and is named; after Discard the next start offers the other. The file times are set by hand, so the clock doesn't matter.
    void twoSongFilesWrittenLastOffered() {
        QTemporaryDir d;
        // T3 (fourth reading): the file written last has the lower number, so a choice by number fails.
        const QString later = d.filePath("recovery-2.mgj"), older = d.filePath("recovery-3.mgj");
        QVERIFY(RecoveryJournal(later.toStdString()).append(song(5)).ok());
        QVERIFY(RecoveryJournal(older.toStdString()).append(song(7)).ok());
        const QDateTime now = QDateTime::currentDateTimeUtc();
        for (const auto& [path, age] : {std::pair{later, 50}, std::pair{older, 100}}) {
            QFile f(path);
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.setFileTime(now.addSecs(-age), QFileDevice::FileModificationTime));
        }
        const QByteArray olderBytes = bytes(older);
        {
            MainWindow w(opts(d));
            w.setRecoveryOfferDecider([] { return JournalOffer::Discard; });
            QVERIFY(!w.checkRecovery());
            QVERIFY2(w.statusText().contains("Discarded") && w.statusText().contains("recovery-3.mgj"), qPrintable(w.statusText()));
            QVERIFY(!QFileInfo::exists(later));  // the offered one, written last, was discarded
            QCOMPARE(bytes(older), olderBytes);
        }
        MainWindow next(opts(d));
        next.setRecoveryOfferDecider([] { return JournalOffer::Restore; });
        QVERIFY2(next.checkRecovery(), qPrintable(next.statusText()));
        QCOMPARE(next.document()->comp().tracks[0].notes[0].pitch, 67);
    }

    // MG-4496 (fourth reading, T2 and B3): the gap between looking and taking. Another start takes recovery-3.mgj there: the refusal
    // inside the start's choice leaves it out, unnamed, and the next newest is offered. Another start takes recovery-4.mgj, decides
    // and closes there (the file is gone): it is left out too. A name that another start takes in the same gap makes
    // keepJournalForLater take the next number.
    void journalTakenBetweenLookAndTake() {
        QTemporaryDir d;
        int age = 100;
        for (const int n : {2, 3, 4}) {  // recovery-4.mgj is written last, then recovery-3.mgj
            const QString path = d.filePath(QString("recovery-%1.mgj").arg(n));
            QVERIFY(RecoveryJournal(path.toStdString()).append(song(n)).ok());
            QFile f(path);
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.setFileTime(QDateTime::currentDateTimeUtc().addSecs(-(age -= 30)), QFileDevice::FileModificationTime));
        }
        std::unique_ptr<OtherStudio> other;
        bool goneLookedAt = false;
        StudioDocument::setBeforeMarkForTest([&](const QString& p) {
            const QString name = QFileInfo(p).fileName();
            if (name == "recovery-4.mgj" && !goneLookedAt) goneLookedAt = QFile::remove(p);
            if (name == "recovery-3.mgj" && !other) other = std::make_unique<OtherStudio>(std::vector<std::string>{lockOf(p)});
        });
        const NoBeforeMarkHook noHook;
        {
            MainWindow w(opts(d));
            w.setRecoveryOfferDecider([] { return JournalOffer::Restore; });
            QVERIFY2(w.checkRecovery(), qPrintable(w.statusText()));
            QVERIFY(goneLookedAt && other && other->held());
            QCOMPARE(w.document()->comp().tracks[0].notes[0].pitch, 62);  // recovery-2.mgj
            QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery-2.mgj"));
            QVERIFY2(!w.statusText().contains("recovery-3.mgj") && !w.statusText().contains("recovery-4.mgj"), qPrintable(w.statusText()));
        }
        QTemporaryDir e;
        std::unique_ptr<OtherStudio> took;
        StudioDocument::setBeforeMarkForTest([&](const QString& p) {
            if (QFileInfo(p).fileName() == "recovery-2.mgj" && !took) took = std::make_unique<OtherStudio>(std::vector<std::string>{lockOf(p)});
        });
        MainWindow w(opts(e));
        QVERIFY(w.document()->keepJournalForLater());
        QVERIFY(took && took->held());
        QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery-3.mgj"));
    }

    // MG-4790: a recovery file that this version can't read keeps its bytes through the start, an autosave, a save, more work and a normal
    // close, and only this window's own file goes. A file with a whole song and a newer version's record behind it is such a file too.
    void unreadableFileSurvivesSaveAndClose() {
        const auto record = [](const std::string& body) { return "MGJ1 " + std::to_string(body.size()) + " " + sha256Hex(body) + "\n" + body + "\n"; };
        std::string newerSong = toJson(song(0)).dump();
        const auto at = newerSong.find("\"schemaVersion\":");
        QVERIFY(at != std::string::npos);
        newerSong.replace(at, newerSong.find_first_of(",}", at) - at, "\"schemaVersion\":9999");
        const std::vector<std::pair<std::string, bool>> files{  // the bytes, and whether a newer version wrote them
            {"MGJ1 99999 deadbeef\n{\"tracks\":[", false}, {record(newerSong), true}, {record(toJson(song(0)).dump()) + record(newerSong), true}};
        for (const auto& [data, newer] : files) {
            QTemporaryDir d;
            const QString journal = d.filePath("recovery.mgj");
            const QByteArray before = QByteArray::fromStdString(data);
            {
                QFile f(journal);
                QVERIFY(f.open(QIODevice::WriteOnly));
                QCOMPARE(f.write(before), qint64(before.size()));
            }
            MainWindow w(opts(d));
            int offered = 0;
            w.setRecoveryOfferDecider([&] {
                ++offered;
                return JournalOffer::Keep;
            });
            QVERIFY(!w.checkRecovery());
            QCOMPARE(offered, 0);
            const QStringList aside = QDir(d.path()).entryList({"recovery.unreadable-*.mgj"}, QDir::Files);
            QCOMPARE(aside.size(), newer ? 0 : 1);
            const QString kept = newer ? journal : d.filePath(aside.first());
            QVERIFY2(w.statusText().contains(QFileInfo(kept).fileName()), qPrintable(w.statusText()));
            QCOMPARE(bytes(kept), before);
            for (const int pitch : {5, 7}) {
                w.document()->setComposition(song(pitch), "work");
                QVERIFY(w.document()->autosave().ok());
                const QString own = w.document()->journalPath();
                QVERIFY(QFileInfo(own) != QFileInfo(kept) && QFile::exists(own));
                QCOMPARE(bytes(kept), before);
                if (pitch == 5) {
                    QVERIFY(w.document()->save(d.filePath("song.mgproj")).ok());
                } else {
                    w.setCloseDecider([] { return 1; });
                    QVERIFY(w.close());
                }
                QVERIFY(!QFile::exists(own));
                QCOMPARE(bytes(kept), before);
            }
        }
    }

    // MG-4496 (ruling 510, R1): after an unreadable recovery file, a later crash is still offered at the next start.
    void laterCrashOfferedAfterAnUnreadableFile() {
        QTemporaryDir d;
        QFile f(d.filePath("recovery.mgj"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        QVERIFY(f.write("MGJ1 99999 deadbeef\n{\"tracks\":[") > 0);
        f.close();
        {
            MainWindow w(opts(d));
            QVERIFY(!w.checkRecovery());
            w.document()->setComposition(song(5), "new work");
            QVERIFY(w.document()->autosave().ok());
        }  // the window goes away without a clean close, as in a crash
        MainWindow next(opts(d));
        next.setRecoveryOfferDecider([] { return JournalOffer::Restore; });
        QVERIFY(next.checkRecovery());
        QCOMPARE(next.document()->comp().tracks.size(), std::size_t(1));
        QCOMPARE(next.document()->comp().tracks[0].notes[0].pitch, 65);
    }

    void codeDeciderKeepsItsMeaning() {  // FR-009: false from code discards without a second question
        QTemporaryDir d;
        crash(d);
        MainWindow w(opts(d));
        w.setRecoveryDecider([] { return false; });
        QVERIFY(!w.checkRecovery());
        QVERIFY(!QFile::exists(d.filePath("recovery.mgj")));
    }

private:
    // Every non-confirming answer: the journal keeps its bytes, nothing is restored, this window autosaves beside it,
    // and a new window offers the kept journal again.
    void keeps(const QStringList& steps, int dialogs) {
        QTemporaryDir d;
        crash(d);
        const QString journal = d.filePath("recovery.mgj");
        const QByteArray before = bytes(journal);
        QVERIFY(!before.isEmpty());
        {
            MainWindow w(opts(d));
            QVERIFY(w.document()->comp().tracks.empty());
            Answerer a(steps);
            QVERIFY(!w.checkRecovery());
            QCOMPARE(a.answered(), dialogs);
            QCOMPARE(bytes(journal), before);
            QVERIFY(w.document()->comp().tracks.empty());  // nothing restored
            QCOMPARE(w.statusText(), QString("Kept the recovery journal for later; it will be offered again at the next start."));
            QCOMPARE(w.document()->journalPath(), d.filePath("recovery-2.mgj"));
            w.document()->setComposition(song(5), "new work");
            QVERIFY(w.document()->autosave().ok());
            QVERIFY(QFile::exists(d.filePath("recovery-2.mgj")));
            QCOMPARE(bytes(journal), before);  // the kept journal is never written
            w.setCloseDecider([] { return 1; });
            QVERIFY(w.close());  // clean close clears only this window's own journal
            QVERIFY(!QFile::exists(d.filePath("recovery-2.mgj")));
        }
        QCOMPARE(bytes(journal), before);
        MainWindow next(opts(d));
        QVERIFY(next.document()->hasRecovery());  // offered again at the next start
        next.setRecoveryDecider([] { return true; });
        QVERIFY(next.checkRecovery());
        QCOMPARE(next.document()->comp().tracks.size(), std::size_t(1));
        QCOMPARE(next.document()->comp().tracks[0].notes[0].pitch, 60);
    }
};

MG_QTEST_MAIN(test_recovery_journal_kept, TestRecoveryJournalKept)
#include "test_recovery_journal_kept.moc"
