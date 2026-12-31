// MG-550 open progress and safe cancellation on real SQLite workspaces: phases arrive in order with non-decreasing
// fractions ending in Done (clean open and an open after an unclean session, which adds Recovery); cancelling at Lock,
// Database, Head, RecoveryScan or at the start of Recovery returns doc.open.cancelled, leaves the database file bytes unchanged, releases the
// project lock (a following open is writable) and leaves the document unattached; a cancel request at SessionStart is
// ignored; a failed open reports no Done.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QMap>
#include <QProgressDialog>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/open_progress.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed(int offset = 0) {
    Composition c;
    c.title = "Open";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + (i + offset) % 12;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}
// A workspace with one stored version, closed cleanly (or not).
void prepare(const QString& ws, bool clean) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(ws).ok());
    doc.setComposition(seed(1), "work");
    if (clean) QVERIFY(doc.shutdown().ok());
}
// What the open's progress dialog last showed for each text while the open handled events.
struct ProgressWatch : QObject {
    struct Shown {
        int value = -1;
        bool cancel = false;
    };
    QWidget* window;
    QMap<QString, Shown> seen;
    explicit ProgressWatch(QWidget* w) : window(w) {}
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::Destroy) return false;  // a part of the dialog goes: its list of children has an empty place now
        if (auto* d = window->findChild<QProgressDialog*>(); d && d->isVisible()) {
            const auto* cancel = d->findChild<QPushButton*>();
            seen[d->labelText()] = Shown{d->value(), cancel && cancel->isVisible()};
        }
        return QObject::eventFilter(watched, event);
    }
};
}  // namespace

class TestOpenProgress : public QObject {
    Q_OBJECT
private slots:
    void phasesInOrder() {
        for (bool clean : {true, false}) {
            QTemporaryDir dir;
            const QString ws = dir.filePath("song.mgworkspace");
            prepare(ws, clean);
            std::vector<ws::OpenPhase> seen;
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(ws, QStringLiteral("Untitled"), [&](ws::OpenPhase p) {
                seen.push_back(p);
                return true;
            }).ok());
            QVERIFY(!seen.empty() && seen.back() == ws::OpenPhase::Done);
            for (std::size_t i = 1; i < seen.size(); ++i) {
                QVERIFY(static_cast<int>(seen[i]) > static_cast<int>(seen[i - 1]));
                QVERIFY(ws::openPhaseFraction(seen[i]) >= ws::openPhaseFraction(seen[i - 1]));
            }
            const bool recovered = std::find(seen.begin(), seen.end(), ws::OpenPhase::Recovery) != seen.end();
            QCOMPARE(recovered, !clean);  // Recovery only after an unclean session
            QCOMPARE(seen.size(), std::size_t(clean ? 7 : 8));
            QVERIFY(doc.shutdown().ok());
        }
    }

    void cancelBeforeWritesChangesNothing() {
        for (ws::OpenPhase at : {ws::OpenPhase::Lock, ws::OpenPhase::Database, ws::OpenPhase::Head, ws::OpenPhase::RecoveryScan,
                                 ws::OpenPhase::Recovery}) {
            QTemporaryDir dir;
            const QString ws = dir.filePath("song.mgworkspace");
            prepare(ws, false);  // unclean: an uncancelled open would write recovery marks and a session start
            const QString db = ws + "/" + ws::kDatabaseFileName;
            const QByteArray before = fileHash(db);
            QVERIFY(!before.isEmpty());
            {
                StudioDocument doc;
                const Status st = doc.attachWorkspace(ws, QStringLiteral("Untitled"), [at](ws::OpenPhase p) { return p != at; });
                QVERIFY(!st.ok());
                QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.open.cancelled"));
                QVERIFY(!doc.attached());
            }
            QCOMPARE(fileHash(db), before);  // nothing written
            StudioDocument again;            // the lock was released: writable open
            QVERIFY(again.attachWorkspace(ws).ok());
            QVERIFY(!again.workspaceReadOnly());
            QVERIFY(again.shutdown().ok());
        }
    }

    void cancelAfterWritesBeganIsIgnored() {
        QTemporaryDir dir;
        const QString ws = dir.filePath("song.mgworkspace");
        prepare(ws, true);
        StudioDocument doc;
        bool askedLate = false;
        QVERIFY(doc.attachWorkspace(ws, QStringLiteral("Untitled"), [&](ws::OpenPhase p) {
            if (p == ws::OpenPhase::SessionStart) {
                askedLate = true;
                return false;  // too late: ignored
            }
            return true;
        }).ok());
        QVERIFY(askedLate && doc.attached());
        QVERIFY(doc.shutdown().ok());
    }

    void failureHasNoDone() {
        QTemporaryDir dir;
        const QString ws = dir.filePath("song.mgworkspace");
        QVERIFY(QDir().mkpath(ws));
        QFile bad(ws + "/" + ws::kDatabaseFileName);
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("this is not a database");
        bad.close();
        std::vector<ws::OpenPhase> seen;
        StudioDocument doc;
        QVERIFY(!doc.attachWorkspace(ws, QStringLiteral("Untitled"), [&](ws::OpenPhase p) {
            seen.push_back(p);
            return true;
        }).ok());
        QVERIFY(std::find(seen.begin(), seen.end(), ws::OpenPhase::Done) == seen.end());
        QVERIFY(!doc.attached());
    }

    // MG-550 FR-003: the window's progress dialog. The open is held for more than 500 ms where the last session is judged: from
    // then on the dialog names each phase and its share, with Cancel only while nothing was written. A quick open shows none.
    void windowShowsTheProgressOfASlowOpen() {
        for (const bool slow : {true, false}) {
            QTemporaryDir dir;
            const QString song = dir.filePath("song.mgworkspace");
            prepare(song, false);
            MainWindow::Options o;
            o.settingsFile = dir.filePath("settings.ini");
            o.journalPath = dir.filePath("recovery.mgj");
            o.libraryPath = dir.filePath("library.sqlite");
            o.autosaveMs = 0;
            o.audioDevice = false;
            MainWindow w(o);
            w.show();
            w.document()->setRecoveryDecider([slow](const ws::RecoveryScan&) {
                if (slow) QTest::qSleep(700);
                return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}};
            });
            ProgressWatch watch(&w);
            qApp->installEventFilter(&watch);
            QElapsedTimer clock;
            clock.start();
            const Status st = w.openSongWorkspace(song, QStringLiteral("Slow song"));
            const qint64 took = clock.elapsed();
            qApp->removeEventFilter(&watch);
            QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
            QVERIFY(!w.findChild<QProgressDialog*>());  // gone once the song is open
            if (!slow) {
                if (took < 500) QVERIFY(watch.seen.isEmpty());  // a loaded machine may be slower than the limit
                continue;
            }
            for (const auto phase : {ws::OpenPhase::Recovery, ws::OpenPhase::SessionStart, ws::OpenPhase::Services}) {
                const QString text = QString::fromStdString(ws::openPhaseText(phase));
                QVERIFY2(watch.seen.contains(text), qPrintable(text));
                QCOMPARE(watch.seen[text].value, int(ws::openPhaseFraction(phase) * 100.0));
                QCOMPARE(watch.seen[text].cancel, ws::openPhaseCancellable(phase));
            }
        }
    }
};

MG_QTEST_MAIN(test_open_progress, TestOpenProgress)
#include "test_open_progress.moc"
