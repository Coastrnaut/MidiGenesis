// MG-5370: "Accept the candidate..." on the compare window's A/B page and "Accept part" in the candidate decisions window, in the
// real window, with an active branch that another writer changed after the studio last showed it. The changed places are named and
// asked first (No is the default); a yes counts only for that version. The other writer is a second bridge on the same song. The box
// is the studio's own. Offscreen, songs of the test; no model, no network.
#include "mg_test_main.h"
#include <QApplication>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "ab_audition_panel.h"
#include "candidate_decisions_panel.h"
#include "compare_dock.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/document_bridge.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

const QString kChanged = QStringLiteral("Branch main changed since this window last showed it");
const QString kNoToAccept = QStringLiteral("Not accepted: branch main changed and you said no. Nothing was changed. The studio shows the branch as it is now.");
const QString kNoToPart = QStringLiteral("Not accepted: branch main changed and you said no. Nothing was accepted. The studio shows the branch as it is now.");
const QString kPreviewAgain = QStringLiteral("Branch main has a new version, so the preview was made again. Nothing was accepted.");

// The window with a song (one bass note a bar, 20 bars), a candidate that adds a note in bar 3, and an answer for each box.
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    StudioDocument* doc = nullptr;
    ws::WorkspaceService* song = nullptr;
    orch::StoredCandidate candidate;
    CandidateDecisionsPanel* decisions = nullptr;
    QStringList asked;                             // the text of each question box
    bool noIsDefault = true;                       // in every one of them
    std::function<bool(const QString&)> yes = [](const QString&) { return true; };  // false: Escape
    QTimer boxes;
    QPointer<QMessageBox> pressed;  // the box that was sent Escape; answered once only

    bool start(int storeAfterMs = 0) {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = storeAfterMs;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        doc = w->document();
        doc->setComposition(mgtest::modeSong(), QStringLiteral("song"));
        if (!doc->flushAutosave()) return false;
        song = doc->workspaceService();
        if (!song) return false;
        const auto base = song->snapshot("main");
        if (!base.ok()) return false;
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{"Bass", 43, 2 * mgtest::kModeBar + 960, 240, 90}};
        const auto checked = orch::checkNotePatch(base->envelope.score, orch::IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), patch);
        auto stored = orch::storeIngestedCandidate(*song, ws::processIdGenerator(), ws::processIdGenerator().next<ws::IdKind::Task>().take(),
                                                   orch::CandidateProvenance{"bass_specialist", "offline", "native", false}, base.value(), checked,
                                                   ws::UtcTime{1700000000000});
        if (!stored.ok()) return false;
        candidate = std::move(stored).take();
        QObject::connect(&boxes, &QTimer::timeout, w.get(), [this] {
            const QPointer<QMessageBox> box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box.data() == pressed) return;  // Escape once: on macOS QMessageBox answers it with animateClick, which a second press restarts
            asked << box->text();
            noIsDefault = noIsDefault && box->defaultButton() == box->button(QMessageBox::No);
            const bool answer = yes(box->text());
            if (!box) return;  // it went away with its window
            if (answer) {
                box->button(QMessageBox::Yes)->click();
            } else {
                pressed = box;
                QTest::keyClick(box, Qt::Key_Escape);
            }
        });
        boxes.start(20);
        return true;
    }

    // The other writer stores a version of main.
    bool setPitch(int note, int pitch) {
        auto b = ws::DocumentBridge::attach(*song, "main");
        if (!b.ok()) return false;
        Composition c = b->score();
        c.tracks[0].notes[note].pitch = pitch;
        return b->edit(c, "another writer").ok();
    }
    // The other writer accepts the same candidate, so nothing of it is new any more.
    bool othersAccept() {
        auto b = ws::DocumentBridge::attach(*song, "main");
        if (!b.ok()) return false;
        orch::AcceptanceSelection whole;
        whole.chords = whole.sections = true;
        auto p = orch::previewSelection(*song, "main", candidate.record.candidateRevision.str(), candidate.record.candidateHash, whole);
        return p.ok() && orch::acceptSelection(b.value(), p.value(), p->previewHash, "another writer").ok();
    }
    bool ownEdit(int note, int pitch) {
        return doc->apply("mine", [note, pitch](Composition& c) {
            c.tracks[0].notes[note].pitch = pitch;
            return okStatus();
        });
    }

    // A/B page.
    bool openPair() { return w->studioShell()->compareDock()->openCandidate(QString::fromStdString(candidate.recordHash)); }
    QString accept() {
        auto* page = w->studioShell()->compareDock()->abPanel();
        page->requestAccept();
        return page->outcomeText();
    }
    // Decisions window: bar 3 of the bass.
    bool preview() {
        if (!decisions) decisions = w->openCandidateDecisions();
        return decisions && decisions->selectRow(0) && decisions->setTrackChecked("Bass", true) && (decisions->setBars(3, 3), true) &&
               decisions->previewSelected() && decisions->previewSafe();
    }
    bool acceptPart() { return decisions->acceptPreviewed(); }

    int pitch(int note) const {  // of the notes on the first beat of each bar, in main as it is stored
        const auto notes = song->snapshot("main")->envelope.score.tracks[0].notes;
        for (const Note& n : notes)
            if (n.start == note * mgtest::kModeBar) return n.pitch;
        return -1;
    }
    int shown(int note) const {
        for (const Note& n : doc->comp().tracks[0].notes)
            if (n.start == note * mgtest::kModeBar) return n.pitch;
        return -1;
    }
    bool hasPart() const {  // the candidate's note is in main
        const auto notes = song->snapshot("main")->envelope.score.tracks[0].notes;
        return std::any_of(notes.begin(), notes.end(), [](const Note& n) { return n.start == 2 * mgtest::kModeBar + 960 && n.pitch == 43; });
    }
    std::string head() const { return song->snapshot("main")->token.str(); }
    std::size_t versions() const { return song->graph().take().size(); }
};

}  // namespace

class TestMg5370AcceptsChangedBranch : public QObject {
    Q_OBJECT
private slots:
    // Story 1: the place stands above today's question before anything is stored; a yes keeps both changes, in one new version.
    void acceptNamesTheChange() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.openPair());
        QVERIFY(s.setPitch(7, 47));
        const std::string theirs = s.head();
        const std::size_t versions = s.versions();
        std::string whenAsked;
        s.yes = [&](const QString&) {
            whenAsked = s.head();
            return true;
        };
        const QString said = s.accept();
        QCOMPARE(s.asked.size(), 1);
        QVERIFY2(s.asked[0].startsWith(kChanged) && s.asked[0].contains("(Bass) bar 8, 1 change") &&
                     s.asked[0].contains("Your yes is for this version of the branch only.") && s.asked[0].contains("Accept candidate") &&
                     s.asked[0].contains("(side B) into main?"),
                 qPrintable(s.asked[0]));
        QVERIFY(s.noIsDefault);
        QCOMPARE(whenAsked, theirs);
        QVERIFY2(said.contains("accepted as version"), qPrintable(said));
        QCOMPARE(s.versions(), versions + 1);
        QVERIFY(s.hasPart());
        QCOMPARE(s.pitch(7), 47);
        QCOMPARE(s.shown(7), 47);
    }

    // Story 1: No (Escape) stores nothing; the studio shows the branch as it is now, so the next press names no change.
    void acceptNoKeepsTheBranch() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.openPair());
        QVERIFY(s.setPitch(7, 47));
        const std::string mainWas = s.head();
        const std::size_t versions = s.versions();
        s.yes = [](const QString&) { return false; };
        QCOMPARE(s.accept(), kNoToAccept);
        QCOMPARE(s.asked.size(), 1);
        QVERIFY(s.noIsDefault);
        QCOMPARE(s.head(), mainWas);
        QCOMPARE(s.versions(), versions);
        QCOMPARE(s.shown(7), 47);
        s.yes = [](const QString&) { return true; };
        const QString said = s.accept();
        QCOMPARE(s.asked.size(), 2);
        QVERIFY2(!s.asked[1].contains("changed since") && s.asked[1].startsWith("Accept candidate"), qPrintable(s.asked[1]));
        QVERIFY2(said.contains("accepted as version"), qPrintable(said));
        QVERIFY(s.hasPart());
    }

    // Story 3: the branch changes while the question is open. The yes doesn't count for it: asked again, with the newer place only.
    void acceptAsksAgain() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.openPair());
        QVERIFY(s.setPitch(7, 47));
        bool stored = false;
        std::string theirs, whenAsked;
        s.yes = [&](const QString&) {
            if (s.asked.size() == 1) {
                stored = s.setPitch(9, 48);
                theirs = s.head();
            } else {
                whenAsked = s.head();
            }
            return true;
        };
        const QString said = s.accept();
        QVERIFY(stored);
        QCOMPARE(s.asked.size(), 2);
        QCOMPARE(whenAsked, theirs);  // nothing was stored in between
        QVERIFY2(s.asked[1].contains("(Bass) bar 10, 1 change") && !s.asked[1].contains("bar 8"), qPrintable(s.asked[1]));
        QVERIFY2(said.contains("accepted as version"), qPrintable(said));
        QCOMPARE(s.pitch(7), 47);
        QCOMPARE(s.pitch(9), 48);
        QVERIFY(s.hasPart());
    }

    // Story 4: an unchanged branch, and one with new versions but the same content: today's one question with today's words.
    void acceptAsksNothingMore() {
        for (const bool sameContent : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.openPair());
            if (sameContent) {
                const int was = s.pitch(7);
                QVERIFY(s.setPitch(7, was + 3));
                QVERIFY(s.setPitch(7, was));
            }
            const QString said = s.accept();
            QCOMPARE(s.asked.size(), 1);
            QVERIFY2(s.asked[0].startsWith("Accept candidate"), qPrintable(s.asked[0]));
            QVERIFY2(said.contains("accepted as version"), qPrintable(said));
            QVERIFY(s.hasPart());
        }
    }

    // Story 2: today nothing is asked here. The place is named before anything is stored; a yes keeps both changes.
    void partNamesTheChange() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.setPitch(7, 47));
        QVERIFY(s.preview());
        const std::string theirs = s.head();
        const std::size_t versions = s.versions();
        std::string whenAsked;
        s.yes = [&](const QString&) {
            whenAsked = s.head();
            return true;
        };
        QVERIFY2(s.acceptPart(), qPrintable(s.decisions->statusText()));
        QCOMPARE(s.asked.size(), 1);
        QVERIFY2(s.asked[0].startsWith(kChanged) && s.asked[0].contains("(Bass) bar 8, 1 change") &&
                     s.asked[0].contains("Your yes is for this version of the branch only.") && s.asked[0].endsWith("Accept the part anyway?"),
                 qPrintable(s.asked[0]));
        QVERIFY(s.noIsDefault);
        QCOMPARE(whenAsked, theirs);
        QCOMPARE(s.versions(), versions + 1);
        QVERIFY(s.hasPart());
        QCOMPARE(s.pitch(7), 47);
        QCOMPARE(s.shown(7), 47);
    }

    // Story 2: No (Escape) stores nothing; the studio shows the branch as it is now. The preview stays, so the next press stores it.
    void partNoKeepsTheBranch() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.setPitch(7, 47));
        QVERIFY(s.preview());
        const std::string mainWas = s.head();
        const std::size_t versions = s.versions();
        s.yes = [](const QString&) { return false; };
        QVERIFY(!s.acceptPart());
        QCOMPARE(s.asked.size(), 1);
        QVERIFY(s.noIsDefault);
        QCOMPARE(s.decisions->statusText(), kNoToPart);
        QCOMPARE(s.head(), mainWas);
        QCOMPARE(s.versions(), versions);
        QCOMPARE(s.shown(7), 47);
        QVERIFY2(s.acceptPart(), qPrintable(s.decisions->statusText()));
        QCOMPARE(s.asked.size(), 1);
        QVERIFY(s.hasPart());
    }

    // Story 3: as for the candidate, the newer change is asked in its turn.
    void partAsksAgain() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.setPitch(7, 47));
        QVERIFY(s.preview());
        bool stored = false;
        std::string theirs, whenAsked;
        s.yes = [&](const QString&) {
            if (s.asked.size() == 1) {
                stored = s.setPitch(9, 48);
                theirs = s.head();
            } else {
                whenAsked = s.head();
            }
            return true;
        };
        QVERIFY2(s.acceptPart(), qPrintable(s.decisions->statusText()));
        QVERIFY(stored);
        QCOMPARE(s.asked.size(), 2);
        QCOMPARE(whenAsked, theirs);
        QVERIFY2(s.asked[1].contains("(Bass) bar 10, 1 change") && !s.asked[1].contains("bar 8"), qPrintable(s.asked[1]));
        QCOMPARE(s.pitch(7), 47);
        QCOMPARE(s.pitch(9), 48);
        QVERIFY(s.hasPart());
    }

    // Story 3: the branch changes between Preview part and Accept part. Another place: named and asked, not refused. New versions with
    // the same content: stored without a question.
    void partAfterPreview() {
        for (const bool sameContent : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.preview());
            const int was = s.pitch(7);
            QVERIFY(s.setPitch(7, 47));
            if (sameContent) QVERIFY(s.setPitch(7, was));
            QVERIFY2(s.acceptPart(), qPrintable(s.decisions->statusText()));
            QCOMPARE(s.asked.size(), sameContent ? 0 : 1);
            if (!sameContent) QVERIFY2(s.asked[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.asked[0]));
            QCOMPARE(s.pitch(7), sameContent ? was : 47);
            QVERIFY(s.hasPart());
        }
    }

    // Story 3: the newer version already has the part, so the branch is exactly what the preview promised (the same result, but
    // nothing is left to take). Nothing is stored or asked; the window shows the new preview and says so.
    void partPreviewMadeAgain() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.preview());
        QVERIFY(s.othersAccept());
        const std::string theirs = s.head();
        QVERIFY(!s.acceptPart());
        QCOMPARE(s.asked.size(), 0);
        QCOMPARE(s.head(), theirs);
        QVERIFY2(s.decisions->statusText().startsWith(kPreviewAgain), qPrintable(s.decisions->statusText()));
        QVERIFY(!s.decisions->previewSafe());
        QVERIFY2(s.decisions->detailText().contains("Not safe"), qPrintable(s.decisions->detailText()));
    }

    // The same while the question about another change is open: the yes comes, but the other writer has taken the part meanwhile. No
    // second question for a part that can't be stored any more.
    void partTakenDuringTheQuestion() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.setPitch(7, 47));
        QVERIFY(s.preview());
        bool taken = false;
        std::string theirs;
        s.yes = [&](const QString&) {
            if (s.asked.size() == 1) {
                taken = s.othersAccept();
                theirs = s.head();
            }
            return true;
        };
        QVERIFY(!s.acceptPart());
        QVERIFY(taken && s.hasPart());
        QCOMPARE(s.asked.size(), 1);
        QCOMPARE(s.head(), theirs);
        QVERIFY2(s.decisions->statusText().startsWith(kPreviewAgain), qPrintable(s.decisions->statusText()));
        QVERIFY(!s.decisions->previewSafe());
    }

    // Another branch is opened, or the decisions window is closed, while the question is open: the yes stores nothing.
    void partQuestionInterrupted() {
        for (const bool closed : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.song->createBranch("other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
            QVERIFY(s.setPitch(7, 47));
            QVERIFY(s.preview());
            const std::string mainWas = s.head(), otherWas = s.song->snapshot("other")->token.str();
            const QPointer<CandidateDecisionsPanel> panel(s.decisions);
            bool switched = false;
            s.yes = [&](const QString&) {
                if (closed) delete panel->window();
                else switched = s.doc->switchBranch("other");
                return true;
            };
            QVERIFY(!s.acceptPart());
            QCOMPARE(s.asked.size(), 1);
            QCOMPARE(panel.isNull(), closed);
            QCOMPARE(switched, !closed);
            if (panel) QCOMPARE(panel->statusText(), QString("Another song or branch was opened meanwhile. Nothing was accepted."));
            QCOMPARE(s.head(), mainWas);
            QCOMPARE(s.song->snapshot("other")->token.str(), otherWas);
        }
    }

    // Story 4: the same for a part: no question at all.
    void partAsksNothingMore() {
        for (const bool sameContent : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            if (sameContent) {
                const int was = s.pitch(7);
                QVERIFY(s.setPitch(7, was + 3));
                QVERIFY(s.setPitch(7, was));
            }
            QVERIFY(s.preview());
            QVERIFY2(s.acceptPart(), qPrintable(s.decisions->statusText()));
            QCOMPARE(s.asked.size(), 0);
            QVERIFY(s.hasPart());
        }
    }

    // An own edit is never named as a change, whether it waits or was stored after the preview. A part is then previewed again, and
    // the person looks at it before it is stored.
    void ownEditIsNeverNamed() {
        for (const bool waits : {false, true}) {
            {
                Studio s;
                QVERIFY(s.start(waits ? 600000 : 0));
                QVERIFY(s.openPair());
                QVERIFY(s.ownEdit(7, 47));
                QCOMPARE(s.doc->hasPendingEdits(), waits);
                const QString said = s.accept();
                QCOMPARE(s.asked.size(), 1);
                QVERIFY2(s.asked[0].startsWith("Accept candidate"), qPrintable(s.asked[0]));
                QVERIFY2(said.contains("accepted as version"), qPrintable(said));
                QCOMPARE(s.pitch(7), 47);
                QVERIFY(s.hasPart());
            }
            Studio s;
            QVERIFY(s.start(waits ? 600000 : 0));
            QVERIFY(s.preview());
            QVERIFY(s.ownEdit(7, 47));
            QCOMPARE(s.doc->hasPendingEdits(), waits);
            QVERIFY(!s.acceptPart());
            QVERIFY2(s.decisions->statusText().startsWith(kPreviewAgain), qPrintable(s.decisions->statusText()));
            QVERIFY(!s.hasPart());
            QCOMPARE(s.pitch(7), 47);
            QVERIFY(s.decisions->previewSafe());
            QVERIFY2(s.acceptPart(), qPrintable(s.decisions->statusText()));
            QCOMPARE(s.asked.size(), 0);
            QCOMPARE(s.pitch(7), 47);
            QVERIFY(s.hasPart());
        }
    }
};

MG_QTEST_MAIN(test_mg5370_accepts_changed_branch, TestMg5370AcceptsChangedBranch)
#include "test_mg5370_accepts_changed_branch.moc"
