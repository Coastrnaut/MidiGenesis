// MG-4877 (with MG-4459 and MG-5305): two studio windows never write the same recovery file, a start never offers the file of a
// window that runs, an autosave never goes into the file that the question is about, and a restored file that can't be written
// stays while the window goes on in a new one. The real main window, offscreen; scratch folders, nothing sent. What a start offers
// and names, and the size of the file, are MG-4496's (test_recovery_journal_kept, core.recovery_journal*).
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <memory>
#include <vector>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "recovery_prompt.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

Composition song(const char* title, int pitch) {
    Composition c;
    c.title = title;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

QByteArray bytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// A window with an unsaved song that has saved itself once. Destroying it is a stop without a close.
std::unique_ptr<MainWindow> working(const QTemporaryDir& d, const char* title, int pitch) {
    auto w = std::make_unique<MainWindow>(opts(d));
    w->document()->setComposition(song(title, pitch), "work");
    if (!w->runAutosave().ok()) return nullptr;
    return w;
}

// Opens another song and answers each question about the unsaved one with `button`; gives the number of questions.
int openOther(MainWindow& w, const QString& path, QMessageBox::StandardButton button) {
    int asked = 0;
    QPointer<QMessageBox> last;
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, [&] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box || box == last || box->objectName() != "importUnsavedBox") return;
        last = box;
        ++asked;
        box->button(button)->click();
    });
    poll.start(5);
    (void)w.openProject(path);
    return asked;
}

QString titleOf(MainWindow& w) { return QString::fromStdString(w.document()->comp().title); }
}  // namespace

class TestMg4877WindowJournals : public QObject {
    Q_OBJECT

private slots:
    // Not a test by itself: the other program of twoProgramsKilled.
    void childWindow() {
        const QStringList what = qEnvironmentVariable("MG4877_WINDOW").split('|');
        if (what.size() != 3) return;
        MainWindow::Options o;
        o.settingsFile = what[0] + "/settings-" + what[1] + ".ini";
        o.journalPath = what[0] + "/recovery.mgj";
        o.libraryPath = what[0] + "/library-" + what[1] + ".sqlite";
        o.autosaveMs = 0;
        o.audioDevice = false;
        MainWindow w(o);
        w.document()->setComposition(song(what[1].toUtf8().constData(), what[2].toInt()), "work");
        QVERIFY(w.runAutosave().ok());
        QFile done(what[0] + "/wrote-" + what[1]);
        QVERIFY(done.open(QIODevice::WriteOnly));
        done.close();
        QTest::qWait(120000);  // killed long before
    }

    // MG-4459: two songs in two running studios, both killed. Two starts bring both songs back.
    void twoProgramsKilled() {
        QTemporaryDir d;
        {
            std::vector<std::unique_ptr<QProcess>> programs;
            const QList<QPair<QString, int>> songs{{"A", 60}, {"B", 72}};
            for (const auto& [title, pitch] : songs) {
                programs.push_back(std::make_unique<QProcess>());
                QProcess& p = *programs.back();
                QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
                env.insert("QT_QPA_PLATFORM", "offscreen");
                env.insert("MG4877_WINDOW", QStringLiteral("%1|%2|%3").arg(d.path(), title).arg(pitch));
                p.setProcessEnvironment(env);
                p.setProcessChannelMode(QProcess::MergedChannels);
                p.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4877_window_journals"), QStringLiteral("childWindow")});
            }
            for (const auto& entry : songs) QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(d.filePath("wrote-" + entry.first)), 60000);
            for (auto& p : programs) QCOMPARE(p->state(), QProcess::Running);  // both ran at the same time
            for (auto& p : programs) {
                p->kill();
                QVERIFY(p->waitForFinished(30000));
            }
        }
        MainWindow first(opts(d));
        first.setRecoveryDecider([] { return true; });
        QVERIFY(first.checkRecovery());
        MainWindow second(opts(d));  // the first one still runs with its song
        second.setRecoveryDecider([] { return true; });
        QVERIFY(second.checkRecovery());
        QStringList back{titleOf(first), titleOf(second)};
        back.sort();
        QCOMPARE(back, (QStringList{"A", "B"}));
    }

    // FR-001, FR-002, FR-003, FR-006 and MG-5305.
    void eachWindowWritesItsOwn() {
        QTemporaryDir d;
        const QString first = d.filePath("recovery.mgj"), second = d.filePath("recovery-2.mgj");
        auto a = working(d, "A", 60);
        QVERIFY(a);
        const QByteArray ofA = bytes(first);
        QVERIFY(!ofA.isEmpty());
        auto b = working(d, "B", 72);
        QVERIFY(b);
        QCOMPARE(QFileInfo(b->document()->journalPath()).fileName(), QString("recovery-2.mgj"));
        QCOMPARE(bytes(first), ofA);
        {
            MainWindow c(opts(d));  // is offered neither file of the two that run, and can't delete them
            int offered = 0;
            c.setRecoveryOfferDecider([&] {
                ++offered;
                return JournalOffer::Discard;
            });
            QVERIFY(!c.checkRecovery());
            QCOMPARE(offered, 0);
            QVERIFY2(!c.statusText().contains("recovery"), qPrintable(c.statusText()));
        }
        QCOMPARE(bytes(first), ofA);
        // B stops without a close; A closes normally: only A's file goes.
        const QByteArray ofB = bytes(second);
        QVERIFY(!ofB.isEmpty());
        b.reset();
        a->setCloseDecider([] { return 1; });
        QVERIFY(a->close());
        a.reset();
        QVERIFY(!QFile::exists(first));
        QCOMPARE(bytes(second), ofB);
        MainWindow next(opts(d));
        next.setRecoveryDecider([] { return true; });
        QVERIFY(next.checkRecovery());
        QCOMPARE(titleOf(next), QString("B"));
    }

    // A window with a song folder doesn't use the recovery file, so it doesn't keep the next window from offering it.
    void aWindowWithASongFolderHoldsNoFile() {
        QTemporaryDir d;
        QVERIFY(working(d, "Waits", 60));
        const QByteArray waits = bytes(d.filePath("recovery.mgj"));
        MainWindow folder(opts(d));
        QVERIFY(folder.document()->attachWorkspace(d.filePath("song"), "Folder").ok());
        MainWindow next(opts(d));
        next.setRecoveryDecider([] { return true; });
        QVERIFY(next.checkRecovery());
        QCOMPARE(titleOf(next), QString("Waits"));
        folder.setCloseDecider([] { return 1; });
        QVERIFY(folder.close());
        QCOMPARE(bytes(d.filePath("recovery.mgj")), waits);
    }

    // FR-004: an autosave while the question is open doesn't go into the file that it is about. "No" then leaves it unchanged, and
    // the next autosave writes beside it.
    void autosaveWhileTheQuestionIsOpen() {
        QTemporaryDir d;
        const QString first = d.filePath("recovery.mgj");
        QVERIFY(working(d, "Asked", 60));
        const QByteArray asked = bytes(first);
        MainWindow w(opts(d));
        w.setRecoveryOfferDecider([&] {
            w.document()->setComposition(song("New", 72), "work");
            (void)w.runAutosave();
            return JournalOffer::Keep;
        });
        QVERIFY(!w.checkRecovery());
        QCOMPARE(bytes(first), asked);
        QVERIFY(w.runAutosave().ok());
        QCOMPARE(bytes(first), asked);
        QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery-2.mgj"));
        QVERIFY(!bytes(d.filePath("recovery-2.mgj")).isEmpty());
    }

    // FR-007: the restored file can't be written. The window goes on in a new one, and the old one stays until the song is saved.
    void aRestoredFileThatIsReadOnly() {
        for (const bool saved : {true, false}) {
            QTemporaryDir d;
            const QString first = d.filePath("recovery.mgj"), second = d.filePath("recovery-2.mgj");
            QVERIFY(working(d, "Old", 60));
            const QByteArray old = bytes(first);
            const auto writable = QFile::permissions(first);
            QVERIFY(QFile::setPermissions(first, QFileDevice::ReadOwner | QFileDevice::ReadUser));
            {
                MainWindow w(opts(d));
                w.setRecoveryDecider([] { return true; });
                QVERIFY(w.checkRecovery());
                w.document()->setComposition(song("New", 72), "work");
                QVERIFY2(w.runAutosave().ok(), qPrintable(w.statusText()));
                QCOMPARE(QFileInfo(w.document()->journalPath()).fileName(), QString("recovery-2.mgj"));
                QCOMPARE(bytes(first), old);
                QVERIFY(!bytes(second).isEmpty());
                {
                    MainWindow other(opts(d));  // both files still belong to the window that runs
                    int offered = 0;
                    other.setRecoveryOfferDecider([&] {
                        ++offered;
                        return JournalOffer::Keep;
                    });
                    QVERIFY(!other.checkRecovery());
                    QCOMPARE(offered, 0);
                }
                if (saved) {
                    QVERIFY(w.document()->save(d.filePath("song.mgproj")).ok());
                    QVERIFY(!QFile::exists(second) && !QFile::exists(first));
                }
            }
            if (saved) continue;
            QFile::setPermissions(first, writable);
            MainWindow next(opts(d));  // stopped without a close: the newer state is offered, the older one is kept
            next.setRecoveryDecider([] { return true; });
            QVERIFY(next.checkRecovery());
            QCOMPARE(titleOf(next), QString("New"));
            QCOMPARE(bytes(first), old);
        }
    }

    // FR-006, FR-008: "Discard" when another song is opened deletes this window's own file and the one its song was restored from,
    // and nothing of another window that runs. Before the answer, and after "Cancel", every file is as it was.
    void dontSaveWhenAnotherSongIsOpened() {
        for (const bool restored : {false, true}) {
            QTemporaryDir d;
            const QString first = d.filePath("recovery.mgj"), other = d.filePath("other.mgproj");
            QVERIFY(saveProject(other.toStdString(), song("Other", 48)).ok());
            std::unique_ptr<MainWindow> a;
            if (restored) {  // the restored file can't be written, so the window has two files
                QVERIFY(working(d, "Old", 60));
                QVERIFY(QFile::setPermissions(first, QFileDevice::ReadOwner | QFileDevice::ReadUser));
                a = std::make_unique<MainWindow>(opts(d));
                a->setRecoveryDecider([] { return true; });
                QVERIFY(a->checkRecovery());
                a->document()->setComposition(song("Mine", 62), "work");
                QVERIFY2(a->runAutosave().ok(), qPrintable(a->statusText()));
            } else {
                a = working(d, "Mine", 62);
                QVERIFY(a);
            }
            const QString own = a->document()->journalPath();
            QCOMPARE(QFileInfo(own).fileName(), QString(restored ? "recovery-2.mgj" : "recovery.mgj"));
            auto b = working(d, "B", 72);  // runs beside it
            QVERIFY(b);
            const QString second = b->document()->journalPath();
            QVERIFY(second != own && second != first);
            const QByteArray ofA = bytes(own), ofB = bytes(second), ofFirst = bytes(first);
            QVERIFY(!ofA.isEmpty() && !ofB.isEmpty() && !ofFirst.isEmpty());

            QCOMPARE(openOther(*a, other, QMessageBox::Cancel), 1);
            QCOMPARE(titleOf(*a), QString("Mine"));
            QCOMPARE(bytes(own), ofA);
            QCOMPARE(bytes(first), ofFirst);
            QCOMPARE(bytes(second), ofB);

            QCOMPARE(openOther(*a, other, QMessageBox::Discard), 1);
            QCOMPARE(titleOf(*a), QString("Other"));
            QVERIFY(!QFile::exists(own));
            QVERIFY(!QFile::exists(first));  // the restored one; without a restore it is the window's own
            QCOMPARE(bytes(second), ofB);

            a.reset();
            b.reset();  // both stop without a close: only B's song is offered
            MainWindow next(opts(d));
            next.setRecoveryDecider([] { return true; });
            QVERIFY(next.checkRecovery());
            QCOMPARE(titleOf(next), QString("B"));
            QVERIFY2(!next.statusText().contains("Other recovery files"), qPrintable(next.statusText()));
        }
    }
};

MG_QTEST_MAIN(test_mg4877_window_journals, TestMg4877WindowJournals)
#include "test_mg4877_window_journals.moc"
