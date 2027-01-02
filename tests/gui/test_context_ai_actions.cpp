// MG-594 contextual AI actions in the editors (offscreen, memory store). Keyboard context-menu events (Menu key /
// Shift+F10) on a layered roll, a classic roll and an arrangement timeline open the same AI menu with Regenerate, Vary
// and Revise for the selection, the section and the track; entries that cannot run are disabled and say why; the
// "AI actions" toolbar has shortcuts and accessible names; the preview dialog shows the target and counts before
// anything is stored, Create stores candidates that wait in the approval inbox while main stays unchanged, and the
// provider route without a provider is unavailable with the offline engine offered. A scripted mock seam (labelled mock)
// is the only provider used. Automated offscreen checks only.
// MG-2582: slot steering (backlog.r8_309.ac01): density, register and contour reach their goal over five seeds on a 4-bar
// melody, are stored with the request and the variant job, shown to the person in the provider payload, refused with
// Revise, and leave a request without choices as it was. Slot oneSelectionEditsSession (backlog.r8_309.ac02): five
// contextual actions beside a full-song session are five tasks of one session, the Create page keeps the full-song
// session, each candidate is decided on its own, and a paused edits session is not worked in.
#include "mg_test_main.h"
#include <QAction>
#include <QContextMenuEvent>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QDockWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "context_action_dialog.h"
#include "composer_tabs.h"
#include "context_ai_actions.h"
#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "session_controls_bar.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/variant_jobs.h"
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

// Four bars of quarter notes up and down in C major over C, F, G and C, with a locked last note, and a drum track.
Composition tune() {
    Composition c;
    c.title = "Tune";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    int i = 0;
    for (int pitch : {60, 64, 67, 72, 69, 67, 65, 64, 62, 65, 67, 71, 72, 67, 64, 60}) {
        Note n;
        n.id = c.allocateId();
        n.start = 480 * i++;
        n.duration = 420;
        n.pitch = pitch;
        lead.notes.push_back(n);
    }
    lead.notes.back().locked = true;
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    for (i = 0; i < 8; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = 960 * i;
        n.duration = 120;
        n.pitch = i % 2 ? 38 : 36;
        drums.notes.push_back(n);
    }
    c.tracks = {lead, drums};
    const char* names[] = {"C", "F", "G", "C"};
    const std::vector<int> tones[] = {{0, 4, 7}, {5, 9, 0}, {7, 11, 2}, {0, 4, 7}};
    for (int bar = 0; bar < 4; ++bar) {
        ChordEvent e;
        e.start = 1920 * bar;
        e.duration = 1920;
        e.symbol = names[bar];
        e.pitchClasses = tones[bar];
        e.root = tones[bar].front();
        c.chords.push_back(e);
    }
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
        QVERIFY(m->toolTipsVisible() && regenSel->toolTip().contains(QStringLiteral("select notes first")));  // MG-2582 AC-3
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

    void steering() {
        using edit::Steering;
        using D = edit::SteerDensity;
        using R = edit::SteerRegister;
        using C = edit::SteerContour;
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "steer", ids).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        QVERIFY(person.edit(tune(), "seed").ok());
        const Composition stored = svc.snapshot("main").value().envelope.score;
        const std::string head = svc.snapshot("main").value().revision.id.str();
        SessionService sessions(store, ids);
        ContextActionService actions(svc, sessions, ids);
        EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {stored.tracks[0].id};
        const auto request = [&](const Steering& s, std::uint64_t seed) {
            ContextActionRequest r = contextActionRequest(all, ContextActionKind::Regenerate, ContextTargetKind::Section, seed);
            r.steering = s;
            return r;
        };

        // Every choice, five seeds each.
        const Steering choices[] = {{D::Sparser, R::Free, C::Free}, {D::Same, R::Free, C::Free},   {D::Denser, R::Free, C::Free}, {D::Free, R::Lower, C::Free},
                                    {D::Free, R::Same, C::Free},    {D::Free, R::Higher, C::Free}, {D::Free, R::Free, C::Rising}, {D::Free, R::Free, C::Falling},
                                    {D::Free, R::Free, C::Arch},    {D::Denser, R::Free, C::Same}};
        for (const auto& s : choices)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto p = actions.preview("main", request(s, seed), false);
                QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
                const auto& a = p.value().alternatives.front();
                QCOMPARE(a.outcome, std::string("change"));
                QCOMPARE(a.steered.size(), std::size_t(1));
                const auto& got = a.steered.front();
                QVERIFY2(got.reached() && got.onsetsBefore == 15, (s.text() + ", seed " + std::to_string(seed) + ": " + got.text).c_str());
                QVERIFY2(p.value().text().find("Asked for: " + s.text()) != std::string::npos && p.value().text().find(got.text) != std::string::npos, p.value().text().c_str());
            }
        qInfo().noquote() << "[LOGICAL]" << QString::fromStdString(actions.preview("main", request(choices[9], 1), false).value().text());

        // Moved notes are chord or scale tones (C major), in the region, and the locked note is untouched.
        Composition risen = stored;
        edit::RegenSpec spec;
        spec.tracks = {stored.tracks[0].id};
        spec.endBar = 4;
        spec.steering = {D::Denser, R::Higher, C::Rising};
        QVERIFY(edit::regenerateRegion(risen, spec).ok());
        const Note lock = stored.tracks[0].notes.back();
        QVERIFY(std::find(risen.tracks[0].notes.begin(), risen.tracks[0].notes.end(), lock) != risen.tracks[0].notes.end());
        for (const auto& n : risen.tracks[0].notes) {
            QVERIFY(n.start >= 0 && n.end() <= 4 * 1920);
            QVERIFY(theory::inScale(n.pitch, 0, theory::findScale("major").value()));
        }
        QCOMPARE(risen.tracks[1], stored.tracks[1]);

        // Drums: density works, the other two are named as not applicable.
        auto drums = request({D::Denser, R::Higher, C::Arch}, 1);
        drums.context.tracks = {stored.tracks[1].id};
        auto beat = actions.preview("main", drums, false);
        QVERIFY(beat.ok());
        const auto& hit = beat.value().alternatives.front().steered.front();
        QVERIFY2(hit.onsetsAfter > hit.onsetsBefore && hit.text.find("do not apply to drums") != std::string::npos, hit.text.c_str());

        // No choice: no trace in the record, and the same result as the plain engine.
        const auto plain = request({}, 3);
        QVERIFY(contextRequestToJson(plain).dump().find("steering") == std::string::npos);
        auto p = actions.preview("main", plain, false);
        QVERIFY(p.ok() && p.value().alternatives.front().steered.empty());
        QVERIFY(p.value().text().find("Asked for") == std::string::npos);
        auto steered = actions.preview("main", request(choices[2], 3), false);
        QVERIFY(steered.value().digest != p.value().digest);

        // Refused with Revise; shown in the payload of the provider route.
        auto revise = contextActionRequest(all, ContextActionKind::Revise, ContextTargetKind::Section, 1);
        revise.steering = choices[0];
        QCOMPARE(actions.preview("main", revise, false).error().code, std::string("ctx.steering"));
        auto remote = request(choices[9], 1);
        remote.route = ContextRoute::Provider;
        remote.providerProfile = "pp_0011223344556677";
        remote.text = "busier";
        auto sent = actions.preview("main", remote, true);
        QVERIFY(sent.ok());
        const auto payload = Json::parse(sent.value().payload);
        QCOMPARE(payload.value()["steering"]["density"].asString(), std::string("denser"));
        QCOMPARE(payload.value()["steering"]["contour"].asString(), std::string("same"));

        // In the dialog, then stored with the job: a continued job uses the same choices.
        ContextActionDialog dialog(svc, "main", request({}, 1), {});
        auto* density = dialog.findChild<QComboBox*>("contextActionDensity");
        auto* contour = dialog.findChild<QComboBox*>("contextActionContour");
        QVERIFY(density && contour && dialog.findChild<QComboBox*>("contextActionRegister"));
        density->setCurrentIndex(3);
        contour->setCurrentIndex(1);
        QCOMPARE(dialog.request().steering, choices[9]);
        QVERIFY(dialog.previewText().contains("Asked for: denser, same contour"));
        QVERIFY(dialog.createCandidates());
        const auto view = actions.list().value().back();
        VariantJobService jobs(svc, sessions, ids);
        const auto job = jobs.list(view.task).value().front();
        QCOMPARE(job.spec.steering, choices[9]);
        QCOMPARE(job.stored(), 1);
        QCOMPARE(svc.snapshot("main").value().revision.id.str(), head);
        QCOMPARE(toJson(svc.snapshot("main").value().envelope.score).dump(), toJson(stored).dump());
        ContextActionDialog edits(svc, "main", contextActionRequest(all, ContextActionKind::Revise, ContextTargetKind::Section, 1), {});
        QVERIFY(!edits.findChild<QComboBox*>("contextActionDensity")->isEnabled());
    }

    void oneSelectionEditsSession() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("edits.mgworkspace");
        MainWindow w(o);
        w.show();
        w.document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
        QString why;
        QVERIFY2(w.document()->flushAutosave(&why), qPrintable(why));
        ws::WorkspaceService& svc = *w.document()->workspaceService();
        SessionService sessions(svc.store());
        const auto full = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
        QVERIFY(full.ok());
        const std::string head = svc.snapshot("main").value().revision.id.str();
        const std::string before = toJson(svc.snapshot("main").value().envelope.score).dump();

        ContextActionService actions(svc, sessions);
        const auto act = [&](int bar) {
            EditorContext c;
            c.fromBar = c.toBar = bar;
            auto r = contextActionRequest(c, ContextActionKind::Revise, ContextTargetKind::Section, 1);
            auto p = actions.preview("main", r, false);
            return p.ok() ? actions.create("main", r, p.value().digest, TaskActor::user()) : Result<ContextActionView>(p.error());
        };
        std::vector<ContextActionView> made;
        for (int bar = 1; bar <= 5; ++bar) {
            auto v = act(bar);
            QVERIFY2(v.ok() && v.value().state == ContextActionState::Stored, v.ok() ? v.value().stateText().c_str() : v.error().message.c_str());
            made.push_back(v.value());
        }
        QCOMPARE(sessions.list().value().size(), std::size_t(2));
        const auto edits = sessions.load(made.front().session).value();
        QVERIFY(edits.record.id != full.value());
        QCOMPARE(edits.brief, std::string(kSelectionEditsBrief));
        QCOMPARE(edits.tasks.size(), std::size_t(5));
        for (std::size_t i = 0; i < made.size(); ++i) {
            QCOMPARE(made[i].session.str(), edits.record.id.str());
            QCOMPARE(made[i].task.str(), edits.tasks[i].record.id.str());
            QVERIFY(edits.tasks[i].state == TaskState::WaitingApproval);
        }
        QCOMPARE(inboxPatches(svc, sessions), std::size_t(5));

        // The Create page: its four parts take this session, and the run controls show it.
        ComposerServices create(svc);
        QCOMPARE(create.latestOpenSession()->str(), full.value().str());
        auto* dock = w.findChild<QDockWidget*>("dockComposer");
        dock->show();
        auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QStringLiteral("run_controls")) tabs->setCurrentIndex(i);
        QCoreApplication::processEvents();
        auto* bar = w.findChild<SessionControlsBar*>("sessionControlsBar");
        QVERIFY(bar && bar->lastState());
        QCOMPARE(bar->lastState()->session.str(), full.value().str());
        QVERIFY(bar->hasResumeItemsSource());  // MG-3940: the studio's Resume shows the resume choice first

        // One decision concerns one candidate; the song changes only by the person's approval.
        QCOMPARE(svc.snapshot("main").value().revision.id.str(), head);
        QCOMPARE(toJson(svc.snapshot("main").value().envelope.score).dump(), before);
        ApprovalInboxActions decide(svc, sessions);
        const auto inbox = buildApprovalInbox(svc, sessions).take();
        const auto second = std::find_if(inbox.items.begin(), inbox.items.end(), [&](const InboxItem& i) { return i.candidate == made[1].candidates.front(); });
        QVERIFY(second != inbox.items.end());
        auto decided = decide.decide(*second, DecisionChoice::Approve, TaskActor::user(), "the second edit");
        QVERIFY2(decided.ok(), decided.ok() ? "" : decided.error().message.c_str());
        QVERIFY(svc.snapshot("main").value().revision.id.str() != head);
        const auto after = sessions.load(edits.record.id).value();
        QVERIFY(after.tasks[1].state == TaskState::Succeeded);
        for (std::size_t i : {0u, 2u, 3u, 4u}) QVERIFY(after.tasks[i].state == TaskState::WaitingApproval);

        // A paused edits session is not worked in: the next action starts a new one.
        QVERIFY(sessions.pause(edits.record.id, TaskActor::user()).ok());
        auto next = act(7);
        QVERIFY(next.ok());
        QVERIFY(next.value().session.str() != edits.record.id.str());
        QCOMPARE(sessions.load(edits.record.id).value().tasks.size(), std::size_t(5));
        QCOMPARE(create.latestOpenSession()->str(), full.value().str());
    }

    // MG-4844: the window names A; B is connected, then nothing. Create asks only a model that the window names, and an imported song's
    // question names that one too.
    void changedModelIsShownFirst() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "ctx", ids).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        Composition imported = song();
        imported.metadata["source"] = "midi-import";
        QVERIFY(person.edit(imported, "seed").ok());
        QWidget host;
        StudioDocument doc;
        doc.setComposition(svc.snapshot("main").value().envelope.score, QStringLiteral("seed"));
        auto* timeline = new ArrangementTimelineView(&doc, &host);
        ContextAiActions acts([&svc]() -> ws::WorkspaceService* { return &svc; }, &host);
        acts.attach(timeline, ContextSurface::Timeline, [] {
            EditorContext c;
            c.surface = ContextSurface::Timeline;
            c.fromBar = 13;
            c.toBar = 20;
            return c;
        });
        QStringList asked;
        const auto connect = [&](const QString& model, const QString& profile) {
            acts.setProviderSeam([&asked, model](const ContextProviderCall& call) -> Result<ContextProviderReply> {
                asked << model + "/" + QString::fromStdString(call.model);
                return Error{"test.end", "enough"};
            }, profile, model, true);
        };
        const QString a = QStringLiteral("model-a"), b = QStringLiteral("model-b");
        connect(a, QStringLiteral("pp_00000000000000aa"));
        ContextActionDialog* dlg = acts.openAction(timeline, ContextActionKind::Regenerate, ContextTargetKind::Section);
        QVERIFY(dlg);
        QTemporaryDir records;
        dlg->setRightsRecordDir(records.path());
        QStringList questions;
        std::function<void()> meanwhile;
        dlg->setRightsRunner([&](const QString& text) {
            questions << text;
            if (meanwhile) meanwhile();
            return true;
        });
        dlg->routeBox()->setCurrentIndex(1);
        dlg->wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(dlg->statusText()));

        connect(b, QStringLiteral("pp_00000000000000bb"));
        QVERIFY(!dlg->createCandidates());
        QVERIFY(asked.isEmpty() && questions.isEmpty());
        QVERIFY2(dlg->statusText().contains("Nothing was sent") && dlg->statusText().contains("It was model-a; now it is model-b") &&
                     dlg->statusText().contains("Press Create candidate again"), qPrintable(dlg->statusText()));
        QVERIFY(dlg->routeBox()->currentText().contains(b));

        // The question names B. While it is open, the same model moves to another address: still nothing is sent.
        meanwhile = [&] { connect(b, QStringLiteral("pp_00000000000000cc")); };
        QVERIFY(!dlg->createCandidates());
        QCOMPARE(questions.size(), 1);
        QVERIFY2(questions.front().contains(b) && !questions.front().contains(a), qPrintable(questions.front()));
        QVERIFY(asked.isEmpty());
        QVERIFY2(dlg->statusText().contains("the connection to model-b has changed"), qPrintable(dlg->statusText()));

        // Nothing changed since: one press, one request, to the model that is named and recorded.
        meanwhile = {};
        QVERIFY(!dlg->createCandidates());  // the stand-in has no answer
        QCOMPARE(asked, QStringList{"model-b/model-b"});

        // AI is switched off: the window says so, and there is no model to press Create for.
        QVERIFY(dlg->refreshPreview());
        acts.setProviderSeam({}, {}, {}, false, QStringLiteral("AI is switched off"));
        QVERIFY(!dlg->createCandidates());
        QCOMPARE(asked.size(), 1);
        QVERIFY2(dlg->statusText().contains("Nothing was sent.") && dlg->statusText().contains("AI is switched off"), qPrintable(dlg->statusText()));
        QVERIFY(!dlg->createButton()->isEnabled());
        dlg->close();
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

    // MG-594 SC-001: from the selected notes to a candidate waiting in Approvals in three actions: the menu, the entry, Create.
    void candidateInThreeActions() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "ctx", ids).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        QVERIFY(person.edit(song(), "seed").ok());
        const Composition stored = svc.snapshot("main").value().envelope.score;
        SessionService sessions(store, ids);
        QWidget host;
        auto* layered = new LayeredRollWidget(&host);
        std::vector<StableId> bass;
        for (const auto& n : stored.tracks[0].notes)
            if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
        QVERIFY(!bass.empty());
        ContextAiActions acts([&svc]() -> ws::WorkspaceService* { return &svc; }, &host);
        acts.attach(layered, ContextSurface::LayeredRoll, [&bass] {
            EditorContext c;
            c.surface = ContextSurface::LayeredRoll;
            c.notes = bass;
            return c;
        });
        sendMenuKey(layered);  // 1
        QMenu* m = acts.lastMenu();
        QVERIFY(m && item(m, "aiActionVarySelection") && item(m, "aiActionVarySelection")->isEnabled());
        item(m, "aiActionVarySelection")->trigger();  // 2
        ContextActionDialog* dlg = acts.lastDialog();
        QVERIFY(dlg);
        QVERIFY(dlg->createButton()->isEnabled());
        QCOMPARE(inboxPatches(svc, sessions), std::size_t(0));
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);  // 3
        QCOMPARE(inboxPatches(svc, sessions), std::size_t(1));
        dlg->close();
    }
};

MG_QTEST_MAIN(test_context_ai_actions, TestContextAiActions)
#include "test_context_ai_actions.moc"
