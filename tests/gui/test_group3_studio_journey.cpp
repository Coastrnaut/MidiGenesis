// Group 3 (studio window) end-to-end journey, offscreen, on the person's way through the studio window's own actions.
// Input, visible result and what is stored, then the window is torn down after the stored step and the song is opened
// again in a new window: nothing is lost and nothing is done twice.
//   1. Section inspector (MG-1160): delete the section "verse" with its bars; the preview names it; it is one stored version.
//   2. Run controls (MG-3940): a started and paused run; Resume shows the choice of the saved tasks; Not now changes nothing.
//   3. The window goes away (no Save, no close question answered) and a new window opens the same song folder: the deletion
//      is there once, the history holds no second copy of it, the run is still paused, and Resume again shows the same tasks.
//   4. Compose page (MG-1077): an empty brief is refused with the recovery catalogue's sentences; the song is unchanged.
// No model, no network and no provider: every step is offline.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDockWidget>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/shell/recovery.h"
#include "midigenesis/workspace/service.h"
#include "resume_choice.h"
#include "section_edit_panel.h"
#include "session_controls_bar.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using orch::TaskState;

namespace {

MainWindow::Options options(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("journey.mgworkspace");
    return o;
}

SessionControlsBar* runControls(MainWindow& w) {
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    if (!dock) return nullptr;
    dock->show();
    auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
    if (!tabs) return nullptr;
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QStringLiteral("run_controls")) tabs->setCurrentIndex(i);
    QCoreApplication::processEvents();
    return w.findChild<SessionControlsBar*>("sessionControlsBar");
}

QPushButton* button(SessionControlsBar* bar, const char* name) { return bar->findChild<QPushButton*>(QString::fromLatin1(name)); }

std::map<std::string, std::pair<TaskState, std::size_t>> tasks(orch::SessionService& sessions, const ws::SessionId& sid) {
    std::map<std::string, std::pair<TaskState, std::size_t>> out;
    for (const auto& t : sessions.load(sid).value().tasks) out[t.key] = {t.state, t.history.size()};
    return out;
}

// Resume with Not now: the number of thumbnails shown (-1: no choice opened).
int resumeShown(SessionControlsBar* bar) {
    int shown = -1;
    bar->setResumeChooser([&](ResumeChoiceDialog& c) {
        shown = c.thumbnailCount();
        return false;
    });
    button(bar, "sessionResume")->click();
    return shown;
}

std::size_t versions(ws::WorkspaceService& svc) {
    auto h = svc.history("main", 1000);
    return h.ok() ? h.value().size() : 0;
}

}  // namespace

class TestGroup3StudioJourney : public QObject {
    Q_OBJECT
private slots:
    void journey() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        ws::SessionId sid;
        std::map<std::string, std::pair<TaskState, std::size_t>> pausedTasks;
        std::size_t storedVersions = 0;
        int shownFirst = -1;
        {
            auto w = std::make_unique<MainWindow>(options(d));
            w->show();
            w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
            QString why;
            QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
            ws::WorkspaceService& svc = *w->document()->workspaceService();

            // 1. MG-1160: the Section inspector of the window deletes "verse" with its bars, as one stored version.
            w->showPanel(QStringLiteral("dockSectionEdit"));
            auto* panel = w->findChild<SectionEditPanel*>();
            QVERIFY(panel);
            auto* op = panel->findChild<QComboBox*>("sectionEditOperation");
            QVERIFY(op);
            op->setCurrentIndex(op->findText(QStringLiteral("Delete with its bars")));
            panel->setSection(1);
            const std::size_t versionsBefore = versions(svc);
            QVERIFY2(panel->preview(), qPrintable(panel->summaryText()));
            QVERIFY2(panel->summaryText().contains("Delete section 'verse'"), qPrintable(panel->summaryText()));
            QVERIFY(panel->commit());
            QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
            QCOMPARE(w->document()->comp().sections.size(), std::size_t(2));
            QCOMPARE(svc.snapshot("main").value().envelope.score.sections.size(), std::size_t(2));
            storedVersions = versions(svc);
            QCOMPARE(storedVersions, versionsBefore + 1);

            // 2. MG-3940: a started and paused run; Resume in the window first shows the saved tasks; Not now changes nothing.
            orch::SessionService sessions(svc.store());
            auto made = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
            QVERIFY(made.ok());
            sid = made.value();
            orch::GuidedMode g(svc, sessions);
            QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
            auto* bar = runControls(*w);
            QVERIFY(bar && bar->lastState());
            QCOMPARE(bar->lastState()->session.str(), sid.str());
            button(bar, "sessionStart")->click();
            QVERIFY2(button(bar, "sessionPause")->isEnabled(), qPrintable(bar->statusText()));
            button(bar, "sessionPause")->click();
            pausedTasks = tasks(sessions, sid);
            shownFirst = resumeShown(bar);
            QVERIFY(shownFirst > 0);
            QCOMPARE(bar->statusText(), QString("Nothing was resumed."));
            QVERIFY(tasks(sessions, sid) == pausedTasks);
            // 3. The window goes away after the stored steps, without Save and without the close question.
        }
        {
            MainWindow w(options(d));
            w.show();
            ws::WorkspaceService* svc = w.document()->workspaceService();
            QVERIFY(svc);
            // Nothing lost: the deletion is there; nothing twice: no second version of it.
            QCOMPARE(w.document()->comp().sections.size(), std::size_t(2));
            QCOMPARE(w.document()->comp().sections[1].label, std::string("chorus"));
            QCOMPARE(versions(*svc), storedVersions);
            orch::SessionService sessions(svc->store());
            QVERIFY(tasks(sessions, sid) == pausedTasks);  // the run is still paused; no task started again
            auto* bar = runControls(w);
            QVERIFY(bar && bar->lastState());
            QCOMPARE(bar->lastState()->session.str(), sid.str());
            QCOMPARE(resumeShown(bar), shownFirst);
            QVERIFY(tasks(sessions, sid) == pausedTasks);

            // 4. MG-1077: the Compose page refuses an empty brief with the catalogue's sentences; the song is unchanged.
            SimpleComposePage* p = w.studioShell()->composePage();
            QVERIFY(p);
            auto* state = p->findChild<QLabel*>(QStringLiteral("simpleState"));
            QVERIFY(state);
            const std::string hash = edit::canonicalEventHash(w.document()->comp());
            const QString token = w.document()->revisionToken();
            p->promptEdit()->setPlainText(QString());
            p->promptEdit()->setFocus(Qt::OtherFocusReason);
            QTest::keyClick(p->promptEdit(), Qt::Key_Return, Qt::ControlModifier);
            QCoreApplication::processEvents();
            QCOMPARE(state->text(), QString::fromStdString(shell::recoveryText(shell::recoveryMessage("shell.simple.empty_brief", {}))));
            QVERIFY(!state->text().contains("shell.simple"));
            QCOMPARE(edit::canonicalEventHash(w.document()->comp()), hash);
            QCOMPARE(w.document()->revisionToken(), token);
            QCOMPARE(versions(*svc), storedVersions);
        }
    }
};

MG_QTEST_MAIN(test_group3_studio_journey, TestGroup3StudioJourney)
#include "test_group3_studio_journey.moc"
