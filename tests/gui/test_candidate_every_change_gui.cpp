// MG-4132 (offscreen): the studio's Kept candidates tab (CandidateFlowPanel) never drops a later change on Undo. A
// candidate is applied, then the tempo, a controller, an articulation, a section or a lock is changed (one case each),
// and Undo is refused with candidate.stale naming that change; the song keeps it. Without a later change Undo restores
// the version before Apply (AC-2). A second candidate kept before a tempo change is refused on Apply with the same words
// (AC-3). Synthetic song, memory workspace, no provider.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <string>

#include "candidate_flow_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    c.title = "every change";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int beat = 0; beat < 16; ++beat) {
        Note n;
        n.id = c.allocateId();
        n.start = beat * 480;
        n.duration = 400;
        n.pitch = 64 + beat % 5;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    Section s;
    s.label = "A";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections = {s};
    return c;
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones) {
    auto head = svc.snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += semitones;
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 1920;
    s.end = 3840;
    return edit::makeScopedProposal(base, head.token.str(), r, s).value();
}

bool commitScore(ws::WorkspaceService& svc, const Composition& score, ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
    auto head = svc.snapshot("main").value();
    auto env = ws::applyManualEdit(head.envelope, score, "later edit");
    if (!env.ok()) return false;
    ws::ChangeRequest req{"main", head.token.str(), env.value(), kind, "later edit", "song", {}};
    return svc.commit(req, ws::Actor::user()).ok();
}

std::string headRevision(ws::WorkspaceService& svc) { return svc.snapshot("main").value().revision.id.str(); }

struct Later {
    const char* name;
    void (*change)(Composition&);
    const char* words;
};

const Later kLater[] = {
    {"tempo", [](Composition& c) { c.timeMap.setTempo(0, 96); }, "tempo or metre"},
    {"controller", [](Composition& c) { c.tracks[0].controls.push_back({0, ControlType::ControlChange, 64, 127}); }, "controllers"},
    {"articulation", [](Composition& c) { c.tracks[0].notes[0].articulation = Articulation::Staccato; }, "articulation"},
    {"section", [](Composition& c) { c.sections[0].bars = 8; }, "sections"},
    {"lock", [](Composition& c) { c.tracks[0].locked = true; }, "locks"},
};

struct Workspace {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Workspace() {
        svc.emplace(ws::WorkspaceService::create(store, "every-change").take());
        auto head = svc->snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        (void)svc->commit(req, ws::Actor::user());
    }
};
// MG-4132 (reader's finding): the studio window with its document and the Kept candidates tab, edits stored after a
// 2-second pause so an edit made just before a click is still pending.
MainWindow::Options studio(QTemporaryDir& d, const QString& workspace) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 2000;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}

CandidateFlowPanel* keptTab(MainWindow& w) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("kept_candidates")) {
            QWidget* t = tabs->widget(i);
            auto* host = qobject_cast<WorkspacePanelHost*>(t);
            if (!host) host = t->findChild<WorkspacePanelHost*>();
            if (host) (void)host->ensurePanel();
            return t->findChild<CandidateFlowPanel*>();
        }
    return nullptr;
}

int loudnessOfFirst(ws::WorkspaceService& svc) { return svc.snapshot("main").value().envelope.score.tracks[0].notes[0].velocity; }
}  // namespace

class TestCandidateEveryChangeGui : public QObject {
    Q_OBJECT
private slots:
    void undoRefusedForEveryLaterChange() {  // AC-1, AC-5 (the Kept candidates tab)
        for (const auto& k : kLater) {
            Workspace w;
            auto& svc = *w.svc;
            CandidateFlowPanel panel(svc, "main");
            panel.show();
            QVERIFY(QTest::qWaitForWindowExposed(&panel));
            edit::CandidateDetails d;
            d.tool = "ai.verb.section_edit";
            QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
            QVERIFY(panel.refresh());
            panel.selectRow(0);
            QVERIFY(panel.requestApply());
            QVERIFY(panel.confirmApply());
            Composition later = svc.snapshot("main").value().envelope.score;
            k.change(later);
            // a lock is changed through the lock path (the service refuses lock changes in a manual edit)
            const auto kind = std::string(k.name) == "lock" ? ws::ChangeKind::LockChange : ws::ChangeKind::ManualEdit;
            QVERIFY2(commitScore(svc, later, kind), k.name);
            const std::string kept = headRevision(svc);
            QSignalSpy changed(&panel, &CandidateFlowPanel::songChanged);
            panel.selectRow(0);
            QVERIFY2(!panel.undoSelected(), k.name);
            const QString status = panel.statusText();
            QVERIFY2(status.contains("Refused (candidate.stale)") && status.contains(QString::fromUtf8(k.words)) &&
                         status.contains("nothing was changed"),
                     qPrintable(QString::fromUtf8(k.name) + ": " + status));
            QCOMPARE(headRevision(svc), kept);  // nothing lost: the later change is still the head
            QCOMPARE(changed.count(), 0);
            QVERIFY(panel.rowText(0).contains("approved"));
        }
    }
    void undoWithoutLaterChange() {  // AC-2
        Workspace w;
        auto& svc = *w.svc;
        const std::string base = edit::canonicalEventHash(svc.snapshot("main").value().envelope.score);
        const auto before = svc.snapshot("main").value().envelope.score;
        CandidateFlowPanel panel(svc, "main");
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel.refresh());
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        QVERIFY(panel.confirmApply());
        panel.selectRow(0);
        QVERIFY2(panel.undoSelected(), qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("Apply undone"));
        QVERIFY(edit::songChanges(before, svc.snapshot("main").value().envelope.score).empty());
        QCOMPARE(edit::canonicalEventHash(svc.snapshot("main").value().envelope.score), base);
    }
    void applyUsesTheSameRule() {  // AC-3
        Workspace w;
        auto& svc = *w.svc;
        CandidateFlowPanel panel(svc, "main");
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
        Composition later = svc.snapshot("main").value().envelope.score;
        later.timeMap.setTempo(0, 96);
        QVERIFY(commitScore(svc, later));
        const std::string kept = headRevision(svc);
        QVERIFY(panel.refresh());
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        QVERIFY(!panel.confirmApply());
        QVERIFY2(panel.statusText().contains("Refused (candidate.stale)") && panel.statusText().contains("tempo or metre"),
                 qPrintable(panel.statusText()));
        QCOMPARE(headRevision(svc), kept);
    }

    // The person's way: Apply, change a note's loudness, press Undo at once. The edit is stored first, so Undo is refused
    // with the reason and the edit stays; Apply with a pending edit likewise; Discard writes no song and keeps the edit.
    void editJustBeforeTheClickIsKept() {
        QTemporaryDir d, dir;
        MainWindow w(studio(d, dir.filePath("song")));
        auto* doc = w.document();
        doc->setComposition(song(), QStringLiteral("song"));
        QString why;
        QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
        auto& svc = *doc->workspaceService();
        CandidateFlowPanel* panel = keptTab(w);
        QVERIFY(panel);
        edit::CandidateDetails d1;
        d1.tool = "ai.verb.section_edit";
        QVERIFY(panel->flow()->keep(proposal(svc, 2), d1, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel->refresh());
        panel->selectRow(0);
        QVERIFY(panel->requestApply());
        QVERIFY2(panel->confirmApply(), qPrintable(panel->statusText()));
        QCoreApplication::processEvents();
        QTRY_VERIFY_WITH_TIMEOUT(doc->comp().tracks[0].notes[4].pitch == svc.snapshot("main").value().envelope.score.tracks[0].notes[4].pitch, 5000);
        // the edit, then Undo at once
        QVERIFY(doc->apply(QStringLiteral("softer"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = 41;
            return okStatus();
        }));
        QVERIFY(doc->hasPendingEdits());
        QCOMPARE(loudnessOfFirst(svc), 90);  // not stored yet
        panel->selectRow(0);
        QVERIFY(!panel->undoSelected());
        QVERIFY2(panel->statusText().contains("Refused (candidate.stale)") && panel->statusText().contains("(notes)"),
                 qPrintable(panel->statusText()));
        QCOMPARE(loudnessOfFirst(svc), 41);  // stored before Undo was judged
        QVERIFY(doc->flushAutosave(&why));
        QCOMPARE(loudnessOfFirst(svc), 41);  // and never thrown away
        QCOMPARE(doc->comp().tracks[0].notes[0].velocity, 41);
        // Apply of a second candidate with an edit pending: stored first, then judged against it
        QVERIFY(panel->flow()->keep(proposal(svc, 1), d1, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel->refresh());
        int open = -1;
        for (int i = 0; i < panel->rowCount(); ++i)
            if (panel->rowText(i).contains("open")) open = i;
        QVERIFY(open >= 0);
        QVERIFY(doc->apply(QStringLiteral("louder"), [](Composition& c) {
            c.tracks[0].notes[1].velocity = 120;
            return okStatus();
        }));
        QVERIFY(doc->hasPendingEdits());
        panel->selectRow(open);
        QVERIFY(panel->requestApply());
        QVERIFY(!panel->confirmApply());
        QVERIFY2(panel->statusText().contains("Refused (candidate.stale)"), qPrintable(panel->statusText()));
        QCOMPARE(svc.snapshot("main").value().envelope.score.tracks[0].notes[1].velocity, 120);
        // Discard with an edit pending: no song write, the edit is stored afterwards as usual
        QVERIFY(doc->apply(QStringLiteral("again"), [](Composition& c) {
            c.tracks[0].notes[2].velocity = 33;
            return okStatus();
        }));
        QVERIFY(panel->refresh());
        for (int i = 0; i < panel->rowCount(); ++i)
            if (panel->rowText(i).contains("open")) open = i;
        panel->selectRow(open);
        QVERIFY2(panel->discardSelected(), qPrintable(panel->statusText()));
        QVERIFY(doc->flushAutosave(&why));
        QCOMPARE(svc.snapshot("main").value().envelope.score.tracks[0].notes[2].velocity, 33);
    }

    // Reader round 2-d: the real save is refused (another writer stored a newer version under the pending edit). Apply
    // does not run (Undo uses the same step), the words say what was not saved, the edit stays in the window and the other writer's version
    // stays the head.
    void refusedSaveStopsApply() {
        QTemporaryDir d, dir;
        MainWindow w(studio(d, dir.filePath("song")));
        auto* doc = w.document();
        doc->setComposition(song(), QStringLiteral("song"));
        QString why;
        QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
        auto& svc = *doc->workspaceService();
        CandidateFlowPanel* panel = keptTab(w);
        QVERIFY(panel);
        edit::CandidateDetails d1;
        d1.tool = "ai.verb.section_edit";
        QVERIFY(panel->flow()->keep(proposal(svc, 2), d1, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel->refresh());
        auto otherWriter = [&svc] {
            auto b = ws::DocumentBridge::attach(svc);
            Composition c = b.value().score();
            c.title += " (other writer)";
            return b.value().edit(c, "other writer").ok();
        };
        auto softer = [doc](int v) {
            return doc->apply(QStringLiteral("softer"), [v](Composition& c) {
                c.tracks[0].notes[0].velocity = v;
                return okStatus();
            });
        };
        // Apply
        QVERIFY(softer(41) && doc->hasPendingEdits());
        QVERIFY(otherWriter());
        const std::string theirs = headRevision(svc);
        panel->selectRow(0);
        QVERIFY(panel->requestApply());
        QVERIFY(!panel->confirmApply());
        QVERIFY2(panel->statusText().contains("were not saved") && panel->statusText().contains("still in the window") &&
                     panel->statusText().endsWith("Nothing was changed."),
                 qPrintable(panel->statusText()));
        QVERIFY(!panel->statusText().contains("applied"));
        QCOMPARE(headRevision(svc), theirs);
        QVERIFY(doc->hasPendingEdits());
        QCOMPARE(doc->comp().tracks[0].notes[0].velocity, 41);
        QVERIFY(panel->rowText(0).contains("open"));
    }

    // When the pending edits cannot be stored, Undo and Apply do not run and say why.
    void notRunWhenEditsCannotBeStored() {
        Workspace w;
        auto& svc = *w.svc;
        CandidateFlowPanel panel(svc, "main");
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel.refresh());
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        panel.setBeforeWrite([] { return QStringLiteral("Your latest edits could not be saved yet; save them first."); });
        const std::string before = headRevision(svc);
        QVERIFY(!panel.confirmApply());
        QCOMPARE(panel.statusText(), QStringLiteral("Your latest edits could not be saved yet; save them first. Nothing was changed."));
        QCOMPARE(headRevision(svc), before);
        panel.setBeforeWrite({});
        QVERIFY(panel.requestApply());
        QVERIFY(panel.confirmApply());
        const std::string applied = headRevision(svc);
        panel.setBeforeWrite([] { return QStringLiteral("Your latest edits could not be saved yet; save them first."); });
        panel.selectRow(0);
        QVERIFY(!panel.undoSelected());
        QVERIFY(panel.statusText().endsWith("Nothing was changed."));
        QCOMPARE(headRevision(svc), applied);
        QVERIFY(panel.rowText(0).contains("approved"));
    }

    // Undo writes the whole old version back: a later change of the intent constraints is refused and named.
    void undoSeesConstraints() {
        Workspace w;
        auto& svc = *w.svc;
        CandidateFlowPanel panel(svc, "main");
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel.refresh());
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        QVERIFY(panel.confirmApply());
        orch::IntentConstraint mood;
        mood.id = "mood_main";
        mood.kind = orch::ConstraintKind::Mood;
        mood.value = "dark and slow";
        auto head = svc.snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::withConstraints(head.envelope, {mood}).value(), ws::ChangeKind::Constraints,
                              "constraints", "song", {}};
        QVERIFY(svc.commit(req, ws::Actor::user()).ok());
        const std::string kept = headRevision(svc);
        panel.selectRow(0);
        QVERIFY(!panel.undoSelected());
        QVERIFY2(panel.statusText().contains("Refused (candidate.stale)") && panel.statusText().contains("(intent constraints)"),
                 qPrintable(panel.statusText()));
        QCOMPARE(headRevision(svc), kept);
        QCOMPARE(svc.snapshot("main").value().envelope.constraints.size(), std::size_t{1});
    }
};

MG_QTEST_MAIN(test_candidate_every_change_gui, TestCandidateEveryChangeGui)
#include "test_candidate_every_change_gui.moc"
