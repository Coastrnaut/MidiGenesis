// MG-470 task event strip (offscreen): under a real arrangement timeline view on a SQLite song workspace with a stored
// session, the strip shows one bar per task and one marker per stored candidate; clicking a bar's centre and a marker
// sets the studio's shared selection to exactly the stored region (bars and tracks) and shows the task's details;
// Right then Enter selects the next event; an event whose tracks are not in the song leaves the selection unchanged
// with the reason; the accessible description names the focused event; reading writes nothing.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include "document.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "task_event_strip.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;
Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    for (const char* name : {"Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), Tick(b) * kBar, 480, 40, 80});
        c.tracks.push_back(t);
    }
    return c;
}
int find(const orch::TaskTimeline& t, const char* key, orch::TaskEventKind kind) {
    for (std::size_t i = 0; i < t.events.size(); ++i)
        if (t.events[i].key == key && t.events[i].kind == kind) return static_cast<int>(i);
    return -1;
}
}  // namespace

class TestTaskEventStrip : public QObject {
    Q_OBJECT
private slots:
    void clickSelectsExactRegion() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song();
            return okStatus();
        }));
        auto* svc = doc.workspaceService();
        orch::SessionService sessions(svc->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto s = sessions.create(cfg, orch::planSongDag({{"verse", 1, 4}, {"chorus", 5, 8}}).value(), orch::TaskActor::user());
        QVERIFY(s.ok());
        auto id = [&](const char* key) { return s.value().task(key)->record.id; };
        {
            orch::AssignmentService assign(svc->store());
            auto cur = assign.current(id("bass@s02")).value();
            auto next = cur.assignment;
            next.scope.tracks = {"Bass"};
            QVERIFY(assign.reassign(id("bass@s02"), 1, next, orch::TaskActor::user(), "bass").ok());
            cur = assign.current(id("rhythm@s01")).value();
            next = cur.assignment;
            next.scope.tracks = {"Strings"};
            QVERIFY(assign.reassign(id("rhythm@s01"), 1, next, orch::TaskActor::user(), "strings").ok());
        }
        const auto base = svc->snapshot("main").value();
        orch::NotePatch p;
        p.add = {orch::NoteAdd{"Bass", 45, 5 * kBar, 240, 90}};
        const auto r = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 5, 8, {"Bass"}), p);
        QVERIFY(r.outcome == orch::IngestOutcome::Accepted);
        auto stored = orch::storeIngestedCandidate(*svc, ws::processIdGenerator(), id("bass@s02"),
                                                   orch::CandidateProvenance{"bass_specialist", "offline", "", false}, base, r, ws::UtcTime{1700000000000});
        QVERIFY(stored.ok());

        tl::SharedSelection selection;  // outlives the views that subscribe to it
        QWidget host;
        auto* layout = new QVBoxLayout(&host);
        auto* view = new ArrangementTimelineView(&doc, &host);
        view->setSelectionModel(&selection);
        auto* strip = new TaskEventStrip(&doc, view, &selection, &host);
        layout->addWidget(view);
        layout->addWidget(strip);
        host.resize(1100, 600);
        host.show();
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        strip->refresh();
        const auto seq = svc->store().read().value()->maxSequence().value();

        const auto& events = strip->events();
        QCOMPARE(strip->eventCount(), static_cast<int>(s.value().tasks.size()) + 1);
        const int bassBar = find(events, "bass@s02", orch::TaskEventKind::Task);
        const int marker = find(events, "bass@s02", orch::TaskEventKind::Proposal);
        QVERIFY(bassBar >= 0 && marker >= 0);

        // Click the middle of the bass bar (right of the marker): exact bars 5-8 on the Bass track.
        QRect barRect = strip->eventRect(bassBar);
        QVERIFY(barRect.isValid() && barRect.width() > 40);
        QSignalSpy activated(strip, &TaskEventStrip::eventActivated);
        QTest::mouseClick(strip, Qt::LeftButton, {}, QPoint(barRect.right() - 4, barRect.center().y()));
        QCOMPARE(activated.count(), 1);
        QCOMPARE(activated.at(0).at(1).toString(), QString("task"));
        QVERIFY(selection.range().has_value());
        QCOMPARE(selection.range()->firstBar, 4);
        QCOMPARE(selection.range()->endBar, 8);
        QCOMPARE(selection.range()->tracks, std::vector<StableId>{doc.comp().tracks[0].id});
        QVERIFY(strip->detailText().contains("bass@s02"));

        // Click the marker: same region, the details name the candidate.
        selection.clearRange();
        const QRect m = strip->eventRect(marker);
        QTest::mouseClick(strip, Qt::LeftButton, {}, m.center());
        QCOMPARE(activated.count(), 2);
        QCOMPARE(activated.at(1).at(1).toString(), QString("proposal"));
        QVERIFY(selection.range().has_value());
        QCOMPARE(selection.range()->firstBar, 4);
        QVERIFY(strip->detailText().contains(QString::fromStdString(stored.value().record.candidateRevision.str())));

        // An event scoped to a track the song lacks: selection unchanged, reason shown.
        const auto before = selection.range();
        QVERIFY(strip->activateEvent(find(events, "rhythm@s01", orch::TaskEventKind::Task)));
        QCOMPARE(selection.range(), before);
        QVERIFY(strip->statusText().contains("orch.timeline.tracks"));

        // Keyboard: focus the first event, Right, Enter selects the second event.
        strip->setFocus();
        strip->activateEvent(0);
        QTest::keyClick(strip, Qt::Key_Right);
        QCOMPARE(strip->focusedEvent().value_or(-1), 1);
        QTest::keyClick(strip, Qt::Key_Return);
        QCOMPARE(QString::fromStdString(events.events[1].taskId), activated.last().at(0).toString());
        QVERIFY(strip->accessibleDescription().startsWith(strip->eventLabel(1)));

        QCOMPARE(svc->store().read().value()->maxSequence().value(), seq);
    }
};

MG_QTEST_MAIN(test_task_event_strip, TestTaskEventStrip)
#include "test_task_event_strip.moc"
