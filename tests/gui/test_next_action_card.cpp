// MG-460: next action card (offscreen) over a real SQLite project file: the headline follows the durable state (approve
// plan, start, next task by the DAG, review, resume after reopening in a new store instance), a person's step is
// labelled "Your step" in text, waiting tasks name the tasks they wait for and their states, counts are actual ("N of M
// tasks done") and no text shows a percentage or a time estimate; reading writes nothing. Automated offscreen checks.
#include "mg_test_main.h"
#include <QLabel>
#include <QListWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "next_action_card.h"

using namespace mg;
using namespace mg::ws;
using mg::gui::NextActionCard;

namespace {

struct Project {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    std::optional<RequestJournal> journal;
    bool open(const QString& path, bool create) {
        auto s = SqliteWorkspaceStore::open(path.toStdString());
        if (!s.ok()) return false;
        store = std::move(s).take();
        auto ws = create ? WorkspaceService::create(*store, "next") : WorkspaceService::open(*store);
        if (!ws.ok()) return false;
        song.emplace(std::move(ws).take());
        sessions.emplace(*store);
        journal.emplace(*store);
        return true;
    }
    std::size_t events() { return store->read().take()->events(100000).value().size(); }
};

bool honest(const QString& s) {
    return !s.contains('%') && !s.contains("ETA") && !s.contains("estimated", Qt::CaseInsensitive) && !s.contains("left", Qt::CaseInsensitive);
}

}  // namespace

class TestNextActionCard : public QObject {
    Q_OBJECT
private slots:
    void followsDurableState() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        const auto total = mgtest::modePlan().tasks().size();
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            NextActionCard card(*p.song, *p.sessions, *p.journal);
            card.setSession(sid);
            QVERIFY(card.headline().startsWith("Your step: Approve the plan"));
            QCOMPARE(card.countsText(), QString("0 of %1 tasks done; %1 unfinished").arg(total));
            QVERIFY(!card.blockedTexts().isEmpty() && card.blockedTexts().first().contains("waits for"));
            QVERIFY(card.blockedTexts().first().contains("(queued)"));
            const auto ev = p.events();
            card.refresh();
            QCOMPARE(p.events(), ev);

            orch::GuidedMode g(*p.song, *p.sessions);
            QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
            card.refresh();
            QVERIFY(card.headline().startsWith("Your step: Start the run"));
            orch::SessionControls controls(*p.song, *p.sessions, *p.journal);
            QVERIFY(controls.start(sid, orch::TaskActor::user()).ok());
            card.refresh();
            QVERIFY(card.headline().startsWith("Next: "));
            QVERIFY(card.headline().contains("every task it depends on is done"));
            const QString first = QString::fromStdString(card.lastView()->task);
            QVERIFY(mgtest::moveTask(*p.sessions, sid, first.toStdString(), orch::TaskState::Ready, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, first.toStdString(), orch::TaskState::Running, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, first.toStdString(), orch::TaskState::WaitingApproval, orch::TaskActor::systemActor()).ok());
            card.refresh();
            QVERIFY(card.headline().startsWith("Your step: Review the proposal of " + first));
            for (const auto& b : card.blockedTexts()) QVERIFY(honest(b));
            QVERIFY(honest(card.headline()) && honest(card.countsText()));
        }
        Project p2;
        QVERIFY(p2.open(path, false));
        orch::SessionControls controls(*p2.song, *p2.sessions, *p2.journal);
        QVERIFY(controls.reopen(sid).ok());
        NextActionCard card(*p2.song, *p2.sessions, *p2.journal);
        card.setSession(sid);
        QVERIFY(card.headline().startsWith("Your step: Resume the session"));
        auto* list = card.findChild<QListWidget*>("nextActionBlocked");
        QVERIFY(list && !list->accessibleName().isEmpty() && !list->accessibleDescription().isEmpty());
        auto* head = card.findChild<QLabel*>("nextActionHeadline");
        QVERIFY(head && head->accessibleDescription() == card.headline());
    }
};

MG_QTEST_MAIN(test_next_action_card, TestNextActionCard)
#include "test_next_action_card.moc"
