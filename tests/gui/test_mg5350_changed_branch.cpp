// MG-5350: Merge from branch and Promote candidate in the real window with an active branch that another writer changed after the
// window last showed it. The changed places are named and asked first (No is the default); a yes counts only for that version. The
// other writer is a second bridge on the same song. The boxes are the studio's own. Offscreen, songs of the test; no model, no network.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "merge_dialog.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {

const QString kChanged = QStringLiteral("Branch main changed since this window last showed it");

// The other writer stores a version of `branch`.
bool setPitch(ws::WorkspaceService& song, const char* branch, int note, int pitch) {
    auto b = ws::DocumentBridge::attach(song, branch);
    if (!b.ok()) return false;
    Composition c = b->score();
    c.tracks[0].notes[note].pitch = pitch;
    return b->edit(c, "another writer").ok();
}
int pitchIn(ws::WorkspaceService& song, const char* branch, int note) { return song.snapshot(branch)->envelope.score.tracks[0].notes[note].pitch; }
std::string tokenOf(ws::WorkspaceService& song, const char* branch) { return song.snapshot(branch)->token.str(); }

// The window with a song (one bass note a bar, 20 bars), the branch "alt" that changed the note of bar 3, and an answer for each box.
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    StudioDocument* doc = nullptr;
    ws::WorkspaceService* song = nullptr;
    QString candidate;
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
        if (!song || !song->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok()) return false;
        if (!setPitch(*song, "alt", 2, 50)) return false;
        QObject::connect(&boxes, &QTimer::timeout, w.get(), [this] {
            QWidget* front = QApplication::activeModalWidget();
            if (auto* pick = qobject_cast<QInputDialog*>(front)) {  // Promote candidate: the candidate, then the way
                const QString stage = QStringLiteral("Stage into the active branch");
                if (pick->comboBoxItems().contains(stage)) pick->setTextValue(stage);
                pick->accept();
                return;
            }
            auto* box = qobject_cast<QMessageBox*>(front);
            if (!box || box == pressed) return;  // Escape once: on macOS QMessageBox answers it with animateClick, which a second press restarts
            asked << box->text();
            noIsDefault = noIsDefault && box->defaultButton() == box->button(QMessageBox::No);
            if (yes(box->text())) {
                box->button(QMessageBox::Yes)->click();
            } else {
                pressed = box;
                QTest::keyClick(box, Qt::Key_Escape);
            }
        });
        boxes.start(20);
        return true;
    }
    // A candidate of an assistant on main as it is now: the note of bar 3.
    bool saveCandidate() {
        auto head = song->snapshot("main");
        if (!head.ok()) return false;
        Composition c = head->envelope.score;
        c.tracks[0].notes[2].pitch = 50;
        auto saved = ws::saveCandidate(*song, head.value(), "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "darker bass", "",
                                       ws::ProviderRef{"stand-in", "none"});
        if (!saved.ok()) return false;
        candidate = QString::fromStdString(saved->revision.str());
        return true;
    }
    bool stage() { return w->promoteCandidateInteractive(candidate, QStringLiteral("stage")); }
    QString status() const { return w->statusBar()->currentMessage(); }
    int shown(int note) const { return doc->comp().tracks[0].notes[note].pitch; }
    std::size_t versions() const { return song->graph().take().size(); }
};

// The row of `note` in the merge window, or -1.
int rowOf(const MergeDialog& dlg, StableId note) {
    const auto rows = ws::conflictRows(*dlg.staged());
    for (std::size_t r = 0; r < rows.size(); ++r)
        if (rows[r].key == "note:" + std::to_string(note)) return static_cast<int>(r);
    return -1;
}
int choiceIn(const MergeDialog& dlg, int row) {
    auto* box = qobject_cast<QComboBox*>(dlg.table()->cellWidget(row, 5));
    return box ? box->currentData().toInt() : -1;
}

}  // namespace

class TestMg5350ChangedBranch : public QObject {
    Q_OBJECT
private slots:
    // Story 1, by the menu command: the place is named before anything is stored; a yes keeps both changes.
    void mergeNamesTheChange() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string theirs = tokenOf(*s.song, "main");
        std::string whenAsked;
        s.yes = [&](const QString&) {
            whenAsked = tokenOf(*s.song, "main");
            return true;
        };
        bool opened = false;
        QTimer::singleShot(0, s.w.get(), [&] {
            auto* dlg = qobject_cast<MergeDialog*>(QApplication::activeModalWidget());
            if (!dlg) return;
            opened = true;
            dlg->sourceBox()->setCurrentText("alt");
            dlg->prepareButton()->click();
            dlg->mergeButton()->click();
            if (dlg->isVisible()) dlg->reject();
        });
        auto* command = s.w->findChild<QAction*>("actionMergeFromBranch");
        QVERIFY(command);
        command->trigger();
        QVERIFY(opened);
        QCOMPARE(s.asked.size(), 1);
        QVERIFY2(s.asked[0].startsWith(kChanged) && s.asked[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.asked[0]));
        QVERIFY(s.noIsDefault);
        QCOMPARE(whenAsked, theirs);
        QVERIFY2(s.status().startsWith("Merged into main."), qPrintable(s.status()));
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        QCOMPARE(s.shown(7), 47);
    }

    // Story 1: No (Escape) stores nothing; the studio shows the branch as it is now, so the next press doesn't ask.
    void mergeNoKeepsTheBranch() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string mainWas = tokenOf(*s.song, "main"), altWas = tokenOf(*s.song, "alt");
        const std::size_t versions = s.versions();
        MergeDialog dlg(s.doc, 0, s.w.get());
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        s.yes = [](const QString&) { return false; };
        QVERIFY(!dlg.mergeNow());
        QCOMPARE(s.asked.size(), 1);
        QVERIFY(s.noIsDefault);
        QCOMPARE(tokenOf(*s.song, "main"), mainWas);
        QCOMPARE(tokenOf(*s.song, "alt"), altWas);
        QCOMPARE(s.versions(), versions);
        QCOMPARE(dlg.statusText(), QStringLiteral("Not merged: branch main changed and you said no. Nothing was merged. The studio shows the branch as it is now."));
        QCOMPARE(s.shown(7), 47);
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
        QCOMPARE(s.asked.size(), 1);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
    }

    // Story 3: the branch changes while the question is open. The yes doesn't count for it: asked again, with the newer place only.
    void mergeAsksAgain() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        MergeDialog dlg(s.doc, 0, s.w.get());
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        bool stored = false;
        std::string theirs, whenAsked;
        s.yes = [&](const QString&) {
            if (s.asked.size() == 1) {
                stored = setPitch(*s.song, "main", 9, 48);
                theirs = tokenOf(*s.song, "main");
            } else {
                whenAsked = tokenOf(*s.song, "main");
            }
            return true;
        };
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
        QVERIFY(stored);
        QCOMPARE(s.asked.size(), 2);
        QCOMPARE(whenAsked, theirs);  // nothing was stored in between
        QVERIFY2(s.asked[1].contains("(Bass) bar 10, 1 change") && !s.asked[1].contains("bar 8"), qPrintable(s.asked[1]));
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 9), 48);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
    }

    // Story 3: the branch changes between Prepare merge and Merge: named and asked, not refused.
    void mergeAfterPrepare() {
        Studio s;
        QVERIFY(s.start());
        MergeDialog dlg(s.doc, 0, s.w.get());
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
        QCOMPARE(s.asked.size(), 1);
        QVERIFY2(s.asked[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.asked[0]));
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
    }

    // Story 3: the newer change brings a new conflict. Nothing is stored before the person has seen the new row; the choice made
    // for the other row is kept, and the newer place is asked at the next press.
    void mergeShowsNewRows() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(setPitch(*s.song, "alt", 9, 60));
        QVERIFY(s.doc->apply("mine", [](Composition& c) {  // a conflict in bar 3 from the start
            c.tracks[0].notes[2].pitch = 45;
            return okStatus();
        }));
        QVERIFY(s.doc->flushAutosave());
        const StableId third = s.doc->comp().tracks[0].notes[2].id, tenth = s.doc->comp().tracks[0].notes[9].id;
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        MergeDialog dlg(s.doc, 0, s.w.get());
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        QCOMPARE(dlg.table()->rowCount(), 1);
        QVERIFY(dlg.setChoice(0, ws::ConflictChoice::TakeIncoming));
        bool stored = false;
        s.yes = [&](const QString&) {
            if (s.asked.size() == 1) stored = setPitch(*s.song, "main", 9, 48);
            return true;
        };
        QVERIFY(!dlg.mergeNow());
        QVERIFY(stored);
        QCOMPARE(s.asked.size(), 1);
        QCOMPARE(pitchIn(*s.song, "main", 2), 45);
        QVERIFY2(dlg.statusText().startsWith("Branch main has a new version, so the merge was prepared again. Nothing was merged: look at it, then press Merge."),
                 qPrintable(dlg.statusText()));
        QCOMPARE(dlg.table()->rowCount(), 2);
        QVERIFY(rowOf(dlg, third) >= 0 && rowOf(dlg, tenth) >= 0);
        QCOMPARE(choiceIn(dlg, rowOf(dlg, third)), static_cast<int>(ws::ConflictChoice::TakeIncoming));
        QCOMPARE(choiceIn(dlg, rowOf(dlg, tenth)), static_cast<int>(ws::ConflictChoice::KeepCurrent));
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
        QCOMPARE(s.asked.size(), 2);
        QVERIFY2(s.asked[1].contains("(Bass) bar 10, 1 change") && !s.asked[1].contains("bar 8"), qPrintable(s.asked[1]));
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 9), 48);
    }

    // Story 3: both branches changed after Prepare, and the source changed the prepared note once more. The list of changes names
    // the same note, but not the value that the person prepared: nothing is stored or asked before they have looked at it.
    void mergeShowsNewValues() {
        Studio s;
        QVERIFY(s.start());
        MergeDialog dlg(s.doc, 0, s.w.get());
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        const auto prepared = dlg.staged()->applied;
        const int was = pitchIn(*s.song, "main", 2);
        QVERIFY(setPitch(*s.song, "alt", 2, 52));
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string theirs = tokenOf(*s.song, "main");
        QVERIFY2(!dlg.mergeNow(), qPrintable(dlg.statusText()));
        QCOMPARE(s.asked.size(), 0);
        QCOMPARE(tokenOf(*s.song, "main"), theirs);
        QCOMPARE(pitchIn(*s.song, "main", 2), was);
        QVERIFY(dlg.staged()->applied == prepared);  // the names alone don't tell the two apart
        QVERIFY2(dlg.statusText().startsWith("Branch main has a new version, so the merge was prepared again. Nothing was merged: look at it, then press Merge."),
                 qPrintable(dlg.statusText()));
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
        QCOMPARE(s.asked.size(), 1);
        QVERIFY2(s.asked[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.asked[0]));
        QCOMPARE(pitchIn(*s.song, "main", 2), 52);
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
    }

    // Story 3: the studio itself follows the other writer's version while the merge window is open. The person prepared before it,
    // so it is named all the same, also when they press Prepare once more.
    void mergeNamesAFollowedChange() {
        for (const bool prepareTwice : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            MergeDialog dlg(s.doc, 0, s.w.get());
            dlg.sourceBox()->setCurrentText("alt");
            QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
            QVERIFY(setPitch(*s.song, "main", 7, 47));
            QVERIFY(s.doc->followCommittedHead());
            QCOMPARE(s.shown(7), 47);
            if (prepareTwice) QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
            QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
            QCOMPARE(s.asked.size(), 1);
            QVERIFY2(s.asked[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.asked[0]));
            QVERIFY(s.noIsDefault);
            QCOMPARE(pitchIn(*s.song, "main", 7), 47);
            QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        }
    }

    // Story 4: an unchanged branch, and one with new versions but the same content: no question.
    void mergeAsksNothing() {
        for (const bool sameContent : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            if (sameContent) {
                const int was = pitchIn(*s.song, "main", 7);
                QVERIFY(setPitch(*s.song, "main", 7, was + 3));
                QVERIFY(setPitch(*s.song, "main", 7, was));
            }
            MergeDialog dlg(s.doc, 0, s.w.get());
            dlg.sourceBox()->setCurrentText("alt");
            QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
            QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
            QCOMPARE(s.asked.size(), 0);
            QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        }
    }

    // An edit of the person that isn't stored yet, for both commands: it is stored first and never named as a change. With another
    // writer's version it can't be stored; then nothing is merged or promoted, no question comes and the edit stays.
    void ownEditIsStoredFirst() {
        for (const bool candidate : {false, true}) {
            for (const bool otherWriter : {false, true}) {
                const QString at = QStringLiteral("candidate %1, other writer %2: ").arg(candidate).arg(otherWriter);
                Studio s;
                QVERIFY(s.start(600000));
                if (candidate) QVERIFY(s.saveCandidate());
                QVERIFY(s.doc->apply("mine", [](Composition& c) {
                    c.tracks[0].notes[7].pitch = 47;
                    return okStatus();
                }));
                QVERIFY(s.doc->hasPendingEdits());
                if (otherWriter) QVERIFY(setPitch(*s.song, "main", 9, 48));
                const std::string mainWas = tokenOf(*s.song, "main");
                bool done = false;
                QString said;
                if (candidate) {
                    done = s.stage();
                    said = s.status();
                } else {
                    MergeDialog dlg(s.doc, 0, s.w.get());
                    dlg.sourceBox()->setCurrentText("alt");
                    QVERIFY2(dlg.prepare(), qPrintable(at + dlg.statusText()));
                    done = dlg.mergeNow();
                    said = dlg.statusText();
                }
                QVERIFY2(done != otherWriter, qPrintable(at + said));
                QVERIFY2(s.asked.isEmpty(), qPrintable(at + s.asked.join(QLatin1Char('|'))));
                QCOMPARE(s.shown(7), 47);
                if (otherWriter) {
                    QVERIFY2(said.startsWith(candidate ? "Not accepted (" : "Not merged ("), qPrintable(at + said));
                    QCOMPARE(tokenOf(*s.song, "main"), mainWas);
                    QVERIFY(s.doc->hasPendingEdits());
                } else {
                    QCOMPARE(pitchIn(*s.song, "main", 7), 47);
                    QCOMPARE(pitchIn(*s.song, "main", 2), 50);
                }
            }
        }
    }

    // Story 2, by the person's way through the lists: one question with the changed place and today's words; a yes keeps both changes.
    void candidateNamesTheChange() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.saveCandidate());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string theirs = tokenOf(*s.song, "main");
        std::string whenAsked;
        s.yes = [&](const QString&) {
            whenAsked = tokenOf(*s.song, "main");
            return true;
        };
        QVERIFY2(s.w->promoteCandidateInteractive(), qPrintable(s.status()));
        QCOMPARE(s.asked.size(), 1);
        QVERIFY2(s.asked[0].startsWith(kChanged) && s.asked[0].contains("(Bass) bar 8, 1 change") &&
                     s.asked[0].contains("Changes taken from the candidate: 1.") && s.asked[0].contains("Accept them into branch main?"),
                 qPrintable(s.asked[0]));
        QVERIFY(s.noIsDefault);
        QCOMPARE(whenAsked, theirs);
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        QCOMPARE(s.shown(7), 47);
    }

    // Story 2: No (Escape) stores nothing; the window shows the branch as it is now, so the next time nothing is named.
    void candidateNoKeepsTheBranch() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.saveCandidate());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        const std::string mainWas = tokenOf(*s.song, "main");
        const std::size_t versions = s.versions();
        s.yes = [](const QString&) { return false; };
        QVERIFY(!s.stage());
        QCOMPARE(s.asked.size(), 1);
        QVERIFY(s.noIsDefault);
        QCOMPARE(tokenOf(*s.song, "main"), mainWas);
        QCOMPARE(s.versions(), versions);
        QCOMPARE(s.status(), QStringLiteral("Not promoted: branch main changed and you said no. Nothing was promoted. The window shows the branch as it is now."));
        QCOMPARE(s.shown(7), 47);
        QVERIFY2(s.stage(), qPrintable(s.status()));
        QCOMPARE(s.asked.size(), 1);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
    }

    // Story 3: the branch changes while the question is open.
    void candidateAsksAgain() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.saveCandidate());
        QVERIFY(setPitch(*s.song, "main", 7, 47));
        bool stored = false;
        std::string theirs, whenAsked;
        s.yes = [&](const QString&) {
            if (s.asked.size() == 1) {
                stored = setPitch(*s.song, "main", 9, 48);
                theirs = tokenOf(*s.song, "main");
            } else {
                whenAsked = tokenOf(*s.song, "main");
            }
            return true;
        };
        QVERIFY2(s.stage(), qPrintable(s.status()));
        QVERIFY(stored);
        QCOMPARE(s.asked.size(), 2);
        QCOMPARE(whenAsked, theirs);
        QVERIFY2(s.asked[1].contains("(Bass) bar 10, 1 change") && !s.asked[1].contains("bar 8"), qPrintable(s.asked[1]));
        QCOMPARE(pitchIn(*s.song, "main", 7), 47);
        QCOMPARE(pitchIn(*s.song, "main", 9), 48);
        QCOMPARE(pitchIn(*s.song, "main", 2), 50);
    }

    // Story 4: the same for a candidate.
    void candidateAsksNothing() {
        for (const bool sameContent : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.saveCandidate());
            if (sameContent) {
                const int was = pitchIn(*s.song, "main", 7);
                QVERIFY(setPitch(*s.song, "main", 7, was + 3));
                QVERIFY(setPitch(*s.song, "main", 7, was));
            }
            QVERIFY2(s.stage(), qPrintable(s.status()));
            QCOMPARE(s.asked.size(), 0);
            QCOMPARE(pitchIn(*s.song, "main", 2), 50);
        }
    }
};

MG_QTEST_MAIN(test_mg5350_changed_branch, TestMg5350ChangedBranch)
#include "test_mg5350_changed_branch.moc"
