// MG-5379 (specs/5379-mg-5379-promote-window-shows-changes-and-conflicts): Promote candidate in the real window. Before the choice the
// person reads the changed notes and the conflicts with the active branch; the texts here are written down by hand. The boxes are the
// studio's own and are answered by keys and clicks. Another writer is a second bridge on the same song. Offscreen; no model, no network.
#include "mg_test_main.h"
#include <QApplication>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>
#include <memory>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {

const QString kChange = QStringLiteral("Bass: bar 3, beat 1, length 2 quarter notes -> bar 3, beat 1, length 2 quarter notes (changed: pitch)");
const QString kOneNote = QStringLiteral("Notes that the candidate changes: 1\n") + kChange;
const QString kNone = QStringLiteral("\n\nNo conflicts with branch main.");
const QString kBoth = QStringLiteral("\n\nConflicts with branch main: 1\nNote in Bass, bar 3, beat 1: Changed differently on both branches since they split.");

using Edit = std::function<void(Composition&)>;
Edit pitch(int note, int value) {
    return [=](Composition& c) { c.tracks[0].notes[note].pitch = value; };
}

// The window with a song (one bass note of two quarter notes a bar, 20 bars); each promote window is answered by `onList`.
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    ws::WorkspaceService* song = nullptr;
    ws::SavedCandidate candidate;
    QStringList lists, heads, asked;
    std::function<void(QDialog&)> onList;
    int debounceMs = 0;
    bool answering = false;  // the timer goes on when an answer lets events run
    QTimer boxes;

    bool start() {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = debounceMs;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        w->document()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
        if (!w->document()->flushAutosave()) return false;
        song = w->document()->workspaceService();
        QObject::connect(&boxes, &QTimer::timeout, w.get(), [this] {
            if (answering) return;
            QWidget* front = QApplication::activeModalWidget();
            if (auto* pick = qobject_cast<QInputDialog*>(front)) return pick->accept();  // the first candidate; no name for an alternative
            if (auto* box = qobject_cast<QMessageBox*>(front)) {
                asked << box->text();
                box->button(QMessageBox::Yes)->click();
                return;
            }
            auto* dialog = qobject_cast<QDialog*>(front);
            if (!dialog) return;
            auto* list = dialog->findChild<QPlainTextEdit*>("promoteChanges");
            lists << (list ? list->toPlainText() : QString());
            auto* about = dialog->findChild<QLabel*>("promoteAbout");
            heads << (about ? about->text() : QString());
            answering = true;
            if (onList) onList(*dialog);
            answering = false;
            if (dialog->isVisible()) dialog->reject();  // a test that forgot to answer must not wait
        });
        boxes.start(20);
        return song != nullptr;
    }
    // A candidate of an assistant on main as it is now.
    bool save(const Edit& change) {
        auto head = song->snapshot("main");
        if (!head.ok()) return false;
        Composition c = head->envelope.score;
        change(c);
        auto saved = ws::saveCandidate(*song, head.value(), "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "darker bass", "",
                                       ws::ProviderRef{"stand-in", "none"});
        if (saved.ok()) candidate = saved.value();
        return saved.ok();
    }
    bool anotherWriter(const Edit& change) {
        auto b = ws::DocumentBridge::attach(*song, "main");
        if (!b.ok()) return false;
        Composition c = b->score();
        change(c);
        return b->edit(c, "another writer").ok();
    }
    bool promote() { return w->promoteCandidateInteractive(); }
    std::string head() const { return song->snapshot("main")->token.str(); }
    int stored(int note) const { return song->snapshot("main")->envelope.score.tracks[0].notes[note].pitch; }
    std::size_t versions() const { return song->graph().take().size(); }
    std::size_t branches() const { return song->branches().value().size(); }
    std::size_t conflictsOfStaging() const {
        const auto staged = ws::stagePromotion(*song, "main", candidate.revision.str(), candidate.hash);
        return staged.ok() ? staged->merge.conflicts.size() : 999;
    }
};

void press(QDialog& dialog, const char* button) { dialog.findChild<QPushButton*>(button)->click(); }

}  // namespace

class TestMg5379PromoteWindow : public QObject {
    Q_OBJECT
private slots:
    // AC-1: the whole text before the choice; the choice then goes on as before.
    void listBeforeTheChoice() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.save([](Composition& c) {
            auto& n = c.tracks[0].notes;
            n[2].pitch = 50;
            n[5].start += 480;
            n[7].duration = 480;
            n.erase(n.begin() + 9);
        }));
        const std::string before = s.head();
        std::string whenShown;
        s.onList = [&](QDialog& dialog) {
            whenShown = s.head();
            press(dialog, "promoteIntoBranch");
        };
        QVERIFY2(s.promote(), qPrintable(s.w->statusBar()->currentMessage()));
        QCOMPARE(s.lists.size(), 1);
        QCOMPARE(s.lists[0], QStringLiteral("Notes that the candidate changes: 4\n") + kChange +
                                 "\nBass: bar 6, beat 1, length 2 quarter notes -> bar 6, beat 2, length 2 quarter notes (changed: start)"
                                 "\nBass: bar 8, beat 1, length 2 quarter notes -> bar 8, beat 1, length 1 quarter note (changed: duration)"
                                 "\nBass: removed note, bar 10, beat 1, length 2 quarter notes" + kNone);
        QVERIFY2(s.heads[0].contains("darker bass"), qPrintable(s.heads[0]));
        QCOMPARE(whenShown, before);
        QCOMPARE(s.stored(2), 50);
    }

    // AC-1: a draft of two versions. The promotion takes both, so the list names both.
    void wholeDraftIsListed() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.save(pitch(2, 50)));
        const auto draft = s.song->snapshot(s.candidate.branch);
        QVERIFY(draft.ok());
        Composition c = draft->envelope.score;
        c.tracks[0].notes[4].pitch = 51;
        ws::ChangeRequest r;
        r.branch = s.candidate.branch;
        r.baseToken = draft->token.str();
        r.proposed = ws::envelopeFromScore(c).value();
        r.kind = ws::ChangeKind::AgentPatch;
        r.reason = "one more note";
        QVERIFY(s.song->commit(r, ws::Actor::agent("bass")).ok());
        s.onList = [](QDialog& dialog) { press(dialog, "promoteIntoBranch"); };
        QVERIFY2(s.promote(), qPrintable(s.w->statusBar()->currentMessage()));
        QCOMPARE(s.lists.size(), 1);
        QCOMPARE(s.lists[0], "Notes that the candidate changes: 2\n" + kChange +
                                 "\nBass: bar 5, beat 1, length 2 quarter notes -> bar 5, beat 1, length 2 quarter notes (changed: pitch)" + kNone);
        QCOMPARE(s.stored(2), 50);
        QCOMPARE(s.stored(4), 51);
    }

    // AC-2: what the window lists is what staging stops at. A rule "both sides changed the note" would miss the first and invent the second.
    void conflictsAreThoseOfStaging() {
        struct Case {
            const char* what;
            Edit mine, theirs;
            QString text;
        };
        const auto chord = [](const char* symbol) {
            return Edit([=](Composition& c) { c.chords[0].symbol = symbol; });
        };
        const Case cases[] = {
            {"a lock on the target only", [](Composition& c) { c.tracks[0].notes[2].locked = true; }, pitch(2, 50),
             kOneNote + "\n\nConflicts with branch main: 1\nNote in Bass, bar 3, beat 1: Locked on the target branch; unlock it there first to take "
                        "the incoming change."},
            {"one change made on both sides", pitch(2, 50), pitch(2, 50), kOneNote + kNone},
            {"a chord changed on both sides", chord("F"), chord("Dm"),
             "Notes that the candidate changes: 0\nOther changes (chords, sections, parts, locks or settings): 1\n\nConflicts with branch main: 1\n"
             "Chord at bar 2, beat 1: Changed differently on both branches since they split."},
            {"a note changed on both sides", pitch(2, 47), pitch(2, 50), kOneNote + kBoth},
        };
        for (const Case& k : cases) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.anotherWriter([](Composition& c) {
                ChordEvent am;
                am.start = 1920;
                am.duration = 1920;
                am.symbol = "Am";
                c.chords.push_back(am);
            }));
            QVERIFY(s.w->document()->followCommittedHead());
            QVERIFY2(s.save(k.theirs), k.what);
            QVERIFY2(s.anotherWriter(k.mine), k.what);
            const std::string before = s.head();
            const std::size_t conflicts = s.conflictsOfStaging();
            s.onList = [](QDialog& dialog) { press(dialog, "promoteIntoBranch"); };
            const bool took = s.promote();
            QCOMPARE(s.lists.size(), 1);
            QCOMPARE(s.lists[0], k.text);
            QCOMPARE(static_cast<std::size_t>(s.lists[0].contains("\nConflicts with branch main: 1")), conflicts);
            if (conflicts) {
                QVERIFY2(!took && s.head() == before && s.asked.isEmpty(), k.what);
            }
        }
    }

    // AC-3
    void uncheckedConflictsAreSaid() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.save(pitch(2, 50)));
        ws::IdGenerator ids;
        QVERIFY(orch::rejectCandidate(*s.song, ids, {s.candidate.revision.str(), s.candidate.hash}, "not this one", ws::Actor::user(),
                                      ws::UtcTime{1700000100000}).ok());
        QVERIFY(!s.promote());
        QCOMPARE(s.lists.size(), 1);
        QCOMPARE(s.lists[0], kOneNote + "\n\nThe conflicts with branch main could not be checked (ws.promote.rejected).");
    }

    // AC-4: from the list and from each button by Tab, Enter chooses nothing; so does Esc.
    void enterAndEscChooseNothing() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.save(pitch(2, 50)));
        const std::string before = s.head();
        const std::size_t versions = s.versions(), branches = s.branches();
        for (const int key : {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Escape})
            for (int tabs = 0; tabs < 4; ++tabs) {
                bool closed = false;
                s.onList = [&](QDialog& dialog) {
                    for (int i = 0; i < tabs; ++i) QTest::keyClick(dialog.focusWidget(), Qt::Key_Tab);
                    QTest::keyClick(dialog.focusWidget(), static_cast<Qt::Key>(key));
                    closed = !dialog.isVisible();
                };
                QVERIFY(!s.promote());
                QVERIFY2(closed, qPrintable(QStringLiteral("key %1 after %2 tabs").arg(key).arg(tabs)));
            }
        QCOMPARE(s.lists.size(), 12);
        QCOMPARE(s.head(), before);
        QCOMPARE(s.versions(), versions);
        QCOMPARE(s.branches(), branches);
        QVERIFY(s.asked.isEmpty());
    }

    // AC-5: the branch moves on while the list is open. The list is made again before anything is stored.
    void branchMovesOn() {
        for (const bool conflict : {true, false}) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.save(pitch(2, 50)));
            bool wrote = false;
            std::string theirs;
            s.onList = [&](QDialog& dialog) {
                if (s.lists.size() == 1) {
                    wrote = s.anotherWriter(conflict ? pitch(2, 47) : pitch(7, 47));
                    theirs = s.head();
                }
                press(dialog, "promoteIntoBranch");
            };
            const bool took = s.promote();
            QVERIFY(wrote);
            QCOMPARE(s.lists.size(), 2);
            QCOMPARE(s.lists[0], kOneNote + kNone);
            QCOMPARE(s.lists[1], kOneNote + (conflict ? kBoth : kNone));
            QVERIFY2(!s.heads[0].contains("changed since") && s.heads[1].contains("Branch main changed since this list was made. This is the new list."),
                     qPrintable(s.heads.join('|')));
            QCOMPARE(took, !conflict);
            if (conflict) {
                QCOMPARE(s.head(), theirs);
                QVERIFY(s.asked.isEmpty());
            } else {  // MG-5350 still names what the other writer changed
                QCOMPARE(s.asked.size(), 1);
                QVERIFY2(s.asked[0].contains("(Bass) bar 8, 1 change"), qPrintable(s.asked[0]));
                QCOMPARE(s.stored(2), 50);
                QCOMPARE(s.stored(7), 47);
            }
        }
    }

    // An older program recorded a merge limited to one bar as if it had taken the whole draft. The promotion brings the rest of that draft
    // version too, which the list can't name: it says that it may be incomplete, and nothing is taken before the person's choice.
    void incompleteListIsSaid() {
        for (const bool stage : {false, true}) {
            Studio s;
            QVERIFY(s.start());
            QVERIFY(s.save([](Composition& c) {
                c.tracks[0].notes[2].pitch = 50;
                c.tracks[0].notes[4].pitch = 51;
            }));
            ws::MergeScope bar3;
            bar3.begin = 3840;
            bar3.end = 5760;
            {
                const auto limited = ws::stageMerge(*s.song, "main", s.candidate.branch, bar3);
                QVERIFY(limited.ok());
                auto old = ws::DocumentBridge::attach(*s.song, "main").take();
                QVERIFY(old.merge(limited->proposed, limited->currentToken, {limited->incomingRevision}, "old program: bar 3 only", limited->target.id).ok());
            }
            QVERIFY(s.w->document()->followCommittedHead());
            QCOMPARE(s.stored(4) == 51, false);
            const auto draft = s.song->snapshot(s.candidate.branch);
            Composition c = draft->envelope.score;
            c.tracks[0].notes[6].pitch = 52;
            ws::ChangeRequest r;
            r.branch = s.candidate.branch;
            r.baseToken = draft->token.str();
            r.proposed = ws::envelopeFromScore(c).value();
            r.kind = ws::ChangeKind::AgentPatch;
            r.reason = "one more note";
            QVERIFY(s.song->commit(r, ws::Actor::agent("bass")).ok());
            const std::string before = s.head();
            s.onList = [&](QDialog& dialog) { press(dialog, stage ? "promoteIntoBranch" : "promoteAsAlternative"); };
            if (!stage) s.onList = nullptr;  // closed without a choice
            QCOMPARE(s.promote(), stage);
            QCOMPARE(s.lists.size(), 1);
            QCOMPARE(s.lists[0], QStringLiteral("Notes that the candidate changes: 1\nBass: bar 7, beat 1, length 2 quarter notes -> bar 7, beat 1, length 2 quarter "
                                                "notes (changed: pitch)\n\nThis list may be incomplete: an older program version took only a part of this draft and "
                                                "didn't record what it left out. The promotion can take that too.") + kNone);
            if (!stage) QCOMPARE(s.head(), before);
            QCOMPARE(s.stored(4) == 51, stage);
            QCOMPARE(s.stored(6) == 52, stage);
        }
    }

    // The person's own unsaved change is stored after the choice, so the list is made again. The new list says why, and after Cancel the
    // status says what was stored. A change by another writer is still named as one, and then nothing of the person's was stored.
    void ownEditsAreSaid() {
        for (const bool own : {true, false}) {
            Studio s;
            s.debounceMs = 2000;  // the change is still unsaved while the first list is open
            QVERIFY(s.start());
            QVERIFY(s.save(pitch(2, 50)));
            if (own) {
                Composition c = s.w->document()->comp();
                pitch(7, 47)(c);
                s.w->document()->setComposition(c, QStringLiteral("own change"));
                QVERIFY(s.stored(7) != 47);
            }
            const std::size_t versions = s.versions();
            s.onList = [&](QDialog& dialog) {
                if (s.lists.size() > 1) return;  // the second list is closed without a choice
                if (!own) QVERIFY(s.anotherWriter(pitch(7, 47)));
                press(dialog, "promoteIntoBranch");
            };
            QVERIFY(!s.promote());
            QCOMPARE(s.lists.size(), 2);
            QCOMPARE(s.stored(7), 47);
            QCOMPARE(s.stored(2) == 50, false);
            QCOMPARE(s.versions(), versions + 1);
            QVERIFY2(s.heads[1].endsWith(own ? "\n\nYour own unsaved changes were saved first, so branch main has a new version. This is the new list."
                                             : "\n\nBranch main changed since this list was made. This is the new list."),
                     qPrintable(s.heads[1]));
            QCOMPARE(s.w->statusBar()->currentMessage(),
                     own ? QStringLiteral("Not promoted. Your own unsaved changes were saved as a new version; nothing else was changed.")
                         : QStringLiteral("Not promoted. Nothing was changed."));
        }
    }

    // AC-6: a long list scrolls, has a name for a screen reader, can be read and left by keyboard; Space presses a button.
    void longListByKeyboard() {
        Studio s;
        QVERIFY(s.start());
        QVERIFY(s.save([](Composition& c) {
            for (Note& n : c.tracks[0].notes) n.pitch += 1;
        }));
        bool readOnly = false, named = false, scrolls = false, moved = false, reached = false;
        s.onList = [&](QDialog& dialog) {
            auto* list = dialog.findChild<QPlainTextEdit*>("promoteChanges");
            dialog.resize(500, 220);
            QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            readOnly = list->isReadOnly();
            named = !list->accessibleName().isEmpty() && dialog.focusWidget() == list;
            scrolls = list->verticalScrollBar()->maximum() > 0;
            QTest::keyClick(list, Qt::Key_End, Qt::ControlModifier);
            moved = list->textCursor().atEnd() && list->verticalScrollBar()->value() > 0;
            for (int i = 0; i < 4 && !reached; ++i) {
                QTest::keyClick(dialog.focusWidget(), Qt::Key_Tab);
                reached = dialog.focusWidget()->objectName() == "promoteIntoBranch";
            }
            if (reached) QTest::keyClick(dialog.focusWidget(), Qt::Key_Space);
        };
        QVERIFY2(s.promote(), qPrintable(s.w->statusBar()->currentMessage()));
        QCOMPARE(s.lists.size(), 1);
        QCOMPARE(s.lists[0].count("\nBass: "), 20);
        QVERIFY(readOnly);
        QVERIFY(named);
        QVERIFY(scrolls);
        QVERIFY(moved);
        QVERIFY(reached);
    }
};

MG_QTEST_MAIN(test_mg5379_promote_window, TestMg5379PromoteWindow)
#include "test_mg5379_promote_window.moc"
