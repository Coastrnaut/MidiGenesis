// MG-3940: the resume choice (offscreen). One thumbnail per resumable task from the saved session, in task order, sized
// for the available screen, a legend of exactly the marks drawn; no items: no choice; Not now changes nothing; Resume
// runs the existing path only (an uncertain task stays uncertain, nothing starts again). Automated offscreen checks only.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <map>

#include "../core_standalone/session_mode_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "resume_choice.h"
#include "session_controls_bar.h"

using namespace mg;
using namespace mg::ws;
using namespace mg::gui;
using orch::TaskState;

namespace {

orch::SessionTaskView task(const std::string& key, const std::string& role, TaskState s, int runs = 0) {
    orch::SessionTaskView t;
    t.key = key;
    t.record.role = role;
    t.state = s;
    for (int i = 0; i < runs; ++i) {
        orch::TaskTransition h;
        h.from = TaskState::Ready;
        h.to = TaskState::Running;
        t.history.push_back(h);
    }
    return t;
}

struct Project {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    std::optional<RequestJournal> journal;
    std::optional<orch::SessionControls> controls;
    bool open(const QString& path, bool create) {
        auto s = SqliteWorkspaceStore::open(path.toStdString());
        if (!s.ok()) return false;
        store = std::move(s).take();
        auto w = create ? WorkspaceService::create(*store, "resume") : WorkspaceService::open(*store);
        if (!w.ok()) return false;
        song.emplace(std::move(w).take());
        sessions.emplace(*store);
        journal.emplace(*store);
        controls.emplace(*song, *sessions, *journal);
        return true;
    }
};

std::map<std::string, std::pair<TaskState, int>> snapshot(orch::SessionService& sessions, const SessionId& sid) {
    std::map<std::string, std::pair<TaskState, int>> out;
    for (const auto& t : sessions.load(sid).value().tasks) {
        int runs = 0;
        for (const auto& h : t.history) runs += h.to == TaskState::Running ? 1 : 0;
        out[t.key] = {t.state, runs};
    }
    return out;
}

// Which pixels of the thumbnail's mark are drawn, whatever their colour (the mark's corner only, not its text).
std::vector<bool> markInk(TaskState s) {
    const QImage img = drawThumbnail(ResumeItem{"form@song", "form", s, 1}, QSize(160, 90));
    std::vector<bool> ink;
    for (int y = 2; y < 30; ++y)
        for (int x = 2; x < 30; ++x) ink.push_back(img.pixelColor(x, y).lightness() < 200);
    return ink;
}

}  // namespace

class TestResumeChoice : public QObject {
    Q_OBJECT
private slots:
    // US1: two resumable tasks and one finished: two thumbnails in task order, named with their state.
    void thumbnailsFollowTheSavedTasks() {
        orch::SessionView v;
        v.tasks = {task("form@song", "form", TaskState::Interrupted, 1), task("harmony@song", "harmony", TaskState::Succeeded, 1),
                   task("melody@song", "melody", TaskState::Queued)};
        const auto items = resumableItems(v);
        QCOMPARE(static_cast<int>(items.size()), 2);
        QCOMPARE(items[0].runsStarted, 1);
        ResumeChoiceDialog d(items, QSize(1366, 768));
        QCOMPARE(d.thumbnailCount(), 2);
        QCOMPARE(d.thumbnailNames(), QStringList({"form@song: interrupted", "melody@song: queued"}));
        QCOMPARE(d.countText(), QString("2 item(s) are not finished. To continue from the saved records: 2."));
        QCOMPARE(d.windowTitle(), QString("Resume this run?"));
        // A changed state changes its mark (and its drawn picture).
        v.tasks[0].state = TaskState::Uncertain;
        const auto changed = resumableItems(v);
        QVERIFY(markFor(changed[0].state) == ResumeMark::Uncertain);
        QVERIFY(drawThumbnail(changed[0], QSize(160, 90)) != drawThumbnail(items[0], QSize(160, 90)));
        // Twelve resumable tasks: twelve thumbnails.
        orch::SessionView many;
        for (int i = 0; i < 12; ++i) many.tasks.push_back(task("t" + std::to_string(i), "form", TaskState::Ready));
        ResumeChoiceDialog m(resumableItems(many), QSize(1366, 768));
        QCOMPARE(m.thumbnailCount(), 12);
    }

    // MG-4951: an uncertain or a waiting item isn't counted among those that continue; the parts add up.
    void countsWhatContinues() {
        const auto line = [](std::vector<TaskState> states) {
            std::vector<ResumeItem> items;
            for (const TaskState s : states) items.push_back(ResumeItem{"form@song", "form", s, 1});
            return ResumeChoiceDialog(items, QSize(1366, 768)).countText();
        };
        QCOMPARE(line({TaskState::Interrupted, TaskState::WaitingApproval, TaskState::Uncertain}),
                 QString("3 item(s) are not finished. To continue from the saved records: 1. Waiting for your approval: 1. "
                         "Uncertain, never sent again without your decision: 1."));
        QCOMPARE(line({TaskState::Queued, TaskState::Ready, TaskState::Interrupted}),
                 QString("3 item(s) are not finished. To continue from the saved records: 3."));
        QCOMPARE(line({TaskState::Uncertain}), QString("1 item(s) are not finished. To continue from the saved records: 0. "
                                                       "Uncertain, never sent again without your decision: 1."));
        QCOMPARE(line({TaskState::WaitingApproval, TaskState::WaitingApproval}),
                 QString("2 item(s) are not finished. To continue from the saved records: 0. Waiting for your approval: 2."));
    }

    // US2: the size class follows the available screen area, read once.
    void sizedForTheAvailableScreen() {
        const std::vector<ResumeItem> items = {ResumeItem{"form@song", "form", TaskState::Queued, 0}};
        struct Case {
            std::optional<QSize> available;
            QSize thumb;
            QString line;
        };
        const std::vector<Case> cases = {
            {QSize(800, 600), QSize(96, 54), "Thumbnails sized for a compact screen (available 800 x 600 px)"},
            {QSize(1366, 768), QSize(160, 90), "Thumbnails sized for a regular screen (available 1366 x 768 px)"},
            {QSize(2560, 1440), QSize(240, 135), "Thumbnails sized for a wide screen (available 2560 x 1440 px)"},
            {std::nullopt, QSize(160, 90), "Thumbnails sized for a regular screen (available size not known)"},
        };
        for (const auto& c : cases) {
            ResumeChoiceDialog d(items, c.available);
            QCOMPARE(d.thumbnailSizes().front(), c.thumb);
            QCOMPARE(d.sizeClassText(), c.line);
        }
    }

    // US3: the legend shows exactly the marks drawn, in mark order.
    void legendOfTheMarksShown() {
        const std::vector<ResumeItem> mixed = {ResumeItem{"a", "form", TaskState::Uncertain, 1},
                                               ResumeItem{"b", "form", TaskState::Interrupted, 1}};
        ResumeChoiceDialog d(mixed, QSize(1366, 768));
        QCOMPARE(d.legendEntries(),
                 QStringList({"interrupted - stopped before it finished; it runs again from its saved records",
                              "uncertain - its answer may be lost; it is never sent again without your decision"}));
        const std::vector<ResumeItem> queued = {ResumeItem{"a", "form", TaskState::Queued, 0},
                                                ResumeItem{"b", "form", TaskState::Ready, 0}};
        ResumeChoiceDialog q(queued, QSize(1366, 768));
        QCOMPARE(q.legendEntries(), QStringList({"not started - has not run yet"}));
        for (const auto* dlg : {&d, &q}) {
            QStringList drawn;
            for (ResumeMark m : dlg->drawnMarks())
                if (!drawn.contains(markText(m))) drawn << markText(m);
            QCOMPARE(static_cast<int>(drawn.size()), static_cast<int>(dlg->legendEntries().size()));
            for (const QString& e : dlg->legendEntries()) QVERIFY(drawn.contains(e.section(" - ", 0, 0)));
        }
    }

    // FR-004: the marks differ by shape, not only by colour or text.
    void marksDifferWithoutColour() {
        const std::vector<std::vector<bool>> marks = {markInk(TaskState::Queued), markInk(TaskState::WaitingApproval),
                                                      markInk(TaskState::Interrupted), markInk(TaskState::Uncertain)};
        for (std::size_t a = 0; a < marks.size(); ++a) {
            QVERIFY2(std::count(marks[a].begin(), marks[a].end(), true) > 20, qPrintable(QString("mark %1 draws nothing").arg(a)));
            for (std::size_t b = a + 1; b < marks.size(); ++b) {
                int differ = 0;
                for (std::size_t i = 0; i < marks[a].size(); ++i) differ += marks[a][i] != marks[b][i] ? 1 : 0;
                QVERIFY2(differ > 40, qPrintable(QString("marks %1 and %2 differ in %3 pixels only").arg(a).arg(b).arg(differ)));
            }
        }
    }

    // FR-005: with no screen source set, the bar reads the screen that holds the centre of its window. The offscreen
    // platform has one screen, so this slot runs itself again in a child process with two screens of its own.
    void defaultSourceReadsTheWindowsScreen() {
        if (!qEnvironmentVariableIsSet("MG_3940_TWO_SCREENS")) {
            QTemporaryDir dir;
            QFile f(dir.filePath("screens.json"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({"screens":[{"name":"small","x":0,"y":0,"width":800,"height":600,"logicalDpi":96,"logicalBaseDpi":96,"dpr":1},)"
                    R"({"name":"large","x":800,"y":0,"width":2560,"height":1440,"logicalDpi":96,"logicalBaseDpi":96,"dpr":1}]})");
            f.close();
            QProcess child;
            auto env = QProcessEnvironment::systemEnvironment();
            env.insert("MG_3940_TWO_SCREENS", "1");
            env.insert("QT_QPA_PLATFORM", "offscreen:configfile=screens.json");  // a relative path: a drive's colon ends the option
            child.setProcessEnvironment(env);
            child.setWorkingDirectory(dir.path());
            child.setProcessChannelMode(QProcess::ForwardedChannels);
            child.start(QCoreApplication::applicationFilePath(), {"test_resume_choice", "defaultSourceReadsTheWindowsScreen"});
            QVERIFY2(child.waitForStarted(60000), qPrintable(child.errorString()));
            QVERIFY(child.waitForFinished(240000));
            QCOMPARE(child.exitStatus(), QProcess::NormalExit);
            QCOMPARE(child.exitCode(), 0);
            return;
        }
        QCOMPARE(static_cast<int>(QGuiApplication::screens().size()), 2);
        QTemporaryDir dir;
        Project p;
        QVERIFY(p.open(dir.filePath("song.sqlite3"), true));
        auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
        QVERIFY(s.ok());
        QWidget window;
        SessionControlsBar bar(*p.controls, &window);
        bar.setSession(s.value());
        bar.setResumeItemsSource([](const SessionId&) { return std::vector<ResumeItem>{ResumeItem{"form@song", "form", TaskState::Queued, 0}}; });
        QString line;
        bar.setResumeChooser([&](ResumeChoiceDialog& c) {
            line = c.sizeClassText();
            return false;
        });
        window.setGeometry(100, 100, 400, 300);
        window.show();
        QVERIFY(!bar.resume());
        QCOMPARE(line, QString("Thumbnails sized for a compact screen (available 800 x 600 px)"));
        // Its left edge is still on the small screen; its centre is on the large one.
        window.setGeometry(700, 100, 1000, 300);
        QCoreApplication::processEvents();
        QVERIFY(!bar.resume());
        QCOMPARE(line, QString("Thumbnails sized for a wide screen (available 2560 x 1440 px)"));
    }

    // US4 and the bar: no items gives no choice; Not now changes nothing; Resume runs the existing path only.
    void resumeSendsNothingAgain() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            orch::GuidedMode g(*p.song, *p.sessions);
            QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
            SessionControlsBar bar(*p.controls);
            bar.setSession(sid);
            QVERIFY(bar.start());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "form@song", TaskState::Ready, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "form@song", TaskState::Running, orch::TaskActor::systemActor()).ok());
            // MG-4951 scenario 4 ("a saved session with an uncertain item"): the request may have gone out (the send intent is
            // recorded), so the restart rule (MG-357) makes it uncertain; a running task without one would only be interrupted.
            {
                const auto form = mgtest::taskId(*p.sessions, sid, "form@song");
                const auto v = p.sessions->load(sid);
                QVERIFY(v.ok() && v.value().task(form));
                QVERIFY(p.sessions->markDispatchIntent(form, v.value().task(form)->transitionCount()).ok());
            }
            bar.refresh();
            QVERIFY(bar.saveAndClose());
        }
        Project p;
        QVERIFY(p.open(path, false));
        SessionControlsBar bar(*p.controls);
        bar.setSession(sid);
        QVERIFY(bar.reopen());
        // No resumable task: no choice, nothing resumed.
        int asked = 0;
        bar.setResumeItemsSource([](const SessionId&) { return std::vector<ResumeItem>{}; });
        bar.setResumeChooser([&](ResumeChoiceDialog&) {
            ++asked;
            return true;
        });
        QVERIFY(!bar.resume());
        QCOMPARE(asked, 0);
        QCOMPARE(bar.statusText(), QString("Nothing to resume."));
        // The saved tasks: Not now leaves every state and history as it was.
        bar.setResumeItemsSource([&](const SessionId& s) { return resumableItems(p.sessions->load(s).value()); });
        bar.setAvailableScreenSource([] { return std::optional<QSize>(QSize(1366, 768)); });
        const auto before = snapshot(*p.sessions, sid);
        QVERIFY(before.at("form@song") == std::make_pair(TaskState::Uncertain, 1));
        const auto transitions = [&] {
            std::size_t n = 0;
            for (const auto& t : p.sessions->load(sid).value().tasks) n += t.history.size();
            return n;
        };
        const std::size_t historyBefore = transitions();
        int shown = 0;
        QString countLine;
        bar.setResumeChooser([&](ResumeChoiceDialog& d) {
            shown = d.thumbnailCount();
            countLine = d.countText();
            return false;
        });
        QVERIFY(!bar.resume());
        QVERIFY(shown > 0);
        QVERIFY2(countLine.endsWith("Uncertain, never sent again without your decision: 1."), qPrintable(countLine));  // form@song (MG-4951)
        QCOMPARE(bar.statusText(), QString("Nothing was resumed."));
        QVERIFY(snapshot(*p.sessions, sid) == before);
        QCOMPARE(transitions(), historyBefore);
        const auto harmony = mgtest::taskId(*p.sessions, sid, "harmony@song");
        QVERIFY(!p.controls->admitTask(harmony).ok());  // still not resumed
        // Resume: the existing path only; an uncertain task stays uncertain and no task's runs-started count grows.
        bar.setResumeChooser([](ResumeChoiceDialog&) { return true; });
        QVERIFY(bar.resume());
        QVERIFY(bar.statusText().contains("Resumed from the saved records."));
        QVERIFY(p.controls->admitTask(harmony).ok());
        const auto after = snapshot(*p.sessions, sid);
        QVERIFY(after.at("form@song") == std::make_pair(TaskState::Uncertain, 1));  // still uncertain, not started again
        for (const auto& [key, st] : before) QCOMPARE(after.at(key).second, st.second);
    }

    // FR-009 and SC-005: Not now is the default, both buttons take focus; 50 tasks open in under 200 ms.
    void keyboardAndOpenTime() {
        std::vector<ResumeItem> items;
        for (int i = 0; i < 50; ++i) items.push_back(ResumeItem{"t" + std::to_string(i), "form", TaskState::Interrupted, 1});
        QElapsedTimer t;
        t.start();
        ResumeChoiceDialog d(items, QSize(2560, 1440));
        const qint64 ms = t.elapsed();
        QCOMPARE(d.thumbnailCount(), 50);
        QVERIFY2(ms < 200, qPrintable(QString("opened in %1 ms").arg(ms)));
        QVERIFY(d.notNowButton()->isDefault() && !d.resumeButton()->isDefault());
        QVERIFY(d.notNowButton()->focusPolicy() & Qt::TabFocus);
        QVERIFY(d.resumeButton()->focusPolicy() & Qt::TabFocus);
        // US1 scenario 4: Enter on the open choice is Not now.
        QSignalSpy rejected(&d, &QDialog::rejected), accepted(&d, &QDialog::accepted);
        d.show();
        QTest::keyClick(&d, Qt::Key_Return);
        QCOMPARE(static_cast<int>(rejected.count()), 1);
        QCOMPARE(static_cast<int>(accepted.count()), 0);
        QVERIFY(!d.isVisible());
    }
    // The person's way (studio window, offscreen): the Create page's Run controls tab of the window, a started and paused
    // session, the Resume button. The choice opens from the window's own source (studio_shell.cpp) with one thumbnail per
    // resumable task of the saved session; Not now leaves every task as it was.
    void studioWindowResumeShowsTheChoice() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("resume.mgworkspace");
        MainWindow w(o);
        w.show();
        w.document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
        QString why;
        QVERIFY2(w.document()->flushAutosave(&why), qPrintable(why));
        WorkspaceService& svc = *w.document()->workspaceService();
        orch::SessionService sessions(svc.store());
        const auto sid = mgtest::createModeSession(sessions, SessionMode::Guided, "main");
        QVERIFY(sid.ok());
        orch::GuidedMode g(svc, sessions);
        QVERIFY(g.decidePlan(sid.value(), orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());

        auto* dock = w.findChild<QDockWidget*>("dockComposer");
        QVERIFY(dock);
        dock->show();
        auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
        QVERIFY(tabs);
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QStringLiteral("run_controls")) tabs->setCurrentIndex(i);
        QCoreApplication::processEvents();
        auto* bar = w.findChild<SessionControlsBar*>("sessionControlsBar");
        QVERIFY(bar && bar->lastState());
        QCOMPARE(bar->lastState()->session.str(), sid.value().str());
        const auto button = [&](const char* name) { return bar->findChild<QPushButton*>(QString::fromLatin1(name)); };
        QVERIFY(button("sessionStart")->isEnabled());
        button("sessionStart")->click();
        QVERIFY2(button("sessionPause")->isEnabled(), qPrintable(bar->statusText()));
        button("sessionPause")->click();
        QVERIFY2(button("sessionResume")->isEnabled(), qPrintable(bar->statusText()));

        int expected = 0;
        for (const auto& t : sessions.load(sid.value()).value().tasks)
            expected += (t.state == TaskState::Queued || t.state == TaskState::Ready || t.state == TaskState::WaitingApproval ||
                         t.state == TaskState::Interrupted || t.state == TaskState::Uncertain) ? 1 : 0;
        QVERIFY(expected > 0);
        const auto before = snapshot(sessions, sid.value());
        int shown = -1;
        bar->setResumeChooser([&](ResumeChoiceDialog& c) {
            shown = c.thumbnailCount();
            return false;  // Not now
        });
        button("sessionResume")->click();
        QCOMPARE(shown, expected);
        QCOMPARE(bar->statusText(), QString("Nothing was resumed."));
        QVERIFY(snapshot(sessions, sid.value()) == before);

        // The saved session can't be read any more: the bar says that, not "Nothing to resume.", and shows no choice.
        shown = -1;
        {
            auto rows = svc.store().read().take()->tasks(sid.value()).take();
            auto tx = svc.store().write().take();
            auto row = rows.front();
            row.scope = "{}";
            QVERIFY(tx->updateTask(row).ok());
            QVERIFY(tx->commit().ok());
        }
        QVERIFY(!sessions.load(sid.value()).ok());
        QVERIFY(button("sessionResume")->isEnabled());
        button("sessionResume")->click();
        QCOMPARE(shown, -1);
        QCOMPARE(bar->statusText(), QString("Nothing was resumed: the saved session could not be read: task scope is unreadable"));
    }
};

MG_QTEST_MAIN(test_resume_choice, TestResumeChoice)
#include "test_resume_choice.moc"
