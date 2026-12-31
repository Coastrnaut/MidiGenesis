// MG-1835, User Story 3: the tooltip and the screen-reader description of the save label say when the song was last saved.
// Through the real window, offscreen, with songs in a temporary folder; nothing is sent. The clock of the automatic save is
// the test's, in the year 2030, so two saves in one minute of the test have two times that can be told apart.
#include "mg_test_main.h"
#include <QAction>
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QString kNothing = QStringLiteral("Nothing has been saved since this song was opened.");

Composition song() {
    Composition c;
    c.title = "Time shown";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 64; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i % 5;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
bool edit(MainWindow& w, int by) {
    return w.document()->apply("edit", [by](Composition& c) {
        c.tracks.front().notes[0].pitch += by;
        return okStatus();
    });
}
MainWindow::Options options(const QTemporaryDir& d, bool songFolder = true) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    if (songFolder) o.workspaceDir = d.filePath("time.mgworkspace");
    return o;
}
// A moment of 2 January 2030, in the time of this computer.
qint64 at(int hour, int minute) { return QDateTime(QDate(2030, 1, 2), QTime(hour, minute)).toMSecsSinceEpoch(); }
QString lastSaved(const char* time) { return QStringLiteral("Last saved at 02 Jan 2030 %1.").arg(QLatin1String(time)); }
}  // namespace

class TestMg1835TimeShown : public QObject {
    Q_OBJECT
    qint64 now_ = 0;
    // Empty when both places say `sentence` and the label itself doesn't; otherwise what they say.
    static QString shows(MainWindow& w, const QString& sentence) {
        const QLabel* l = w.saveBadgeLabel();
        if (l->toolTip().contains(sentence) && l->accessibleDescription().contains(sentence) && !l->text().contains("aved at") &&
            l->toolTip().startsWith(l->text()) && l->accessibleName() == QStringLiteral("Save status: ") + l->text())
            return {};
        return QStringLiteral("label '%1', tooltip '%2', description '%3'").arg(l->text(), l->toolTip(), l->accessibleDescription());
    }
private slots:
    void init() {
        QLocale::setDefault(QLocale::c());  // "02 Jan 2030 09:05"
        StudioDocument::setWallClockForTest([this] { return now_; });
    }
    void cleanup() { StudioDocument::setWallClockForTest({}); }

    void nothingSavedYet() {
        QTemporaryDir d;
        now_ = at(9, 5);
        {
            MainWindow w(options(d));
            QVERIFY(w.document()->attached());
            QCOMPARE(shows(w, kNothing), QString());
            QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
            QCOMPARE(shows(w, kNothing), QString());  // the edit waits; it isn't saved yet
            QVERIFY(w.close());                       // stores it
        }
        MainWindow again(options(d));  // the song has a saved version, but it is of the time before this opening
        QCOMPARE(again.document()->comp().tracks.size(), std::size_t(1));
        QCOMPARE(shows(again, kNothing), QString());
    }

    void savedByItselfWhileTheSongPlays() {
        QTemporaryDir d;
        MainWindow w(options(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        now_ = at(9, 5);
        QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(w.transport()->isPlaying());
        QTRY_VERIFY_WITH_TIMEOUT(w.saveBadgeLabel()->text().startsWith("Saved (version "), 10000);
        QCOMPARE(shows(w, lastSaved("09:05")), QString());
        QVERIFY(!w.saveBadgeLabel()->toolTip().contains(kNothing));
        QVERIFY(w.transport()->isPlaying());
        // A later edit that waits still has the time of the last save.
        now_ = at(10, 20);
        QVERIFY(edit(w, 1));
        QVERIFY(w.document()->hasPendingEdits());
        QCOMPARE(shows(w, lastSaved("09:05")), QString());
        QTRY_VERIFY_WITH_TIMEOUT(!w.document()->hasPendingEdits(), 10000);
        QCOMPARE(shows(w, lastSaved("10:20")), QString());
    }

    void failedSaveKeepsTheTimeOfTheGoodOne() {
        QTemporaryDir d;
        MainWindow w(options(d));
        now_ = at(9, 5);
        QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
        QCOMPARE(w.document()->storePendingEdits(), QString());
        QCOMPARE(shows(w, lastSaved("09:05")), QString());

        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
        QVERIFY(sql);
        sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
            return std::nullopt;
        });
        now_ = at(11, 40);
        QVERIFY(edit(w, 1));
        QVERIFY(!w.document()->storePendingEdits().isEmpty());
        QCOMPARE(w.document()->saveBadge().state, ws::BadgeState::Failed);
        QCOMPARE(shows(w, lastSaved("09:05")), QString());
        QVERIFY(!w.saveBadgeLabel()->toolTip().contains("11:40"));
        QVERIFY(w.saveBadgeLabel()->toolTip().contains("Edit > Retry save"));  // the way out stays named

        sql->setStatementHookForTest({});
        now_ = at(11, 42);
        w.retrySaveAction()->trigger();
        QVERIFY(!w.document()->hasPendingEdits());
        QCOMPARE(shows(w, lastSaved("11:42")), QString());
    }

    // The first save of a session fails: nothing may be called saved.
    void failedFirstSaveIsNoSave() {
        QTemporaryDir d;
        MainWindow w(options(d));
        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
        QVERIFY(sql);
        sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
            return std::nullopt;
        });
        now_ = at(9, 5);
        QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
        QVERIFY(!w.document()->storePendingEdits().isEmpty());
        QCOMPARE(shows(w, kNothing), QString());
        QVERIFY(!w.saveBadgeLabel()->toolTip().contains("Last saved"));
        sql->setStatementHookForTest({});
    }

    // Undo stores a version past the automatic save. Its time is the stored version's own, so the real clock is read here.
    void undoIsASaveAndASwitchOfBranchIsNone() {
        QTemporaryDir d;
        {
            MainWindow w(options(d));
            now_ = at(9, 5);
            QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
            QVERIFY(edit(w, 1));
            QVERIFY(w.close());
        }
        MainWindow w(options(d));
        QCOMPARE(shows(w, kNothing), QString());
        QVERIFY(w.document()->canUndo());
        const auto text = [](const QDateTime& t) {
            return QStringLiteral("Last saved at %1.").arg(t.toString(QStringLiteral("dd MMM yyyy hh:mm")));
        };
        const QString before = text(QDateTime::currentDateTime());
        w.document()->undo();
        const QString after = text(QDateTime::currentDateTime());
        const QString wrong = shows(w, before);
        QVERIFY2(wrong.isEmpty() || shows(w, after).isEmpty(), qPrintable(wrong));
        const QString shown = w.saveBadgeLabel()->toolTip().section("Last saved at", 1);
        QVERIFY(w.document()->workspaceService()->createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        QVERIFY(w.document()->switchBranch("alt"));
        QCOMPARE(w.saveBadgeLabel()->toolTip().section("Last saved at", 1), shown);
    }

    // Another branch's older version is no save of this session.
    void aSwitchAloneIsNoSave() {
        QTemporaryDir d;
        {
            MainWindow w(options(d));
            now_ = at(9, 5);
            QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
            QCOMPARE(w.document()->storePendingEdits(), QString());
            QVERIFY(w.document()->workspaceService()->createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
            QVERIFY(edit(w, 1));
            QVERIFY(w.close());
        }
        MainWindow w(options(d));
        QVERIFY(w.document()->switchBranch("alt"));
        QCOMPARE(shows(w, kNothing), QString());
    }

    void aClassicSongHasNeitherSentence() {
        QTemporaryDir d;
        MainWindow w(options(d, false));
        QVERIFY(!w.document()->attached());
        w.document()->setComposition(song(), "seed");
        const QLabel* l = w.saveBadgeLabel();
        QCOMPARE(l->toolTip(), l->text());
        QVERIFY(l->accessibleDescription().isEmpty());
    }
};

MG_QTEST_MAIN(test_mg1835_time_shown, TestMg1835TimeShown)
#include "test_mg1835_time_shown.moc"
