// MG-554 professional journey: layered edits with shortcuts in the Edit workspace, a region change request in the AI
// composer, a comparison in the composer workbench and a production MIDI export. Oracles: every edit is one version on
// one chain of the active branch and changes only the track that was active. Scripted automation of the real studio;
// not a usability result.
#include <QAbstractSpinBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>

#include "composer_workbench.h"
#include "journey_helpers.h"
#include "pianoroll_edit.h"
#include "region_instruction_panel.h"
#include "studio_shell.h"

namespace mg::harness {

namespace {

struct ProState {
    std::string before;
    bool chainOk = true, tracksOk = true;
    QStringList chainEvidence, trackEvidence;
};
ProState g_pro;

void proSetup(Harness& h) {
    g_pro = ProState{};
    gui::ComposerWorkbench* wb = h.studio()->composerWorkbench();
    QString plan = h.planText();
    plan.replace(QStringLiteral("; LOCK BAR 2"), QString());  // MG-552 finding F2: a plan lock is refused in a song workspace
    if (!wb || !wb->loadPlanText(plan, 5)) return h.setupFailed(QStringLiteral("plan not loaded"));
    QString why;
    (void)h.doc()->flushAutosave(&why);
    if (h.doc()->comp().tracks.size() < 3) return h.setupFailed(QStringLiteral("fewer than three tracks"));
}

// One layered edit on the active track: click a visible note (fitting the song or switching tracks first only when
// needed), press Up, then check the chain and the tracks changed.
void layeredEdit(Harness& h, int n) {
    auto* shell = h.studio()->studioShell();
    gui::LayeredRollWidget* view = shell->layeredRoll();
    StableId note = 0;
    std::optional<QPoint> target = findPressableNote(view, &note);
    if (!target) {
        h.step(n == 1 ? "show_active_notes" : "show_track_notes", "keys", false);
        h.click(view, QPoint(view->width() / 2, view->height() / 2));  // focus the roll; a context note selects nothing
        h.chord(view, Qt::Key_X);                                      // fit the song
        target = findPressableNote(view, &note);
        if (target) h.ok(QStringLiteral("fit the song"));
        else {
            h.error(QStringLiteral("no pressable note of the active track after fitting the song"));
            return;
        }
    }
    const StableId active = shell->rollEditor()->layers().active();
    const Composition before = h.doc()->comp();
    const auto entries = h.doc()->historyEntries();
    const QString headBefore = entries.isEmpty() ? QString() : entries.first().revision;
    const QString branch = h.doc()->activeBranch();
    h.step(n == 1 ? "select_note_1" : "select_note_2", "click", false);
    h.click(view, *target);
    h.ok(QStringLiteral("note %1 of active track %2").arg(note).arg(active));
    h.step(n == 1 ? "transpose_1" : "transpose_2", "keys", true);
    h.chord(view, Qt::Key_Up);
    h.ok(QStringLiteral("Up: one semitone"));
    const bool stored = h.waitCommitted(5000);
    const auto after = h.doc()->historyEntries();
    const bool chain = stored && h.doc()->activeBranch() == branch && after.size() == entries.size() + 1 && after.size() >= 2 &&
                       after.at(1).revision == headBefore && after.first().revision != headBefore &&
                       h.doc()->revisionToken() == h.doc()->committedRevisionToken();
    const SongDiff d = diffSongs(before, h.doc()->comp());
    const bool onlyActive = d.tracks.size() == 1 && d.tracks.count(active) == 1 && d.changedNotes == 1 && d.pitchUpByOne == 1 &&
                            d.addedOrRemoved == 0 && d.trackSettings == 0;
    g_pro.chainOk = g_pro.chainOk && chain;
    g_pro.tracksOk = g_pro.tracksOk && onlyActive;
    g_pro.chainEvidence << QStringLiteral("edit %1 on branch %2: parent %3 -> new head %4").arg(n).arg(branch, headBefore,
                                                                                                    after.isEmpty() ? QString() : after.first().revision);
    g_pro.trackEvidence << QStringLiteral("edit %1: active track %2, tracks changed %3").arg(n).arg(active).arg(d.tracks.size());
    h.oracle(QStringLiteral("edit %1 is the next version on the same chain").arg(n), chain, g_pro.chainEvidence.last());
    h.oracle(QStringLiteral("edit %1 changed only the active track").arg(n), onlyActive, g_pro.trackEvidence.last());
}

QTabWidget* composerTabs(Harness& h) { return h.studio()->findChild<QTabWidget*>(QStringLiteral("composerTabs")); }

bool showComposerTab(Harness& h, const char* id, const QString& label) {
    QTabWidget* tabs = composerTabs(h);
    h.step(id, "click", true);
    const int i = tabs ? tabIndexOf(tabs->tabBar(), label) : -1;
    if (i < 0) {
        h.error(QStringLiteral("no %1 tab in the AI composer").arg(label));
        return false;
    }
    if (tabs->currentIndex() != i) h.click(tabs->tabBar(), tabs->tabBar()->tabRect(i).center());
    if (tabs->currentIndex() == i) {
        h.ok(label);
        return true;
    }
    h.error(QStringLiteral("%1 tab not shown").arg(label));
    return false;
}

void typeInto(Harness& h, QWidget* w, const QString& text) {
    h.click(w);
    h.chord(w, Qt::Key_A, Qt::ControlModifier);  // replace what is there
    h.type(w, text);
}

void proRun(Harness& h) {
    auto* shell = h.studio()->studioShell();
    g_pro.before = songJson(h.doc()->comp());
    h.step("edit_workspace", "keys", true);
    h.chord(h.studio(), Qt::Key_2, Qt::ControlModifier);
    if (shell->workspace() == mg::shell::Workspace::Edit) h.ok(QStringLiteral("Edit workspace"));
    else h.error(QStringLiteral("Ctrl+2 did not open the Edit workspace"));
    layeredEdit(h, 1);
    // Next track with the keyboard (Alt+Down in the roll).
    h.step("next_track", "keys", true);
    const StableId first = shell->rollEditor()->layers().active();
    h.chord(shell->layeredRoll(), Qt::Key_Down, Qt::AltModifier);
    const StableId second = shell->rollEditor()->layers().active();
    if (second != first && second != 0) h.ok(QStringLiteral("active track %1 -> %2").arg(first).arg(second));
    else h.error(QStringLiteral("Alt+Down did not change the active track"));
    layeredEdit(h, 2);

    // Region change request (stored, nothing sent).
    const int versions = static_cast<int>(h.doc()->historyEntries().size());
    const std::string edited = songJson(h.doc()->comp());
    h.step("open_composer", "menu", true);
    if (h.menu("actionComposerWorkbench") && h.waitFor([&h] { return composerTabs(h) && composerTabs(h)->isVisible(); }, 2000,
                                                       QStringLiteral("the AI composer")))
        h.ok(QStringLiteral("View > Composer workbench"));
    if (showComposerTab(h, "regions_tab", QStringLiteral("Regions"))) {
        auto* panel = h.studio()->findChild<gui::RegionInstructionPanel*>(QStringLiteral("regionInstructionPanel"));
        if (!panel) {
            h.step("region_bars", "type", false);
            h.error(QStringLiteral("region instruction panel not created"));
        } else {
            const int savedBefore = static_cast<int>(panel->savedLines().size());
            h.step("region_bars", "type", false);
            typeInto(h, panel->findChild<QSpinBox*>(QStringLiteral("regionInstructionFromBar")), QStringLiteral("2"));
            typeInto(h, panel->findChild<QSpinBox*>(QStringLiteral("regionInstructionToBar")), QStringLiteral("3"));
            h.ok(QStringLiteral("bars 2-3"));
            h.step("region_request", "type", false);
            auto* text = panel->findChild<QPlainTextEdit*>(QStringLiteral("regionInstructionText"));
            h.click(text);
            h.type(text, QStringLiteral("make the bass busier here"));
            h.ok();
            h.step("show_scope", "click", true);
            h.click(panel->findChild<QPushButton*>(QStringLiteral("regionInstructionShowScope")));
            if (!panel->scopeText().trimmed().isEmpty()) h.ok(panel->scopeText().section(QLatin1Char('\n'), 0, 0));
            else h.error(QStringLiteral("no scope shown: %1").arg(panel->statusText()));
            h.step("save_request", "click", true);
            h.click(panel->findChild<QPushButton*>(QStringLiteral("regionInstructionSave")));
            const int savedAfter = static_cast<int>(panel->savedLines().size());
            if (savedAfter == savedBefore + 1) h.ok(panel->statusText());
            else h.error(QStringLiteral("request not saved: %1").arg(panel->statusText()));
            h.oracle(QStringLiteral("request stored without changing the song"),
                     savedAfter == savedBefore + 1 && songJson(h.doc()->comp()) == edited &&
                         static_cast<int>(h.doc()->historyEntries().size()) == versions,
                     QStringLiteral("%1 saved request(s); %2 versions").arg(savedAfter).arg(versions));
        }
    }

    // Comparison in the composer workbench.
    gui::ComposerWorkbench* wb = h.studio()->composerWorkbench();
    // Back to the workbench through its menu command (the AI composer's tab row scrolls; the Workbench tab is out of view).
    h.step("open_workbench_tab", "menu", true);
    const bool wbShown =
        h.menu("actionComposerWorkbench") && h.waitFor([wb] { return wb->isVisible(); }, 2000, QStringLiteral("the composer workbench"));
    if (wbShown) h.ok(QStringLiteral("View > Composer workbench"));
    if (wbShown) {
        h.step("proposals_tab", "click", true);
        QTabBar* bar = wb->tabs()->tabBar();
        const int idx = tabIndexOf(bar, QStringLiteral("Proposals"));
        if (idx >= 0 && wb->tabs()->currentIndex() != idx) h.click(bar, bar->tabRect(idx).center());
        if (idx >= 0 && wb->tabs()->currentIndex() == idx) h.ok();
        else h.error(QStringLiteral("Proposals tab not shown"));
        h.step("generate", "click", true);
        h.click(wb->generateButton());
        if (wb->proposals().empty() && (wb->lastError() == QLatin1String("workbench.plan_detached") || h.doc()->planStatus().state == QLatin1String("detached"))) {
            h.refusedExpected(QStringLiteral("the manual edits detached the plan (plan state detached); Generate %1; the workbench says: %2")
                                  .arg(wb->generateButton()->isEnabled() ? QStringLiteral("enabled") : QStringLiteral("disabled"), wb->statusText()));
        } else if (wb->proposals().empty()) {
            h.error(QStringLiteral("no proposals: %1 %2 (plan state '%3', plan metadata %4)")
                        .arg(wb->lastError(), wb->statusText(), h.doc()->planStatus().state)
                        .arg(h.doc()->comp().metadata.count(orch::wb::kPlanMetadataKey) ? QStringLiteral("present") : QStringLiteral("absent")));
        } else {
            h.ok(QStringLiteral("%1 offline proposals").arg(wb->proposals().size()));
            const auto entries = h.doc()->historyEntries();
            const QString headBefore = entries.isEmpty() ? QString() : entries.first().revision;
            h.step("select_proposal", "click", false);
            QListWidget* list = wb->proposalList();
            h.click(list->viewport(), list->visualItemRect(list->item(0)).center());
            h.ok(list->item(0)->text());
            h.step("compare", "click", true);
            h.click(wb->compareButton());
            if (!wb->compareView()->toPlainText().trimmed().isEmpty()) h.ok(QStringLiteral("comparison shown"));
            else h.error(QStringLiteral("empty comparison"));
            h.step("approve", "click", true);
            h.click(wb->approveButton());
            if (wb->lastError().isEmpty()) h.ok(wb->statusText());
            else h.error(QStringLiteral("approve refused: %1").arg(wb->lastError()));
            (void)h.waitCommitted(5000);
            const auto after = h.doc()->historyEntries();
            const bool chain = after.size() == entries.size() + 1 && after.size() >= 2 && after.at(1).revision == headBefore;
            g_pro.chainOk = g_pro.chainOk && chain;
            g_pro.chainEvidence << QStringLiteral("accepted alternative: parent %1").arg(headBefore);
            h.oracle(QStringLiteral("accepted alternative is the next version on the same chain"), chain);
        }
        h.gap("candidate_comparison_panels",
              QStringLiteral("candidate browser, labelled before/after diff, side-by-side rolls and A/B audition (MG-497..MG-501) are not "
                             "placed in the Studio 2.0 shell yet"),
              "MG-511");
    }

    // Production MIDI export.
    const std::string beforeExport = songJson(h.doc()->comp());
    const int versionsBeforeExport = static_cast<int>(h.doc()->historyEntries().size());
    const QString out = h.runFolder() + QStringLiteral("/out");
    h.step("export_midi", "menu", true);
    h.expectDialog([&h, out](QWidget* d) {
        h.step("choose_folder", "dialog", true);
        auto* fd = qobject_cast<QFileDialog*>(d);
        if (!fd) {
            h.error(QStringLiteral("folder dialog expected"));
            if (auto* dd = qobject_cast<QDialog*>(d)) dd->reject();
            return;
        }
        fd->setDirectory(out);  // documented assumption: the dialog opens in the run's output folder
        Harness::settle();
        QPushButton* accept = nullptr;
        for (auto* box : fd->findChildren<QDialogButtonBox*>())
            for (auto* b : box->buttons())
                if (box->buttonRole(b) == QDialogButtonBox::AcceptRole) accept = qobject_cast<QPushButton*>(b);
        if (!accept) {
            h.error(QStringLiteral("folder dialog has no accept button"));
            fd->reject();
            return;
        }
        h.click(accept);
    });
    h.menu("actionExportProductionMidi");
    Harness::settle();
    int mids = 0;
    for (QDirIterator it(out, {QStringLiteral("*.mid")}, QDir::Files, QDirIterator::Subdirectories); it.hasNext(); it.next()) ++mids;
    if (mids > 0) h.ok(QStringLiteral("%1 MIDI file(s) written").arg(mids));
    else h.error(QStringLiteral("no MIDI file written"));
    h.oracle(QStringLiteral("export changed no music and no version"),
             songJson(h.doc()->comp()) == beforeExport && static_cast<int>(h.doc()->historyEntries().size()) == versionsBeforeExport);
    const StoredSong stored = storedSongOf(h);
    h.oracle(QStringLiteral("stored in the workspace"), stored.ok && stored.json == songJson(h.doc()->comp()),
             QStringLiteral("a second reader sees the same song"));

    h.acceptance(QStringLiteral("shared_revision"), g_pro.chainOk ? QStringLiteral("met") : QStringLiteral("not_met"),
                 g_pro.chainEvidence.join(QStringLiteral("; ")));
    h.acceptance(QStringLiteral("no_inactive_track_change"), g_pro.tracksOk ? QStringLiteral("met") : QStringLiteral("not_met"),
                 g_pro.trackEvidence.join(QStringLiteral("; ")));
}

}  // namespace

void registerProfessionalJourneys(std::vector<Journey>& out) {
    out.push_back({QStringLiteral("professional"), QStringLiteral("Professional session"),
                   QStringLiteral("Layered keyboard edits on two tracks, a region change request, a comparison and a production MIDI export"),
                   QStringLiteral("MG-554"), proSetup, proRun, Launch::Workspace});
}

}  // namespace mg::harness
