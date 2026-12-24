// Group 3 (studio window) end-to-end journey, offscreen, on the person's way through the studio window's own actions.
// Input, visible result and what is stored, then the window is torn down after the stored step and the song is opened
// again in a new window: nothing is lost and nothing is done twice.
//   1. Section inspector (MG-1160): delete the section "verse" with its bars; the preview names it; it is one stored version.
//   2. Run controls (MG-3940): a started and paused run; Resume shows the choice of the saved tasks; Not now changes nothing.
//   3. The window goes away after the stored steps and a new window opens the same song folder: the deletion is there once,
//      the history holds no second copy of it, the run is still paused, and Resume again shows the same tasks.
//      journey: the window is torn down in this process (no Save, no close question answered).
//      journeyAfterKill: steps 1 and 2 run in a child studio process, which is killed (TerminateProcess) after they are stored.
//   4. Compose page (MG-1077): an empty brief is refused with the recovery catalogue's sentences; the song is unchanged.
// No model, no network and no provider: every step is offline.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QDir>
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

MainWindow::Options options(const QDir& d) {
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

// What the stored steps leave behind, compared after the window has gone.
struct Stored {
    std::string sid;
    std::size_t versions = 0;
    int shown = -1;
    std::map<std::string, std::pair<TaskState, std::size_t>> tasks;
};

QString writeStored(const Stored& st) {
    QString t = QString::fromStdString(st.sid) + '\n' + QString::number(st.versions) + '\n' + QString::number(st.shown) + '\n';
    for (const auto& [k, v] : st.tasks)
        t += QString::fromStdString(k) + ' ' + QString::number(static_cast<int>(v.first)) + ' ' + QString::number(v.second) + '\n';
    return t;
}

Stored readStored(const QString& text) {
    Stored st;
    const QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    if (lines.size() < 3) return st;
    st.sid = lines[0].toStdString();
    st.versions = lines[1].toULongLong();
    st.shown = lines[2].toInt();
    for (int i = 3; i < lines.size(); ++i) {
        const QStringList f = lines[i].split(' ');
        if (f.size() == 3) st.tasks[f[0].toStdString()] = {static_cast<TaskState>(f[1].toInt()), f[2].toULongLong()};
    }
    return st;
}

}  // namespace

class TestGroup3StudioJourney : public QObject {
    Q_OBJECT

    // Steps 1 and 2 in a window on folder d; the window stays open for the caller.
    void storeSteps(MainWindow& w, Stored& out) {
        w.show();
        w.document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
        QString why;
        QVERIFY2(w.document()->flushAutosave(&why), qPrintable(why));
        ws::WorkspaceService& svc = *w.document()->workspaceService();

        // 1. MG-1160: the Section inspector of the window deletes "verse" with its bars, as one stored version.
        w.showPanel(QStringLiteral("dockSectionEdit"));
        auto* panel = w.findChild<SectionEditPanel*>();
        QVERIFY(panel);
        auto* op = panel->findChild<QComboBox*>("sectionEditOperation");
        QVERIFY(op);
        op->setCurrentIndex(op->findText(QStringLiteral("Delete with its bars")));
        panel->setSection(1);
        const std::size_t versionsBefore = versions(svc);
        QVERIFY2(panel->preview(), qPrintable(panel->summaryText()));
        QVERIFY2(panel->summaryText().contains("Delete section 'verse'"), qPrintable(panel->summaryText()));
        QVERIFY(panel->commit());
        QVERIFY2(w.document()->flushAutosave(&why), qPrintable(why));
        QCOMPARE(w.document()->comp().sections.size(), std::size_t(2));
        QCOMPARE(svc.snapshot("main").value().envelope.score.sections.size(), std::size_t(2));
        out.versions = versions(svc);
        QCOMPARE(out.versions, versionsBefore + 1);

        // 2. MG-3940: a started and paused run; Resume in the window first shows the saved tasks; Not now changes nothing.
        orch::SessionService sessions(svc.store());
        auto made = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
        QVERIFY(made.ok());
        const ws::SessionId sid = made.value();
        out.sid = sid.str();
        orch::GuidedMode g(svc, sessions);
        QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
        auto* bar = runControls(w);
        QVERIFY(bar && bar->lastState());
        QCOMPARE(bar->lastState()->session.str(), sid.str());
        button(bar, "sessionStart")->click();
        QVERIFY2(button(bar, "sessionPause")->isEnabled(), qPrintable(bar->statusText()));
        button(bar, "sessionPause")->click();
        out.tasks = tasks(sessions, sid);
        out.shown = resumeShown(bar);
        QVERIFY(out.shown > 0);
        QCOMPARE(bar->statusText(), QString("Nothing was resumed."));
        QVERIFY(tasks(sessions, sid) == out.tasks);
    }

    // Steps 3 and 4: a new window on the same folder; nothing lost, nothing done twice; the Compose page refuses an empty brief.
    void reopenSteps(const QDir& d, const Stored& st) {
        MainWindow w(options(d));
        w.show();
        ws::WorkspaceService* svc = w.document()->workspaceService();
        QVERIFY(svc);
        QCOMPARE(w.document()->comp().sections.size(), std::size_t(2));
        QCOMPARE(w.document()->comp().sections[1].label, std::string("chorus"));
        QCOMPARE(versions(*svc), st.versions);
        orch::SessionService sessions(svc->store());
        auto parsed = ws::SessionId::parse(st.sid);
        QVERIFY(parsed.ok());
        const ws::SessionId sid = parsed.value();
        QVERIFY(tasks(sessions, sid) == st.tasks);  // the run is still paused; no task started again
        auto* bar = runControls(w);
        QVERIFY(bar && bar->lastState());
        QCOMPARE(bar->lastState()->session.str(), st.sid);
        QCOMPARE(resumeShown(bar), st.shown);
        QVERIFY(tasks(sessions, sid) == st.tasks);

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
        QCOMPARE(versions(*svc), st.versions);
    }

private slots:
    void journey() {
        QTemporaryDir t;
        QVERIFY(t.isValid());
        const QDir d(t.path());
        Stored st;
        {
            auto w = std::make_unique<MainWindow>(options(d));
            storeSteps(*w, st);
            if (QTest::currentTestFailed()) return;
            // 3. The window goes away after the stored steps, without Save and without the close question.
        }
        reopenSteps(d, st);
    }

    // The same journey, but the studio that stored steps 1 and 2 is a separate process that is killed right after them.
    void journeyAfterKill() {
        QTemporaryDir t;
        QVERIFY(t.isValid());
        const QString ready = QDir(t.path()).filePath("child-stored.txt");
        QProcess child;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("MG_G3_JOURNEY_CHILD_DIR"), t.path());
        child.setProcessEnvironment(env);
        child.setProcessChannelMode(QProcess::ForwardedChannels);
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_group3_studio_journey"), QStringLiteral("childStoresThenWaits")});
        QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 240000);
        QVERIFY2(QFile::exists(ready), "the child studio ended before it stored steps 1 and 2");
        child.kill();  // TerminateProcess: no Save, no close, no destructor
        QVERIFY(child.waitForFinished(30000));
        QFile f(ready);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const Stored st = readStored(QString::fromUtf8(f.readAll()));
        QVERIFY(!st.sid.empty() && st.versions > 0 && st.shown > 0 && !st.tasks.empty());
        reopenSteps(QDir(t.path()), st);
    }

    // Child side of journeyAfterKill (skipped unless that slot starts it): stores steps 1 and 2, says so, then waits to be killed.
    void childStoresThenWaits() {
        const QString dir = qEnvironmentVariable("MG_G3_JOURNEY_CHILD_DIR");
        if (dir.isEmpty()) QSKIP("started only by journeyAfterKill");
        const QDir d(dir);
        MainWindow w(options(d));
        Stored st;
        storeSteps(w, st);
        if (QTest::currentTestFailed()) return;
        QSaveFile out(d.filePath("child-stored.txt"));
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(writeStored(st).toUtf8());
        QVERIFY(out.commit());
        QTest::qWait(240000);
        QFAIL("the child studio was not killed");
    }
};

MG_QTEST_MAIN(test_group3_studio_journey, TestGroup3StudioJourney)
#include "test_group3_studio_journey.moc"
