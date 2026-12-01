// MG-552 base journeys: first song, edit, arrangement, compare, restore, resume. Scripted automation of the real
// studio (Studio 2.0 shell) on a real song workspace; not a usability result.
#include <QAbstractItemView>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QInputDialog>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QtTest>
#include <set>

#include "composer_workbench.h"
#include "harness.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "section_edit_panel.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

namespace mg::harness {

namespace {

using shell::FlowState;

// The committed song and token as a second reader sees them (the project lock makes it read-only): proves the state
// is in the workspace database, not only on screen.
struct Stored {
    bool ok = false;
    std::string json;
    QString token;
};
Stored storedSong(Harness& h) {
    Stored s;
    gui::StudioDocument reader;
    if (!reader.attachWorkspace(h.songFolder())) return s;
    s.ok = true;
    s.json = songJson(reader.comp());
    s.token = reader.committedRevisionToken();
    return s;
}

QPushButton* dialogButton(QWidget* dialog, QDialogButtonBox::StandardButton which) {
    for (auto* box : dialog->findChildren<QDialogButtonBox*>())
        if (QPushButton* b = box->button(which)) return b;
    return nullptr;
}

QPushButton* messageButton(QWidget* dialog, QMessageBox::StandardButton which) {
    if (auto* mb = qobject_cast<QMessageBox*>(dialog))
        if (auto* b = qobject_cast<QPushButton*>(mb->button(which))) return b;
    return nullptr;
}

int tabIndex(QTabBar* bar, const QString& text) {
    for (int i = 0; i < bar->count(); ++i)
        if (bar->tabText(i).remove(QLatin1Char('&')) == text) return i;
    return -1;
}

// Number of notes that differ between two songs (by stable ids) and tracks touched.
struct Diff {
    int changedNotes = 0, addedOrRemoved = 0, pitchUpByOne = 0;
    std::set<StableId> tracks;
};
Diff diffSongs(const Composition& a, const Composition& b) {
    Diff d;
    for (const auto& ta : a.tracks) {
        const Track* tb = nullptr;
        for (const auto& t : b.tracks)
            if (t.id == ta.id) tb = &t;
        if (!tb) {
            d.tracks.insert(ta.id);
            ++d.addedOrRemoved;
            continue;
        }
        if (ta.notes.size() != tb->notes.size()) {
            d.tracks.insert(ta.id);
            d.addedOrRemoved += std::abs(static_cast<int>(ta.notes.size()) - static_cast<int>(tb->notes.size()));
        }
        for (const auto& na : ta.notes)
            for (const auto& nb : tb->notes)
                if (na.id == nb.id && !(na == nb)) {
                    ++d.changedNotes;
                    d.tracks.insert(ta.id);
                    if (nb.pitch == na.pitch + 1 && nb.start == na.start && nb.duration == na.duration) ++d.pitchUpByOne;
                }
    }
    return d;
}

void commonOracles(Harness& h, int historyBefore, int expectedNew, const QString& what) {
    const bool committed = h.waitCommitted(5000);
    h.oracle(QStringLiteral("edit stored"), committed && !h.doc()->hasPendingEdits(), QStringLiteral("no pending edit after the debounce"));
    const int after = static_cast<int>(h.doc()->historyEntries().size());
    h.oracle(QStringLiteral("versions"), after == historyBefore + expectedNew,
             QStringLiteral("%1: %2 -> %3 versions (expected +%4)").arg(what).arg(historyBefore).arg(after).arg(expectedNew));
    const Stored s = storedSong(h);
    h.oracle(QStringLiteral("stored in the workspace"), s.ok && s.json == songJson(h.doc()->comp()) && s.token == h.doc()->committedRevisionToken(),
             QStringLiteral("a second reader sees the same song and committed token"));
}

// ---------------------------------------------------------------- first song
void firstSong(Harness& h) {
    gui::SimpleComposePage* p = h.studio()->studioShell()->composePage();
    const int history = static_cast<int>(h.doc()->historyEntries().size());  // the new workspace's initial version
    h.step("describe", "type", false);
    h.click(p->promptEdit());
    h.type(p->promptEdit(), QStringLiteral("calm piano in c"));
    h.ok(QStringLiteral("description typed into the Compose page"));
    h.step("create", "click", true);
    h.click(p->createButton());
    if (h.waitFor([p] { return p->flow().state() == FlowState::Created || p->flow().state() == FlowState::Failed; }, 120000,
                  QStringLiteral("the song to be created"))) {
        if (p->flow().state() == FlowState::Created) h.ok(QStringLiteral("song created offline"));
        else h.error(QStringLiteral("composing failed: %1").arg(p->stateLabel()->text()));
    }
    h.step("listen", "click", true);
    const QString next = p->nextButton()->text();
    h.click(p->nextButton());
    if (next == QStringLiteral("Listen") && h.studio()->transport()->isPlaying()) h.ok(QStringLiteral("playing"));
    else h.error(QStringLiteral("next action was '%1', playing=%2").arg(next).arg(h.studio()->transport()->isPlaying()));
    if (QAction* stop = h.studio()->findChild<QAction*>(QStringLiteral("actionStop"))) stop->trigger();  // tidy, not counted
    commonOracles(h, history, 1, QStringLiteral("first song"));
    h.oracle(QStringLiteral("song has notes"), noteCount(h.doc()->comp()) > 0, QStringLiteral("%1 notes").arg(noteCount(h.doc()->comp())));
    h.oracle(QStringLiteral("shown version is the committed version"), h.doc()->revisionToken() == h.doc()->committedRevisionToken(),
             h.doc()->committedRevisionToken());
}

// ---------------------------------------------------------------- edit
struct EditState {
    Composition before;
    int history = 0;
};
EditState g_edit;

void editSetup(Harness& h) {
    if (!setupSong(h, 5, QStringLiteral("song"))) return h.setupFailed(QStringLiteral("song not stored"));
    g_edit.before = h.doc()->comp();
    g_edit.history = static_cast<int>(h.doc()->historyEntries().size());
}

void editRun(Harness& h) {
    auto* shell = h.studio()->studioShell();
    h.step("edit_workspace", "keys", true);
    h.chord(h.studio(), Qt::Key_2, Qt::ControlModifier);
    if (shell->workspace() == mg::shell::Workspace::Edit) h.ok(QStringLiteral("Edit workspace"));
    else h.error(QStringLiteral("Ctrl+2 did not open the Edit workspace"));
    gui::LayeredRollWidget* view = shell->layeredRoll();
    // The person looks at the roll and picks a note of the active track whose body can be pressed unambiguously.
    auto findTarget = [view](StableId* note) -> std::optional<QPoint> {
        if (!view || !view->scene()) return std::nullopt;
        for (const roll::DrawnNote& d : roll::drawnNotes(view->currentDrawList(), *view->scene())) {
            if (d.layer != roll::DrawLayer::Active || d.w < 6 || d.h < 3 || d.x < 0 || d.y < 0 || d.x + d.w > view->width() || d.y + d.h > view->height())
                continue;
            const roll::HitResult hit = roll::hitTest(*view->scene(), view->layerOrder(), view->viewport(), d.x + d.w / 2, d.y + d.h / 2,
                                                      roll::HitPolicy::ActiveTrackOnly);
            if (hit.candidates.size() == 1 && hit.top.noteId == d.noteId && hit.top.part == roll::HitPart::Body) {
                *note = d.noteId;
                return QPoint(d.x + d.w / 2, d.y + d.h / 2);
            }
        }
        return std::nullopt;
    };
    StableId targetNote = 0;
    std::optional<QPoint> target = findTarget(&targetNote);
    if (!target && view) {
        // No note of the active track is in view: focus the roll (a press on a context note selects nothing, active-track
        // hit testing) and press X (fit the song), then Alt+Down to the next track until one shows a pressable note.
        h.step("show_active_notes", "keys", false);
        h.click(view, QPoint(view->width() / 2, view->height() / 2));
        h.chord(view, Qt::Key_X);
        target = findTarget(&targetNote);
        for (std::size_t k = 0; !target && k < h.doc()->comp().tracks.size(); ++k) {
            h.chord(view, Qt::Key_Down, Qt::AltModifier);
            target = findTarget(&targetNote);
        }
        if (target) h.ok(QStringLiteral("fit the song; active track %1").arg(shell->rollEditor()->layers().active()));
        else h.error(QStringLiteral("no pressable note of any track after fitting the song"));
        if (!target) return;
    }
    const StableId active = shell->rollEditor() ? shell->rollEditor()->layers().active() : StableId{0};
    h.step("select_note", "click", false);
    if (!target) {
        h.error(QStringLiteral("no roll"));
        return;
    }
    h.click(view, *target);
    h.ok(QStringLiteral("note %1 of track %2 selected").arg(targetNote).arg(active));
    h.step("transpose", "keys", true);
    h.chord(view, Qt::Key_Up);
    h.ok(QStringLiteral("Up: one semitone"));
    commonOracles(h, g_edit.history, 1, QStringLiteral("edit"));
    const Diff d = diffSongs(g_edit.before, h.doc()->comp());
    h.oracle(QStringLiteral("only the chosen note changed"), d.changedNotes == 1 && d.pitchUpByOne == 1 && d.addedOrRemoved == 0,
             QStringLiteral("changed %1, +1 semitone %2, added/removed %3").arg(d.changedNotes).arg(d.pitchUpByOne).arg(d.addedOrRemoved));
    h.oracle(QStringLiteral("no inactive-track change"), d.tracks.size() == 1 && d.tracks.count(active) == 1,
             QStringLiteral("%1 track(s) touched").arg(d.tracks.size()));
}

// ---------------------------------------------------------------- arrangement
struct ArrangeState {
    std::size_t sections = 0;
    int history = 0;
};
ArrangeState g_arr;

void arrangeSetup(Harness& h) {
    if (!setupSong(h, 7, QStringLiteral("song"))) return h.setupFailed(QStringLiteral("song not stored"));
    g_arr.sections = h.doc()->comp().sections.size();
    g_arr.history = static_cast<int>(h.doc()->historyEntries().size());
}

void arrangeRun(Harness& h) {
    auto* shell = h.studio()->studioShell();
    h.step("arrange_workspace", "keys", true);
    h.chord(h.studio(), Qt::Key_3, Qt::ControlModifier);
    if (shell->workspace() == mg::shell::Workspace::Arrange) h.ok(QStringLiteral("Arrange workspace"));
    else h.error(QStringLiteral("Ctrl+3 did not open the Arrange workspace"));
    auto* dock = h.studio()->findChild<QDockWidget*>(QStringLiteral("dockSectionEdit"));
    auto* panel = h.studio()->findChild<gui::SectionEditPanel*>(QStringLiteral("sectionEditPanel"));
    if (!dock || !panel) {
        h.step("section_inspector", "reveal", true);
        h.error(QStringLiteral("section inspector missing"));
        return;
    }
    if (!dock->isVisible() || dock->visibleRegion().isEmpty()) {
        h.step("show_section_inspector", "menu", true);
        if (h.menu("actionShowSectionEdit") && h.waitFor([dock] { return dock->isVisible(); }, 2000, QStringLiteral("the section inspector")))
            h.ok(QStringLiteral("View > Panels > Section inspector"));
    }
    auto* op = panel->findChild<QComboBox*>(QStringLiteral("sectionEditOperation"));
    h.step("choose_operation", "click", true);
    h.chooseInCombo(op, op->findData(int(arrange::SectionOp::Duplicate)));
    if (op->currentData().toInt() == int(arrange::SectionOp::Duplicate)) h.ok(op->currentText());
    else h.error(QStringLiteral("operation is '%1'").arg(op->currentText()));
    h.step("preview", "click", true);
    h.click(panel->findChild<QPushButton*>(QStringLiteral("sectionEditPreview")));
    if (panel->hasValidPreview()) h.ok(panel->summaryText().section(QLatin1Char('\n'), 0, 0));
    else h.error(QStringLiteral("no preview: %1").arg(panel->statusText()));
    h.step("commit", "click", true);
    h.click(panel->findChild<QPushButton*>(QStringLiteral("sectionEditCommit")));
    h.ok(panel->statusText());
    commonOracles(h, g_arr.history, 1, QStringLiteral("arrangement"));
    h.oracle(QStringLiteral("section duplicated"), h.doc()->comp().sections.size() == g_arr.sections + 1,
             QStringLiteral("%1 -> %2 sections").arg(g_arr.sections).arg(h.doc()->comp().sections.size()));
}

// ---------------------------------------------------------------- compare
struct CompareState {
    int history = 0;
    std::string before;
};
CompareState g_cmp;

void compareSetup(Harness& h) {
    gui::ComposerWorkbench* wb = h.studio()->composerWorkbench();
    // The song from its plan (the MGL journey, not comparison). The fixture plan without its harmony lock: in a song
    // workspace the workbench refuses a plan that adds a lock (ws.service.locked; finding recorded in
    // docs/round3/evaluation/task-success.md).
    QString plan = h.planText();
    plan.replace(QStringLiteral("; LOCK BAR 2"), QString());
    if (!wb || !wb->loadPlanText(plan, 5)) return h.setupFailed(QStringLiteral("plan not loaded: %1").arg(wb ? wb->lastError() : QString()));
    QString why;
    (void)h.doc()->flushAutosave(&why);
    g_cmp.history = static_cast<int>(h.doc()->historyEntries().size());
    g_cmp.before = songJson(h.doc()->comp());
}

void compareRun(Harness& h) {
    gui::ComposerWorkbench* wb = h.studio()->composerWorkbench();
    h.step("open_workbench", "menu", true);
    if (h.menu("actionComposerWorkbench") && h.waitFor([wb] { return wb->isVisible(); }, 2000, QStringLiteral("the composer workbench")))
        h.ok(QStringLiteral("View > Composer workbench"));
    h.step("proposals_tab", "click", true);
    QTabBar* bar = wb->tabs()->tabBar();
    const int idx = tabIndex(bar, QStringLiteral("Proposals"));
    if (idx < 0) {
        h.error(QStringLiteral("no Proposals tab"));
        return;
    }
    if (wb->tabs()->currentIndex() != idx) h.click(bar, bar->tabRect(idx).center());
    if (wb->tabs()->currentIndex() == idx) h.ok();
    else h.error(QStringLiteral("Proposals tab not shown"));
    h.step("generate", "click", true);
    h.click(wb->generateButton());
    if (!wb->proposals().empty()) h.ok(QStringLiteral("%1 offline proposals").arg(wb->proposals().size()));
    else h.error(QStringLiteral("no proposals: %1").arg(wb->statusText()));
    if (wb->proposals().empty()) return;
    h.step("select_proposal", "click", false);
    QListWidget* list = wb->proposalList();
    h.click(list->viewport(), list->visualItemRect(list->item(0)).center());
    if (list->currentRow() == 0) h.ok(list->item(0)->text());
    else h.error(QStringLiteral("first proposal not selected"));
    h.step("compare", "click", true);
    h.click(wb->compareButton());
    const QString cmp = wb->compareView()->toPlainText();
    if (!cmp.trimmed().isEmpty()) h.ok(QStringLiteral("comparison shown (%1 lines)").arg(cmp.count(QLatin1Char('\n')) + 1));
    else h.error(QStringLiteral("empty comparison: %1").arg(wb->statusText()));
    h.gap("candidate_comparison_panels",
          QStringLiteral("candidate browser, labelled before/after diff, side-by-side rolls and A/B audition (MG-497..MG-501) are not "
                         "placed in the Studio 2.0 shell yet"),
          "MG-511");
    h.step("approve", "click", true);
    h.click(wb->approveButton());
    if (wb->lastError().isEmpty()) h.ok(wb->statusText());
    else h.error(QStringLiteral("approve refused: %1").arg(wb->lastError()));
    h.oracle(QStringLiteral("comparison named differences"), !cmp.trimmed().isEmpty(), QStringLiteral("%1 characters").arg(cmp.size()));
    h.oracle(QStringLiteral("song changed by the approval"), songJson(h.doc()->comp()) != g_cmp.before);
    commonOracles(h, g_cmp.history, 1, QStringLiteral("compare and approve"));
}

// ---------------------------------------------------------------- restore
struct RestoreState {
    std::string oldest;  // the first song version (the one restored)
    int chosenRow = -1;  // its row in the restore list (newest first)
    int history = 0;
    QStringList revisions;
};
RestoreState g_res;

void restoreSetup(Harness& h) {
    if (!setupSong(h, 5, QStringLiteral("song"))) return h.setupFailed(QStringLiteral("song not stored"));
    g_res.oldest = songJson(h.doc()->comp());
    const QString songRevision = h.doc()->historyEntries().value(0).revision;
    for (int k = 0; k < 2; ++k) {  // two later versions (velocity changes)
        Composition c = h.doc()->comp();
        for (auto& t : c.tracks)
            if (!t.notes.empty()) {
                t.notes.front().velocity = std::clamp(t.notes.front().velocity + 10, 1, 127);
                break;
            }
        h.doc()->setComposition(c, QStringLiteral("velocity change %1").arg(k + 1));
        QString why;
        (void)h.doc()->flushAutosave(&why);
    }
    g_res.history = static_cast<int>(h.doc()->historyEntries().size());
    g_res.revisions.clear();
    for (const auto& e : h.doc()->historyEntries()) g_res.revisions << e.revision;
    g_res.chosenRow = static_cast<int>(g_res.revisions.indexOf(songRevision));  // newest first
}

void restoreRun(Harness& h) {
    const std::string head = songJson(h.doc()->comp());
    // Error-state probe: open the restore list and cancel; nothing may change.
    h.step("restore_cancel_probe", "menu", true);
    h.expectDialog([&h](QWidget* d) {
        QPushButton* cancel = dialogButton(d, QDialogButtonBox::Cancel);
        if (cancel) h.click(cancel);
        else h.error(QStringLiteral("restore list has no Cancel button"));
    });
    h.menu("actionRestoreVersion");
    if (songJson(h.doc()->comp()) == head && static_cast<int>(h.doc()->historyEntries().size()) == g_res.history)
        h.refusedExpected(QStringLiteral("cancelled: song and history unchanged"));
    else h.error(QStringLiteral("cancelling the restore list changed the song or history"));
    // Restore the oldest version.
    h.step("open_restore", "menu", true);
    h.expectDialog([&h](QWidget* d) {
        h.step("choose_version", "dialog", true);
        auto* box = d->findChild<QComboBox*>();
        if (!box) {
            h.error(QStringLiteral("restore list has no version list"));
            d->close();
            return;
        }
        h.chooseInCombo(box, g_res.chosenRow);  // the person picks the first song version by its label
        h.click(dialogButton(d, QDialogButtonBox::Ok));
    });
    h.expectDialog([&h](QWidget* d) {
        h.step("confirm", "dialog", true);
        h.click(messageButton(d, QMessageBox::Yes));
    });
    h.menu("actionRestoreVersion");
    h.ok(QStringLiteral("restored"));
    h.oracle(QStringLiteral("restored content equals the chosen version"), songJson(h.doc()->comp()) == g_res.oldest);
    commonOracles(h, g_res.history, 1, QStringLiteral("restore"));
    QStringList now;
    for (const auto& e : h.doc()->historyEntries()) now << e.revision;
    bool kept = true;
    for (const QString& r : g_res.revisions) kept = kept && now.contains(r);
    h.oracle(QStringLiteral("no version lost"), kept, QStringLiteral("%1 earlier versions still listed").arg(g_res.revisions.size()));
}

// ---------------------------------------------------------------- resume
struct ResumeState {
    std::string json;
    QString token;
};
ResumeState g_resume;

void resumeSetup(Harness& h) {
    if (!setupSong(h, 9, QStringLiteral("song"))) return h.setupFailed(QStringLiteral("song not stored"));
    Composition c = h.doc()->comp();
    c.title = "Resume journey";
    h.doc()->setComposition(c, QStringLiteral("rename"));
    QString why;
    (void)h.doc()->flushAutosave(&why);
    g_resume.json = songJson(h.doc()->comp());
    g_resume.token = h.doc()->committedRevisionToken();
}

void resumeRun(Harness& h) {
    h.step("quit", "keys", true);
    h.chord(h.studio(), Qt::Key_Q, Qt::ControlModifier);
    if (h.waitFor([&h] { return !h.studio()->isVisible(); }, 10000, QStringLiteral("the studio to close"))) h.ok(QStringLiteral("Ctrl+Q closed the studio"));
    h.closeStudio();
    h.step("reopen", "launch", true);
    h.openStudio();
    h.ok(QStringLiteral("the same song workspace opened (launch counted as a primary step without pointer input)"));
    h.oracle(QStringLiteral("same committed version"), h.doc()->attached() && h.doc()->committedRevisionToken() == g_resume.token,
             QStringLiteral("%1 -> %2").arg(g_resume.token, h.doc()->committedRevisionToken()));
    h.oracle(QStringLiteral("same song"), songJson(h.doc()->comp()) == g_resume.json);
    h.oracle(QStringLiteral("nothing pending"), !h.doc()->hasPendingEdits());
}

}  // namespace

void registerBaseJourneys(std::vector<Journey>& out) {
    out.push_back({QStringLiteral("first_song"), QStringLiteral("First song"),
                   QStringLiteral("From an empty song workspace to a created, heard and saved song (Compose page)"), QStringLiteral("MG-552"),
                   nullptr, firstSong});
    out.push_back({QStringLiteral("edit"), QStringLiteral("Edit a note"),
                   QStringLiteral("Change one note of the active track in the layered piano roll"), QStringLiteral("MG-552"), editSetup, editRun});
    out.push_back({QStringLiteral("arrangement"), QStringLiteral("Arrange a section"),
                   QStringLiteral("Duplicate a section in the Arrange workspace with preview and commit"), QStringLiteral("MG-552"), arrangeSetup,
                   arrangeRun});
    out.push_back({QStringLiteral("compare"), QStringLiteral("Compare alternatives"),
                   QStringLiteral("Generate offline alternatives, compare one with the song and accept it"), QStringLiteral("MG-552"), compareSetup,
                   compareRun});
    out.push_back({QStringLiteral("restore"), QStringLiteral("Restore a version"),
                   QStringLiteral("Restore the oldest version as a new version without losing history"), QStringLiteral("MG-552"), restoreSetup,
                   restoreRun});
    out.push_back({QStringLiteral("resume"), QStringLiteral("Resume later"),
                   QStringLiteral("Close the studio and continue the same song workspace"), QStringLiteral("MG-552"), resumeSetup, resumeRun});
}

}  // namespace mg::harness
