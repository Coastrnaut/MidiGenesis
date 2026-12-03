// MG-594 contextual AI actions in the editors (offscreen, memory store). Keyboard context-menu events (Menu key /
// Shift+F10) on a layered roll, a classic roll and an arrangement timeline open the same AI menu with Regenerate, Vary
// and Revise for the selection, the section and the track; entries that cannot run are disabled and say why; the
// "AI actions" toolbar has shortcuts and accessible names; the preview dialog shows the target and counts before
// anything is stored, Create stores candidates that wait in the approval inbox while main stays unchanged, and the
// provider route without a provider is unavailable with the offline engine offered. A scripted mock seam (labelled mock)
// is the only provider used. Automated offscreen checks only.
#include "mg_test_main.h"
#include <QAction>
#include <QContextMenuEvent>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QToolBar>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "editors.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/timeline/selection.h"
#include "pianoroll_raster.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {

Composition song() {
    Composition c = mgtest::modeSong();
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    keys.locked = true;
    Note n;
    n.id = c.allocateId();
    n.start = 4 * mgtest::kModeBar;
    n.duration = mgtest::kModeBar;
    n.pitch = 60;
    keys.notes.push_back(n);
    c.tracks.push_back(keys);
    return c;
}

QAction* item(QMenu* m, const char* name) {
    for (QAction* a : m->actions())
        if (a->objectName() == QLatin1String(name)) return a;
    return nullptr;
}

void sendMenuKey(QWidget* w) {
    QContextMenuEvent e(QContextMenuEvent::Keyboard, QPoint(5, 5), w->mapToGlobal(QPoint(5, 5)));
    QCoreApplication::sendEvent(w, &e);
}

std::size_t inboxPatches(ws::WorkspaceService& s, SessionService& sessions) {
    auto inbox = buildApprovalInbox(s, sessions);
    std::size_t n = 0;
    if (inbox.ok())
        for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
    return n;
}

}  // namespace

class TestContextAiActions : public QObject {
    Q_OBJECT
private slots:
    void menusToolbarAndCreate() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "ctx", ids).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        QVERIFY(person.edit(song(), "seed").ok());
        const Composition stored = svc.snapshot("main").value().envelope.score;
        const std::string head = svc.snapshot("main").value().revision.id.str();
        SessionService sessions(store, ids);

        QWidget host;
        StudioDocument doc;
        doc.setComposition(stored, QStringLiteral("seed"));
        auto* layered = new LayeredRollWidget(&host);
        auto* classic = new PianoRollWidget(&doc, &host);
        auto* timeline = new ArrangementTimelineView(&doc, &host);
        tl::SharedSelection sel;

        ContextAiActions acts([&svc]() -> ws::WorkspaceService* { return &svc; }, &host);
        acts.attach(layered, ContextSurface::LayeredRoll, [&sel] {
            EditorContext c;
            c.surface = ContextSurface::LayeredRoll;
            c.notes = sel.notes();
            return c;
        });
        acts.attach(classic, ContextSurface::ClassicRoll, [classic] {
            EditorContext c;
            c.surface = ContextSurface::ClassicRoll;
            if (classic->selected()) c.notes = {classic->selected()};
            c.activeTrack = classic->track();
            return c;
        });
        acts.attach(timeline, ContextSurface::Timeline, [] {
            EditorContext c;
            c.surface = ContextSurface::Timeline;
            c.fromBar = 13;
            c.toBar = 20;
            return c;
        });
        QCOMPARE(int(acts.editors().size()), 3);

        // Toolbar: three actions with shortcuts and accessible names.
        QToolBar* bar = acts.toolbar();
        QCOMPARE(bar->objectName(), QStringLiteral("toolbarAiActions"));
        for (auto k : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
            QAction* a = acts.toolbarAction(k);
            QVERIFY(a);
            QVERIFY(!a->shortcut().isEmpty());
            QVERIFY(!a->statusTip().isEmpty());
            QWidget* b = bar->widgetForAction(a);
            QVERIFY(b && !b->accessibleName().isEmpty());
        }
        QCOMPARE(acts.toolbarAction(ContextActionKind::Vary)->shortcut(), QKeySequence(QStringLiteral("Ctrl+Alt+Y")));

        // Layered roll, nothing selected: selection entries disabled with the reason; track entries too (no track known).
        sendMenuKey(layered);
        QMenu* m = acts.lastMenu();
        QVERIFY(m);
        QCOMPARE(m->accessibleName(), QStringLiteral("AI actions"));
        QAction* regenSel = item(m, "aiActionRegenerateSelection");
        QVERIFY(regenSel);
        QVERIFY(!regenSel->isEnabled());
        QVERIFY(regenSel->text().contains(QStringLiteral("select notes first")));
        for (const char* n : {"aiActionVarySelection", "aiActionReviseSelection", "aiActionRegenerateSection", "aiActionVarySection",
                              "aiActionReviseSection", "aiActionRegenerateTrack", "aiActionVaryTrack", "aiActionReviseTrack"})
            QVERIFY2(item(m, n), n);
        m->close();

        // With Bass notes of bars 5-6 selected every target is available.
        std::vector<StableId> bass;
        for (const auto& n : stored.tracks[0].notes)
            if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
        QVERIFY(sel.setNotes(bass));
        sendMenuKey(layered);
        m = acts.lastMenu();
        QVERIFY(item(m, "aiActionRegenerateSelection")->isEnabled());
        QVERIFY(item(m, "aiActionVarySection")->isEnabled());
        QVERIFY(item(m, "aiActionReviseTrack")->isEnabled());
        item(m, "aiActionRegenerateSelection")->trigger();
        ContextActionDialog* dlg = acts.lastDialog();
        QVERIFY(dlg);
        QVERIFY(dlg->previewText().contains(QStringLiteral("bars 5-6")));
        QVERIFY(dlg->previewText().contains(QStringLiteral("Nothing has been stored or sent")));
        QVERIFY(dlg->createButton()->isEnabled());
        QCOMPARE(inboxPatches(svc, sessions), std::size_t(0));
        // Provider route without a provider: unavailable, offline offered, nothing can be created.
        dlg->routeBox()->setCurrentIndex(1);
        dlg->wordsBox()->setPlainText(QStringLiteral("busier"));
        QVERIFY(!dlg->createButton()->isEnabled());
        QVERIFY(dlg->statusText().contains(QStringLiteral("offline engine")));
        dlg->routeBox()->setCurrentIndex(0);
        QVERIFY(dlg->createButton()->isEnabled());
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY(dlg->statusText().contains(QStringLiteral("wait in Approvals")));
        QCOMPARE(svc.snapshot("main").value().revision.id.str(), head);  // never a direct write to main
        QCOMPARE(inboxPatches(svc, sessions), std::size_t(1));
        dlg->close();

        // Classic roll: one selected note on the locked Keys track: selection refused as locked, with the reason.
        classic->setTrack(stored.tracks[1].id);
        classic->select(stored.tracks[1].notes[0].id);
        sendMenuKey(classic);
        m = acts.lastMenu();
        QVERIFY(!item(m, "aiActionReviseSelection")->isEnabled());
        QVERIFY(item(m, "aiActionReviseSelection")->text().contains(QStringLiteral("locked")));
        m->close();

        // Timeline: the section (bars 13-20) varies through the toolbar path after the timeline was used last.
        sendMenuKey(timeline);
        m = acts.lastMenu();
        QVERIFY(!item(m, "aiActionVarySelection")->isEnabled());
        QVERIFY(item(m, "aiActionVarySection")->isEnabled());
        m->close();
        ContextActionDialog* vary = acts.runFromToolbar(ContextActionKind::Vary);
        QVERIFY(vary);
        QVERIFY(vary->previewText().contains(QStringLiteral("bars 13-20")));
        QCOMPARE(vary->countBox()->value(), 3);
        QVERIFY(vary->countBox()->isEnabled());

        // A mock provider seam (labelled mock) makes the provider route available.
        acts.setProviderSeam([](const ContextProviderCall& call) -> Result<ContextProviderReply> {
            NotePatch p;
            p.add = {NoteAdd{"Bass", 45, 12 * mgtest::kModeBar + 240, 240, 90}};
            ContextProviderReply r;
            r.roleResults = {roleResultDocument("mock", {}, p)};
            if (!call.mock) return Error{"test.mock", "expected the mock flag"};
            return r;
        }, QStringLiteral("pp_0011223344556677"), QStringLiteral("mock-model"), true);
        sendMenuKey(timeline);
        item(acts.lastMenu(), "aiActionRegenerateSection")->trigger();
        dlg = acts.lastDialog();
        QVERIFY(dlg);
        dlg->routeBox()->setCurrentIndex(1);
        dlg->wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
        QVERIFY(dlg->previewText().contains(QStringLiteral("mock")));
        QVERIFY(dlg->createButton()->isEnabled());
        QVERIFY(dlg->createCandidates());
        QCOMPARE(svc.snapshot("main").value().revision.id.str(), head);
        QCOMPARE(inboxPatches(svc, sessions), std::size_t(2));

        // Read-only: actions are disabled with the reason.
        store.setReadOnly(true);
        sendMenuKey(layered);
        QVERIFY(!item(acts.lastMenu(), "aiActionRegenerateSelection")->isEnabled());
        QVERIFY(item(acts.lastMenu(), "aiActionRegenerateSelection")->text().contains(QStringLiteral("read-only")));
        store.setReadOnly(false);
    }

    void noWorkspace() {
        QWidget host;
        auto* layered = new LayeredRollWidget(&host);
        ContextAiActions acts([]() -> ws::WorkspaceService* { return nullptr; }, &host);
        acts.attach(layered, ContextSurface::LayeredRoll, [] { return EditorContext{}; });
        sendMenuKey(layered);
        QVERIFY(acts.lastMenu());
        QAction* x = item(acts.lastMenu(), "aiActionUnavailable");
        QVERIFY(x && !x->isEnabled() && x->text().contains(QStringLiteral("song workspace")));
        QVERIFY(!acts.runFromToolbar(ContextActionKind::Regenerate));
        QVERIFY(!acts.statusText().isEmpty());
    }
};

MG_QTEST_MAIN(test_context_ai_actions, TestContextAiActions)
#include "test_context_ai_actions.moc"
