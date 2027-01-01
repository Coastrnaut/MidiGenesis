// MG-1835, User Story 3: the tooltip and the screen-reader description of the save label say when the song was last saved.
// Through the real window, offscreen, with songs in a temporary folder; nothing is sent. The clock of the automatic save is
// the test's, in the year 2030, so two saves in one minute of the test have two times that can be told apart.
#include "mg_test_main.h"
#include <QAction>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "album_loop_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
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
bool changeNote(MainWindow& w, int by) {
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
// Written by hand for the German locale, which init() sets: day, month and year with two digits each, then hours and minutes.
// Qt's documentation (QLocale::dateTimeFormat) gives an example for en_US only; this form was read from Qt 6.11.1's own data
// ("dd.MM.yy HH:mm", its qml program, 2026-12-31). en_US would need a narrow no-break space before AM.
QString lastSaved(const char* time) { return QStringLiteral("Last saved at 02.01.30 %1.").arg(QLatin1String(time)); }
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
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        StudioDocument::setWallClockForTest([this] { return now_; });
    }
    void cleanup() {
        StudioDocument::setWallClockForTest({});
        QLocale::setDefault(QLocale::c());
    }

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
        QVERIFY(changeNote(w, 1));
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
        QVERIFY(changeNote(w, 1));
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
    void undoIsASave() {
        QTemporaryDir d;
        {
            MainWindow w(options(d));
            now_ = at(9, 5);
            QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
            QVERIFY(changeNote(w, 1));
            QVERIFY(w.close());
        }
        MainWindow w(options(d));
        QCOMPARE(shows(w, kNothing), QString());
        QVERIFY(w.document()->canUndo());
        const auto text = [](const QDateTime& t) {
            return QStringLiteral("Last saved at %1.").arg(t.toString(QStringLiteral("dd.MM.yy HH:mm")));
        };
        const QString before = text(QDateTime::currentDateTime());
        w.document()->undo();
        const QString after = text(QDateTime::currentDateTime());
        const QString wrong = shows(w, before);
        QVERIFY2(wrong.isEmpty() || shows(w, after).isEmpty(), qPrintable(wrong));
    }

    // Ruling 584: the time belongs to the branch in front.
    void eachBranchHasItsOwnTime() {
        QTemporaryDir d;
        MainWindow w(options(d));
        now_ = at(9, 5);
        QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
        QCOMPARE(w.document()->storePendingEdits(), QString());
        QCOMPARE(shows(w, lastSaved("09:05")), QString());
        QVERIFY(w.document()->workspaceService()->createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());

        // Nothing was stored on "alt" here, but something was in the song: neither sentence would be true.
        now_ = at(10, 20);
        QVERIFY(w.document()->switchBranch("alt"));
        QVERIFY2(w.saveBadgeLabel()->accessibleDescription().isEmpty(), qPrintable(w.saveBadgeLabel()->accessibleDescription()));
        QCOMPARE(w.saveBadgeLabel()->toolTip(), w.saveBadgeLabel()->text());

        QVERIFY(changeNote(w, 1));
        QCOMPARE(w.document()->storePendingEdits(), QString());
        QCOMPARE(shows(w, lastSaved("10:20")), QString());
        now_ = at(11, 40);
        QVERIFY(w.document()->switchBranch("main"));
        QCOMPARE(shows(w, lastSaved("09:05")), QString());
        QVERIFY(w.document()->switchBranch("alt"));
        QCOMPARE(shows(w, lastSaved("10:20")), QString());
    }

    // A second program stores a version while an edit of the person waits, and the edit is refused: the version is no save of
    // the person, and the window goes on saying what became of the edit. The test's clock is in the past here, because the
    // other version has the real time.
    void anotherProgramsVersionIsNoSave_data() {
        QTest::addColumn<bool>("savedBefore");
        QTest::newRow("after a save of this window") << true;
        QTest::newRow("nothing saved here yet") << false;
    }
    void anotherProgramsVersionIsNoSave() {
        QFETCH(bool, savedBefore);
        QTemporaryDir d;
        const auto o = options(d);
        {
            MainWindow w(o);
            QVERIFY(w.document()->apply("seed", [](Composition& c) { c = song(); return okStatus(); }));
            QVERIFY(w.close());
        }
        MainWindow w(o);
        w.show();
        now_ = QDateTime(QDate(2020, 1, 2), QTime(9, 5)).toMSecsSinceEpoch();
        if (savedBefore) {
            QVERIFY(changeNote(w, 1));
            QCOMPARE(w.document()->storePendingEdits(), QString());
        }
        const QString expected = savedBefore ? QStringLiteral("Last saved at 02.01.20 09:05.") : kNothing;
        QCOMPARE(shows(w, expected), QString());

        now_ = QDateTime(QDate(2020, 1, 2), QTime(10, 20)).toMSecsSinceEpoch();
        QVERIFY(changeNote(w, 1));
        QVERIFY(w.document()->hasPendingEdits());
        auto store = ws::SqliteWorkspaceStore::open(QDir(o.workspaceDir).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
        QVERIFY(store.ok());
        auto service = ws::WorkspaceService::open(*store.value());
        QVERIFY(service.ok());
        auto theirs = ws::DocumentBridge::attach(service.value());
        QVERIFY(theirs.ok());
        Composition c = theirs->score();
        c.title = "Theirs";
        QVERIFY(theirs->edit(c, "other program").ok());

        QTRY_COMPARE_WITH_TIMEOUT(w.document()->comp().title, std::string("Theirs"), 10000);  // the edit was refused
        QVERIFY(!w.document()->hasPendingEdits());
        QCOMPARE(shows(w, expected), QString());
        QVERIFY2(w.statusBar()->currentMessage().contains("Taken back: edit. Reason: the song was changed elsewhere."),
                 qPrintable(w.statusBar()->currentMessage()));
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
            QVERIFY(changeNote(w, 1));
            QVERIFY(w.close());
        }
        MainWindow w(options(d));
        QVERIFY(w.document()->switchBranch("alt"));
        QCOMPARE(shows(w, kNothing), QString());
    }

    // The album loop of the Roles views stores its versions on a thread of its own. They are versions of this window all the same:
    // the window stops saying that nothing was saved, and each of the run's branches has the time of its newest version.
    void theAlbumLoopSaves() {
        QTemporaryDir d;
        const QString brief = d.filePath("album.json");
        {
            const std::string one = "MGL 1\\nCOMPOSITION \\\"One\\\"\\nKEY G_MAJOR\\nTEMPO 120\\nMETER 4/4\\nSECTION A 4 BARS { TYPE VERSE }\\n"
                                    "SECTION B 4 BARS { TYPE CHORUS }\\nHARMONY main { G | Em | C | D }\\n"
                                    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\\n"
                                    "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }\\n";
            // Ordinary strings: moc miscounts the braces of raw strings here and then finds no test class.
            const std::string text =
                "{\"schema\": \"mg.auto.album_brief/1\", \"album\": {\"schema\": \"mg.album/1\", \"title\": \"Two\", \"concept\": \"made up\",\n"
                "                \"bible\": {\"motifs\": [], \"harmonic_signature\": \"\", \"palette\": [], \"tempo_band\": {\"min\": 60, \"max\": 180}, \"keys\": [\"G major\"]},\n"
                "                \"arc_template\": \"classic-v1\", \"margin\": 0.05, \"tracks\": [\n"
                "                {\"id\": \"t1\", \"title\": \"First\", \"key\": \"G major\", \"tempo\": 120, \"energy\": 0.5},\n"
                "                {\"id\": \"t2\", \"title\": \"Second\", \"key\": \"G major\", \"tempo\": 120, \"energy\": 0.5}]}, \"plans\": {\"t1\": \"" +
                one + "\", \"t2\": \"" + one + "\"}}";
            QFile f(brief);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(QByteArray::fromStdString(text)) == qint64(text.size()));
        }
        auto o = options(d);
        o.shell = QStringLiteral("studio2");
        MainWindow w(o);
        w.show();
        QCOMPARE(shows(w, kNothing), QString());
        auto* panel = w.findChild<AlbumLoopPanel*>();
        QVERIFY(panel);
        panel->setBriefPath(brief);
        QSignalSpy done(panel, &AlbumLoopPanel::finished);
        QVERIFY2(panel->start(), qPrintable(panel->statusText()));
        QVERIFY(done.wait(240000) || done.count() == 1);
        QVERIFY2(done.at(0).at(0).toBool(), qPrintable(panel->statusText()));
        // Nothing was stored on main, but something was in the song.
        QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
        QVERIFY2(!w.saveBadgeLabel()->toolTip().contains(kNothing), qPrintable(w.saveBadgeLabel()->toolTip()));
        QVERIFY(!w.saveBadgeLabel()->toolTip().contains("Last saved"));
        auto* service = w.document()->workspaceService();
        auto branches = service->branches();
        QVERIFY(branches.ok());
        int checked = 0;
        for (const auto& b : branches.value()) {
            const auto newest = service->snapshot(b.id.str());
            QVERIFY(newest.ok());
            if (b.name == "main" || b.archived || newest->revision.branch != b.id) continue;
            QVERIFY(w.document()->switchBranch(QString::fromStdString(b.name)));
            const QDateTime stored = QDateTime::fromMSecsSinceEpoch(newest->revision.createdAt.ms);
            QCOMPARE(shows(w, QStringLiteral("Last saved at %1.").arg(stored.toString(QStringLiteral("dd.MM.yy HH:mm")))), QString());
            ++checked;
        }
        QVERIFY(checked > 0);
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
