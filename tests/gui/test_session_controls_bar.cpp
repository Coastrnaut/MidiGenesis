// MG-459: session controls bar (offscreen) over a real SQLite project file. Start is unavailable with its reason until
// the plan is approved; start, pause (pausing while a task runs), resume and cancel (with confirmation; declining
// changes nothing) go through the durable services; save & close pauses new work and asks the host to close; after
// closing and reopening in a new store instance the bar shows the interrupted/uncertain tasks, nothing was sent
// (request journal unchanged; no provider exists) and nothing may start until Resume; counts are actual numbers in text,
// never a percentage; names, descriptions and tab order. Automated offscreen checks only.
#include "mg_test_main.h"
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/session_gate.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "session_controls_bar.h"

using namespace mg;
using namespace mg::ws;
using mg::gui::SessionControlsBar;

namespace {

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
        auto ws = create ? WorkspaceService::create(*store, "controls") : WorkspaceService::open(*store);
        if (!ws.ok()) return false;
        song.emplace(std::move(ws).take());
        sessions.emplace(*store);
        journal.emplace(*store);
        controls.emplace(*song, *sessions, *journal);
        return true;
    }
};

}  // namespace

class TestSessionControlsBar : public QObject {
    Q_OBJECT
private slots:
    void lifecycleCloseReopen() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        orch::RequestCensus census;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            SessionControlsBar bar(*p.controls);
            bar.setSession(sid);
            auto* start = bar.findChild<QPushButton*>("sessionStart");
            QVERIFY(start && !start->isEnabled());
            QVERIFY(start->toolTip().contains("approve the plan first"));
            QVERIFY(bar.countsText().contains("queued") && !bar.countsText().contains('%'));
            orch::GuidedMode g(*p.song, *p.sessions);
            QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
            bar.refresh();
            QVERIFY(start->isEnabled());
            QVERIFY(bar.start());
            QVERIFY(bar.statusText().contains("Run started"));
            QVERIFY(!start->isEnabled() && bar.findChild<QPushButton*>("sessionPause")->isEnabled());

            QVERIFY(mgtest::moveTask(*p.sessions, sid, "form@song", orch::TaskState::Ready, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "form@song", orch::TaskState::Running, orch::TaskActor::systemActor()).ok());
            bar.refresh();
            QVERIFY(bar.countsText().contains("1 running"));
            QVERIFY(bar.pause());
            QVERIFY(bar.statusText().contains("Pausing"));
            QVERIFY(bar.resume());

            // Declined cancel changes nothing.
            bar.setConfirmer([](const QString&) { return false; });
            QVERIFY(!bar.cancel());
            QCOMPARE(p.sessions->load(sid).value().record.status, SessionStatus::Active);

            census = orch::requestCensus(*p.store).value();
            QSignalSpy closeSpy(&bar, &SessionControlsBar::closeRequested);
            QVERIFY(bar.saveAndClose());
            QCOMPARE(closeSpy.count(), 1);
            QVERIFY(bar.statusText().contains("Saved. The studio closes now."));
            QVERIFY(bar.statusText().contains("1 task(s) were still running"));
            QVERIFY(p.song->latestCheckpoint("main").value().has_value());
        }
        Project p2;
        QVERIFY(p2.open(path, false));
        SessionControlsBar bar(*p2.controls);
        bar.setSession(sid);
        QVERIFY(bar.reopen());
        QVERIFY(bar.statusText().contains("marked interrupted or uncertain"));
        QVERIFY(bar.statusText().contains("nothing runs until you resume"));
        QVERIFY(bar.findChild<QPushButton*>("sessionResume")->isEnabled());
        QVERIFY(!bar.findChild<QPushButton*>("sessionStart")->isEnabled());
        QCOMPARE(orch::requestCensus(*p2.store).value(), census);
        QTest::qWait(50);
        QCOMPARE(orch::requestCensus(*p2.store).value(), census);
        const auto harmony = mgtest::taskId(*p2.sessions, sid, "harmony@song");
        QVERIFY(!p2.controls->admitTask(harmony).ok());
        QVERIFY(bar.resume());
        QVERIFY(p2.controls->admitTask(harmony).ok());
        QCOMPARE(orch::requestCensus(*p2.store).value(), census);

        bar.setConfirmer([](const QString&) { return true; });
        QVERIFY(bar.cancel());
        QVERIFY(bar.statusText().contains("Cancelled"));
        QVERIFY(!bar.findChild<QPushButton*>("sessionCancel")->isEnabled());
    }

    void namesAndOrder() {
        MemoryWorkspaceStore store;
        auto song = WorkspaceService::create(store, "names").take();
        orch::SessionService sessions(store);
        RequestJournal journal(store);
        orch::SessionControls controls(song, sessions, journal);
        SessionControlsBar bar(controls);
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        const char* names[] = {"sessionStart", "sessionPause", "sessionResume", "sessionCancel", "sessionSaveClose"};
        for (const char* n : names) {
            auto* w = bar.findChild<QPushButton*>(n);
            QVERIFY2(w && !w->accessibleName().isEmpty() && !w->accessibleDescription().isEmpty(), n);
            QVERIFY2(w->focusPolicy() & Qt::TabFocus, n);
            QVERIFY2(!w->isEnabled(), n);  // no session yet
        }
        QVERIFY(bar.statusText().contains("No session"));
        QVERIFY(!bar.findChild<QLabel*>("sessionCounts")->accessibleName().isEmpty());
    }
};

MG_QTEST_MAIN(test_session_controls_bar, TestSessionControlsBar)
#include "test_session_controls_bar.moc"
