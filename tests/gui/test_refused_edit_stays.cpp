// MG-4132 FR-007 (offscreen, the studio window over a song folder): whatever the person clicks, an edit whose save is
// refused stays in the window. Another writer stores a version of the song under the unsaved edit; then each way that
// saves first is used once: Save, Retry save, the decisions that write no music (Reject, Restore, Keep as alternative,
// Reject in the Approvals tab), Redo, another branch, an earlier version, a copy of the song, the compare dock and Undo of
// a kept candidate. Each time the edit is still shown and the other writer's version is still the stored one, and the
// words name the edit and the ways out. Undo takes the edit out, and "Save failed" goes away with it. Undo as the first click
// takes back only the last of several edits. An edit whose save failed (a full disk) stays in the same way when the next
// save is refused. A waiting proposal isn't used up. No provider.
#include "mg_test_main.h"
#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <QAction>
#include <QFile>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "ab_audition_panel.h"
#include "approval_inbox_panel.h"
#include "candidate_decisions_panel.h"
#include "candidate_flow_panel.h"
#include "compare_dock.h"
#include "composer_tabs.h"
#include "develop_idea_panel.h"
#include "document.h"
#include "editors.h"
#include "fair_pair_panel.h"
#include "mainwindow.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "panels.h"
#include "review_hub.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

std::string json(const Composition& c) { return toJson(c).dump(); }

Note& lastNote(Composition& c) {
    return *std::max_element(c.tracks[0].notes.begin(), c.tracks[0].notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
}
int lastVelocity(Composition c) { return lastNote(c).velocity; }

// The studio window with a stored song and one stored candidate for bar 3 of the bass.
struct Studio {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    std::string candidate, firstVersion;
    Composition theirs;

    StudioDocument& doc() { return *w->document(); }
    ws::WorkspaceService& song() { return *doc().workspaceService(); }
    Composition stored() { return song().snapshot("main").value().envelope.score; }

    bool open() {
        MainWindow::Options o;
        o.autosaveDebounceMs = 2000;  // the longest the window takes
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("song.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        firstVersion = song().snapshot("main").value().revision.id.str();
        doc().setComposition(mgtest::modeSong(), QStringLiteral("song"));
        QString why;
        if (!doc().flushAutosave(&why)) return false;
        const auto base = song().snapshot("main").value();
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{"Bass", 43, 2 * mgtest::kModeBar + 960, 240, 90}};
        const auto checked = orch::checkNotePatch(base.envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
        auto r = orch::storeIngestedCandidate(song(), ws::processIdGenerator(), ws::processIdGenerator().next<ws::IdKind::Task>().take(),
                                              orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, base, checked,
                                              ws::UtcTime{1700000000000});
        if (!r.ok()) return false;
        candidate = r.value().recordHash;
        return true;
    }
    bool soften() {
        return doc().apply(QStringLiteral("softer"), [](Composition& c) {
            lastNote(c).velocity = 41;
            return okStatus();
        });
    }
    // The person's edit, not saved yet, and then the other writer's version under it.
    bool editUnderAnotherWriter() { return soften() && doc().hasPendingEdits() && anotherWriter(); }
    // Two bars of the bass regenerated beside the song; nothing is changed until the person accepts.
    bool propose() {
        w->pianoRoll()->setTrack(doc().comp().tracks[0].id);
        w->timeline()->setSelection(4 * mgtest::kModeBar, 6 * mgtest::kModeBar);
        const auto st = w->regenerateSelection(7);
        if (!st.ok()) qWarning("no proposal: %s", st.error().message.c_str());
        return st.ok() && w->hasSelectionProposal();
    }
    bool anotherWriter() {
        auto other = ws::DocumentBridge::attach(song());
        if (!other.ok()) return false;
        Composition c = other.value().score();
        c.title += " (other writer)";
        if (!other.value().edit(c, "other writer").ok()) return false;
        theirs = stored();
        return true;
    }
    // One more edit on top; true when the timer's save of it has started and its answer has come.
    bool renameAndWaitForTheTimer() {
        bool started = false;
        QObject here;
        QObject::connect(&doc(), &StudioDocument::saveStateChanged, &here, [&] { started = started || doc().storeInFlight(); });
        const bool edited = doc().apply(QStringLiteral("title"), [](Composition& c) {
            c.title = "New title";
            return okStatus();
        });
        return edited && QTest::qWaitFor([&] { return started && !doc().storeInFlight(); }, 15000);
    }
    QString whyNotKept() {
        if (!doc().hasPendingEdits()) return QStringLiteral("no edit is waiting in the window any more");
        if (lastVelocity(doc().comp()) != 41) return QStringLiteral("the window doesn't show the edit any more");
        if (json(stored()) != json(theirs)) return QStringLiteral("the stored song isn't the other writer's any more");
        return {};
    }
    CandidateDecisionsPanel* decisions() {
        auto* panel = w->openCandidateDecisions();
        return panel && panel->selectRow(0) ? panel : nullptr;
    }
};

// The words name the edit, say that it is still there, and say how to keep it and how to get rid of it.
QString missingWords(const QString& text) {
    for (const char* part : {"(softer)", "were not saved", "still in the window", "Undo takes them out", "Save Recovery Copy"})
        if (!text.contains(QLatin1String(part))) return QStringLiteral("\"%1\" isn't in: %2").arg(QLatin1String(part), text);
    return {};
}

struct Way {
    const char* name;
    bool words;                              // `use` returns what the person reads
    std::function<bool(Studio&)> before;     // before the edit (may be empty)
    std::function<QString(Studio&)> use;     // "!..." = the way itself did not work as expected
};

const std::vector<Way>& ways() {
    static const std::vector<Way> all = {
        {"Save", true, {}, [](Studio& s) {
             s.w->findChild<QAction*>("actionSave")->trigger();
             return s.w->statusBar()->currentMessage();
         }},
        {"Retry save", true, {}, [](Studio& s) {
             (void)s.doc().storePendingEdits();  // an action was stopped: "Save failed" offers Retry save
             auto* retry = s.w->retrySaveAction();
             if (!retry->isEnabled()) return QStringLiteral("!Retry save is off");
             retry->trigger();
             return s.w->statusBar()->currentMessage();
         }},
        {"Retry save twice", true, {}, [](Studio& s) {
             (void)s.doc().storePendingEdits();
             s.w->retrySaveAction()->trigger();
             s.w->retrySaveAction()->trigger();
             return s.w->statusBar()->currentMessage();
         }},
        {"Reject a candidate", true, {}, [](Studio& s) {
             auto* p = s.decisions();
             if (!p || !p->rejectSelected()) return QStringLiteral("!not rejected");
             return s.w->statusBar()->currentMessage();
         }},
        {"Restore a candidate", true,
         [](Studio& s) {
             auto* p = s.decisions();
             return p && p->rejectSelected();
         },
         [](Studio& s) {
             auto* p = s.decisions();
             if (!p || !p->restoreSelected()) return QStringLiteral("!not restored");
             return s.w->statusBar()->currentMessage();
         }},
        {"Keep a candidate as alternative", true, {}, [](Studio& s) {
             auto* p = s.decisions();
             if (!p || !p->keepSelected()) return QStringLiteral("!not kept: ") + (p ? p->statusText() : QString());
             return s.w->statusBar()->currentMessage();
         }},
        {"Redo", false, {}, [](Studio& s) {
             s.doc().redo();
             return QString();
         }},
        {"Read the version", false, {}, [](Studio& s) {
             (void)s.doc().revisionToken();
             (void)s.doc().revisionToken();
             return QString();
         }},
        {"Another branch", true, [](Studio& s) { return s.song().createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok(); },
         [](Studio& s) {
             QString why;
             if (s.doc().switchBranch(QStringLiteral("other"), nullptr, &why)) return QStringLiteral("!switched");
             return why;
         }},
        {"Restore an earlier version", true, {}, [](Studio& s) {
             QString why;
             if (s.doc().restoreVersion(QString::fromStdString(s.firstVersion), &why)) return QStringLiteral("!restored");
             return why;
         }},
        {"Save a copy", true, {}, [](Studio& s) {
             const auto st = s.doc().save(s.dir.filePath("copy.mgproj"));
             return st.ok() ? QStringLiteral("!saved") : QString::fromStdString(st.error().message);
         }},
        {"Export an archive", true, {}, [](Studio& s) {
             const auto r = s.doc().exportArchive(s.dir.filePath("copy.mgarchive"));
             return r.ok() ? QStringLiteral("!exported") : QString::fromStdString(r.error().message);
         }},
        {"Open a project file", true, [](Studio& s) { return saveProject(s.dir.filePath("in.mgproj").toStdString(), mgtest::modeSong()).ok(); },
         [](Studio& s) {
             const auto st = s.doc().load(s.dir.filePath("in.mgproj"));
             return st.ok() ? QStringLiteral("!opened") : QString::fromStdString(st.error().message);
         }},
        {"Accept a selection proposal", true, [](Studio& s) { return s.propose(); },
         [](Studio& s) {
             s.w->findChild<QPushButton*>("acceptSelectionProposal")->click();
             if (!s.w->hasSelectionProposal()) return QStringLiteral("!the proposal is used up");
             return s.w->statusBar()->currentMessage();
         }},
        {"Develop idea: Accept", true, [](Studio& s) { return s.w->studioShell()->developIdeaPanel()->accompany(); },
         [](Studio& s) {
             auto* panel = s.w->studioShell()->developIdeaPanel();
             if (panel->acceptProposal()) return QStringLiteral("!accepted");
             if (panel->proposalState() != "pending") return QStringLiteral("!the proposal is ") + panel->proposalState();
             return panel->statusLabel()->text();
         }},
        {"Import another song", true,  // composing goes the same way (MainWindow::replaceSong)
         [](Studio& s) {
             const auto bytes = midi::writeSmf(midi::compositionToSmf(mgtest::modeSong()));
             QFile f(s.dir.filePath("in.mid"));
             return f.open(QIODevice::WriteOnly) && f.write(reinterpret_cast<const char*>(bytes.data()), qint64(bytes.size())) == qint64(bytes.size());
         },
         [](Studio& s) {
             if (s.w->importMidiFile(s.dir.filePath("in.mid")).ok()) return QStringLiteral("!the song was replaced");
             const QString text = s.w->statusText();
             return text.contains("the song was not replaced") ? text : QStringLiteral("!") + text;
         }},
        {"Compare dock: accept side B", true, {}, [](Studio& s) {
             auto* dock = s.w->findChild<CompareDock*>();
             if (!dock || !dock->openCandidate(QString::fromStdString(s.candidate))) return QStringLiteral("!no candidate in the compare dock");
             int questions = 0;
             dock->setConfirmer([&questions](const QString&) {
                 ++questions;
                 return true;
             });
             dock->abPanel()->requestAccept();
             dock->setConfirmer({});
             if (questions) return QStringLiteral("!asked although the edit was not saved");
             const QString text = dock->abPanel()->outcomeText();
             return text.endsWith("Nothing was changed.") ? text : QStringLiteral("!") + text;
         }},
        {"Compare dock: make a fair pair", true, {}, [](Studio& s) {
             auto* dock = s.w->findChild<CompareDock*>();
             if (!dock || dock->makeFairPair()) return QStringLiteral("!a pair was made");
             const QString text = dock->fairPanel()->statusText();
             return text.endsWith("No pair was made.") ? text : QStringLiteral("!") + text;
         }},
    };
    return all;
}

CandidateFlowPanel* keptTab(MainWindow& w) {
    auto* tabs = w.findChild<QTabWidget*>("composerTabs");
    for (int i = 0; tabs && i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("kept_candidates")) {
            QWidget* t = tabs->widget(i);
            auto* host = qobject_cast<WorkspacePanelHost*>(t);
            if (!host) host = t->findChild<WorkspacePanelHost*>();
            if (host) (void)host->ensurePanel();
            return t->findChild<CandidateFlowPanel*>();
        }
    return nullptr;
}

}  // namespace

class TestRefusedEditStays : public QObject {
    Q_OBJECT
private slots:
    void whateverThePersonClicks_data() {
        QTest::addColumn<int>("way");
        for (std::size_t i = 0; i < ways().size(); ++i) QTest::newRow(ways()[i].name) << int(i);
    }
    void whateverThePersonClicks() {
        QFETCH(int, way);
        const Way& k = ways()[std::size_t(way)];
        Studio s;
        QVERIFY(s.open());
        if (k.before) QVERIFY(k.before(s));
        QVERIFY(s.editUnderAnotherWriter());
        const QString said = k.use(s);
        QVERIFY2(!said.startsWith('!'), qPrintable(said));
        QCoreApplication::processEvents();
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        if (k.words) QVERIFY2(missingWords(said).isEmpty(), qPrintable(missingWords(said)));
    }

    // Reject in the Approvals tab writes no song: the plan is rejected, the edit stays, and nothing claims a new version.
    void rejectInApprovals() {
        Studio s;
        QVERIFY(s.open());
        orch::SessionService sessions(s.song().store());
        QVERIFY(mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").ok());
        auto* hub = s.w->findChild<ReviewHub*>();
        QVERIFY(hub && hub->view(QStringLiteral("approvals")));
        if (auto* host = qobject_cast<WorkspacePanelHost*>(hub->view(QStringLiteral("approvals")))) (void)host->ensurePanel();
        auto* inbox = s.w->findChild<ApprovalInboxPanel*>();
        QVERIFY(inbox);
        inbox->refresh();
        QVERIFY(inbox->itemCount() >= 1 && inbox->selectRow(0));
        QVERIFY(s.editUnderAnotherWriter());
        QVERIFY2(inbox->rejectSelected(), qPrintable(inbox->statusText()));
        QCoreApplication::processEvents();
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        const QString said = s.w->statusBar()->currentMessage();
        QVERIFY2(missingWords(said).isEmpty(), qPrintable(missingWords(said)));
        QVERIFY2(!said.contains("new version is stored"), qPrintable(said));
    }

    // Undo of a kept candidate with an edit whose save is refused: the candidate stays applied, the edit stays.
    void undoOfAKeptCandidate() {
        Studio s;
        QVERIFY(s.open());
        CandidateFlowPanel* panel = keptTab(*s.w);
        QVERIFY(panel);
        const auto head = s.song().snapshot("main").value();
        Composition changed = head.envelope.score;
        changed.tracks[0].notes[0].pitch += 2;
        edit::RegenScope scope;
        scope.tracks = {changed.tracks[0].id};
        scope.begin = changed.tracks[0].notes[0].start;
        scope.end = scope.begin + 1920;
        auto proposal = edit::makeScopedProposal(head.envelope.score, head.token.str(), changed, scope);
        QVERIFY2(proposal.ok(), proposal.ok() ? "" : proposal.error().message.c_str());
        edit::CandidateDetails details;
        details.tool = "ai.verb.section_edit";
        QVERIFY(panel->flow()->keep(proposal.value(), details, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel->refresh());
        panel->selectRow(0);
        QVERIFY(panel->requestApply());
        QVERIFY2(panel->confirmApply(), qPrintable(panel->statusText()));
        QCoreApplication::processEvents();
        QVERIFY(s.editUnderAnotherWriter());
        panel->selectRow(0);
        QVERIFY(!panel->undoSelected());
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QVERIFY2(missingWords(panel->statusText()).isEmpty(), qPrintable(missingWords(panel->statusText())));
        QVERIFY2(panel->statusText().endsWith("Nothing was changed.") && !panel->statusText().contains("undone"), qPrintable(panel->statusText()));
    }

    // The person is never stuck: Undo takes the refused edit out, the newest stored version is shown, "Save failed" is
    // gone, and the next edit is saved as usual. (An edit of locked music is refused where it is made: MG-3931.)
    void undoTakesItOut() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.editUnderAnotherWriter());
        const QString said = s.doc().storePendingEdits();
        QVERIFY2(missingWords(said).isEmpty(), qPrintable(missingWords(said)));
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QCOMPARE(s.doc().saveBadge().state, ws::BadgeState::Failed);
        QVERIFY(!s.doc().criticalPersistenceAvailable());

        auto* undo = s.w->findChild<QAction*>("actionUndo");
        QVERIFY(undo && undo->isEnabled());
        undo->trigger();
        QCoreApplication::processEvents();
        QVERIFY(!s.doc().hasPendingEdits());
        QCOMPARE(json(s.doc().comp()), json(s.theirs));  // exactly the newest stored version: nothing else was undone
        QCOMPARE(json(s.stored()), json(s.theirs));
        QVERIFY2(s.doc().saveBadge().state != ws::BadgeState::Failed, s.doc().saveBadge().text.c_str());
        QVERIFY(s.doc().criticalPersistenceAvailable());
        QVERIFY(!s.w->retrySaveAction()->isEnabled());

        QVERIFY(s.doc().apply(QStringLiteral("louder"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = 120;
            return okStatus();
        }));
        QString why;
        QVERIFY2(s.doc().flushAutosave(&why), qPrintable(why));
        QCOMPARE(s.stored().tracks[0].notes[0].velocity, 120);
        QCOMPARE(s.stored().title, s.theirs.title);
    }

    // Three quick edits, another writer's version, and Undo as the first click: only the last edit goes, the words name it and
    // the two that stay. The next Undo takes those out, as the words say.
    void firstUndoTakesOnlyTheLast() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.soften());
        QVERIFY(s.doc().apply(QStringLiteral("title"), [](Composition& c) {
            c.title = "New title";
            return okStatus();
        }));
        const std::string two = json(s.doc().comp());
        QVERIFY(s.doc().apply(QStringLiteral("louder"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = 120;
            return okStatus();
        }));
        QVERIFY(s.anotherWriter());
        QVERIFY(s.doc().hasPendingEdits());

        auto* undo = s.w->findChild<QAction*>("actionUndo");
        QVERIFY(undo && undo->isEnabled());
        undo->trigger();
        const QString said = s.w->statusBar()->currentMessage();
        QCoreApplication::processEvents();
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QCOMPARE(json(s.doc().comp()), two);
        for (const char* part : {"Taken back: louder.", "(softer; title)", "were not saved", "still in the window", "Undo takes them out", "Save Recovery Copy"})
            QVERIFY2(said.contains(QLatin1String(part)), qPrintable(said));
        QCOMPARE(s.doc().saveBadge().state, ws::BadgeState::Failed);

        QVERIFY(undo->isEnabled());
        undo->trigger();
        QCoreApplication::processEvents();
        QVERIFY(!s.doc().hasPendingEdits());
        QCOMPARE(json(s.doc().comp()), json(s.theirs));
        QCOMPARE(json(s.stored()), json(s.theirs));
        QVERIFY2(s.doc().saveBadge().state != ws::BadgeState::Failed, s.doc().saveBadge().text.c_str());
    }

    // A variant made while a refused edit is kept isn't written with that edit inside it, and a later edit made on top
    // doesn't cost the person the first one.
    void refusedEditIsNotCarriedIn() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.editUnderAnotherWriter());
        QVERIFY(!s.doc().storePendingEdits().isEmpty());
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));

        evo::Candidate v;
        v.id = "c1-0";
        v.comp = s.doc().comp();
        v.comp.tracks[0].notes[0].pitch += 2;
        VariationBrowser browser(&s.doc());
        browser.setCandidates({v});
        QVERIFY(!browser.useCandidate(0).ok());
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QVERIFY2(missingWords(browser.statusText()).isEmpty(), qPrintable(missingWords(browser.statusText())));

        QVERIFY(s.doc().setAutosaveOptions({100, 2000}).ok() == false);  // needs the edits stored first
        QVERIFY(s.renameAndWaitForTheTimer());
        QCOMPARE(s.doc().saveBadge().state, ws::BadgeState::Failed);
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QCOMPARE(QString::fromStdString(s.doc().comp().title), QStringLiteral("New title"));
        const QString said = s.doc().storePendingEdits();
        QVERIFY2(said.contains("softer") && said.contains("title"), qPrintable(said));
    }

    // Approve: the document still reads the version the result was made on, so only the save attempt inside Approve can tell
    // the person which edit stopped it.
    void approveTriesTheSaveItself() {
        Studio s;
        QVERIFY(s.open());
        const QString token = s.doc().revisionToken();
        Composition result = s.stored();
        result.tracks[0].notes[0].pitch += 2;
        QVERIFY(s.editUnderAnotherWriter());
        QCOMPARE(s.doc().revisionToken(), token);  // the first attempt: refused, the edit is kept
        QString why;
        QVERIFY(!s.doc().approve(result, token, QStringLiteral("approve"), &why));
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QVERIFY2(missingWords(why).isEmpty(), qPrintable(missingWords(why)));
    }

    // The folder refuses the edit for its own sake (a pitch that MIDI doesn't have), and nobody else stored a version. The
    // proposal that this edit stopped is still there, and can be accepted when Undo has taken the edit out.
    void proposalIsAcceptedAfterwards() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.propose());
        s.theirs = s.stored();
        QVERIFY(s.doc().apply(QStringLiteral("softer"), [](Composition& c) {
            lastNote(c).velocity = 41;
            lastNote(c).pitch += 100;
            return okStatus();
        }));
        const auto stopped = s.w->acceptSelectionProposal();
        QVERIFY(!stopped.ok());
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QVERIFY2(QString::fromStdString(stopped.error().message).contains("the proposal is still here"), stopped.error().message.c_str());
        QVERIFY(s.w->hasSelectionProposal());
        s.doc().undo();
        QVERIFY(!s.doc().hasPendingEdits());
        QCOMPARE(json(s.stored()), json(s.theirs));
        const auto st = s.w->acceptSelectionProposal();
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QVERIFY(!s.w->hasSelectionProposal());
        QVERIFY(json(s.stored()) != json(s.theirs));
    }

    // Closing with a kept edit asks. Cancel: the window and the edit stay. Close anyway: the other writer's version stays.
    void closingAsks() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.editUnderAnotherWriter());
        QVERIFY(!s.doc().storePendingEdits().isEmpty());
        int asked = 0, answer = 2;
        s.w->setCloseDecider([&] { ++asked; return answer; });
        QVERIFY(!s.w->close());
        QCOMPARE(asked, 1);
        QVERIFY(s.w->isVisible());
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        answer = 1;
        QVERIFY(s.w->close());
        QCOMPARE(asked, 2);
        auto store = ws::SqliteWorkspaceStore::open((s.dir.filePath("song.mgworkspace") + "/" + ws::kDatabaseFileName).toStdString(), ws::SqliteOptions{});
        QVERIFY(store.ok());
        auto after = ws::WorkspaceService::open(*store.value());
        QVERIFY(after.ok());
        QCOMPARE(json(after.value().snapshot("main").value().envelope.score), json(s.theirs));
    }

    // A full disk: "They are still in the window". The person goes on, another writer stores a version, and the timer's
    // save is refused: every edit is still there. Undo costs nothing while the disk is full, and takes them out later.
    void failedSaveThenRefusedByTheTimer() {
        Studio s;
        QVERIFY(s.open());
        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&s.song().store());
        QVERIFY(sql);
        s.theirs = s.stored();
        QVERIFY(s.soften());
        sql->setStatementHookForTest([](const ws::StatementInfo& i) -> std::optional<Error> {
            if (i.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
            return std::nullopt;
        });
        const QString failed = s.doc().storePendingEdits();
        s.doc().undo();
        const bool stillThere = s.doc().hasPendingEdits();
        sql->setStatementHookForTest({});
        for (const char* part : {"(softer)", "were not saved", "disk is full", "still in the window", "Retry save", "Save Recovery Copy"})
            QVERIFY2(failed.contains(QLatin1String(part)), qPrintable(failed));
        QVERIFY2(!failed.contains("Undo"), qPrintable(failed));
        QVERIFY(stillThere);
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));

        QVERIFY(s.anotherWriter());
        QVERIFY(s.renameAndWaitForTheTimer());
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
        QCOMPARE(QString::fromStdString(s.doc().comp().title), QStringLiteral("New title"));
        const QString said = s.doc().storePendingEdits();
        QVERIFY2(said.contains("softer; title") && said.contains("Undo takes them out"), qPrintable(said));
        s.doc().undo();
        QVERIFY(!s.doc().hasPendingEdits());
        QCOMPARE(json(s.doc().comp()), json(s.theirs));
    }

    // The save is under way when an action waits for it: the words name the edit. The action comes at the moment the save
    // starts, so it is certainly still running.
    void namesAnEditOnItsWay() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.editUnderAnotherWriter());
        QString said;
        QObject here;
        connect(&s.doc(), &StudioDocument::saveStateChanged, &here, [&] {
            if (said.isEmpty() && s.doc().storeInFlight()) said = s.doc().storePendingEdits();
        });
        QTRY_VERIFY_WITH_TIMEOUT(!said.isEmpty(), 10000);
        QVERIFY2(missingWords(said).isEmpty(), qPrintable(missingWords(said)));
        QVERIFY2(s.whyNotKept().isEmpty(), qPrintable(s.whyNotKept()));
    }
};

MG_QTEST_MAIN(test_refused_edit_stays, TestRefusedEditStays)
#include "test_refused_edit_stays.moc"
