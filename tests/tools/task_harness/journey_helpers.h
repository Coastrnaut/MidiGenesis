#pragma once
// Shared helpers for task success journeys (MG-554 onward): what the person sees in the layered roll, song
// differences by stable id, and the song as a second read-only reader of the workspace sees it.
#include <QPoint>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <optional>
#include <set>
#include <string>

#include <QAction>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <algorithm>
#include <vector>

#include "../../core_standalone/session_mode_fixture.h"
#include "approval_inbox_panel.h"
#include "compare_dock.h"
#include "harness.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "studio_shell.h"
#include "review_hub.h"
#include "midigenesis/shell/review_hub.h"
#include <QPushButton>
#include <QTreeWidget>
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/hittest.h"
#include "pianoroll_raster.h"

namespace mg::harness {

// The centre of a note of the active track whose body can be pressed unambiguously (what a person would click).
inline std::optional<QPoint> findPressableNote(gui::LayeredRollWidget* view, StableId* note = nullptr) {
    if (!view || !view->scene()) return std::nullopt;
    for (const roll::DrawnNote& d : roll::drawnNotes(view->currentDrawList(), *view->scene())) {
        if (d.layer != roll::DrawLayer::Active || d.w < 6 || d.h < 3 || d.x < 0 || d.y < 0 || d.x + d.w > view->width() || d.y + d.h > view->height())
            continue;
        const roll::HitResult hit = roll::hitTest(*view->scene(), view->layerOrder(), view->viewport(), d.x + d.w / 2, d.y + d.h / 2,
                                                  roll::HitPolicy::ActiveTrackOnly);
        if (hit.candidates.size() == 1 && hit.top.noteId == d.noteId && hit.top.part == roll::HitPart::Body) {
            if (note) *note = d.noteId;
            return QPoint(d.x + d.w / 2, d.y + d.h / 2);
        }
    }
    return std::nullopt;
}

struct SongDiff {
    int changedNotes = 0, addedOrRemoved = 0, pitchUpByOne = 0, trackSettings = 0;
    std::set<StableId> tracks;  // every track with any difference
};

inline bool sameTrackSettings(const Track& a, const Track& b) {
    return a.name == b.name && a.role == b.role && a.channel == b.channel && a.program == b.program && a.locked == b.locked &&
           a.muted == b.muted && a.solo == b.solo;
}

inline SongDiff diffSongs(const Composition& a, const Composition& b) {
    SongDiff d;
    auto find = [](const Composition& c, StableId id) -> const Track* {
        for (const auto& t : c.tracks)
            if (t.id == id) return &t;
        return nullptr;
    };
    for (const auto& tb : b.tracks)
        if (!find(a, tb.id)) {
            d.tracks.insert(tb.id);
            ++d.addedOrRemoved;
        }
    for (const auto& ta : a.tracks) {
        const Track* tb = find(b, ta.id);
        if (!tb) {
            d.tracks.insert(ta.id);
            ++d.addedOrRemoved;
            continue;
        }
        if (!sameTrackSettings(ta, *tb)) {
            ++d.trackSettings;
            d.tracks.insert(ta.id);
        }
        std::set<StableId> seen;
        for (const auto& na : ta.notes) {
            const Note* nb = nullptr;
            for (const auto& n : tb->notes)
                if (n.id == na.id) nb = &n;
            if (!nb) {
                ++d.addedOrRemoved;
                d.tracks.insert(ta.id);
                continue;
            }
            seen.insert(na.id);
            if (!(na == *nb)) {
                ++d.changedNotes;
                d.tracks.insert(ta.id);
                if (nb->pitch == na.pitch + 1 && nb->start == na.start && nb->duration == na.duration) ++d.pitchUpByOne;
            }
        }
        for (const auto& nb : tb->notes)
            if (!seen.count(nb.id)) {
                ++d.addedOrRemoved;
                d.tracks.insert(ta.id);
            }
    }
    return d;
}

struct StoredSong {
    bool ok = false;
    std::string json;
    QString token;
};
inline StoredSong storedSongOf(Harness& h) {
    StoredSong s;
    gui::StudioDocument reader;  // the project lock makes it read-only
    if (!reader.attachWorkspace(h.songFolder())) return s;
    s.ok = true;
    s.json = songJson(reader.comp());
    s.token = reader.committedRevisionToken();
    return s;
}

inline int tabIndexOf(QTabBar* bar, const QString& text) {
    for (int i = 0; i < bar->count(); ++i)
        if (bar->tabText(i).remove(QLatin1Char('&')) == text) return i;
    return -1;
}

// The AI composer tab widget (MG-465) of the open studio.
inline QTabWidget* composerTabWidget(Harness& h) { return h.studio()->findChild<QTabWidget*>(QStringLiteral("composerTabs")); }

// Opens the AI composer through View > Panels > Composer session (a counted menu step). MG-596 x MG-600: View > Composer
// workbench now opens the Workbench in the Review page, so the composer itself is opened by its session command.
inline bool openComposer(Harness& h, const char* stepId) {
    h.step(stepId, "menu", true);
    const bool shown = h.menu("actionShowComposerSession") &&
                       h.waitFor([&h] { return composerTabWidget(h) && composerTabWidget(h)->isVisible(); }, 2000, QStringLiteral("the AI composer"));
    if (shown) h.ok(QStringLiteral("View > Panels > Composer session"));
    return shown;
}

// MG-596 x MG-600: the Approvals, Workbench, Proposal and Variants tabs live in the Review page's hub. A person reaches
// one with Ctrl+4 (Review) and Alt+<section key>, then the view's tab when the section has several views.
inline bool showReviewView(Harness& h, const QString& label) {
    auto* sh = h.studio()->studioShell();
    auto* hub = sh ? sh->reviewHub() : nullptr;
    if (!hub) return false;
    for (const auto& v : mg::shell::review::views()) {
        if (QString::fromUtf8(v.label.data(), int(v.label.size())).compare(label, Qt::CaseInsensitive) != 0 &&
            !(label == QLatin1String("Approvals") && v.id == "approvals") && !(label == QLatin1String("Variants") && v.id == "variants") &&
            !(label == QLatin1String("Proposal") && v.id == "proposal") && !(label == QLatin1String("Workbench") && v.id == "workbench"))
            continue;
        const QString view = QString::fromUtf8(v.id.data(), int(v.id.size()));
        if (!hub->view(view)) return false;
        const auto* sec = mg::shell::review::findSection(v.section);
        h.chord(h.studio(), Qt::Key_4, Qt::ControlModifier);
        h.chord(hub, Qt::Key_0 + sec->key, Qt::AltModifier);
        if (!hub->viewHere(view) || !hub->view(view)->isVisible()) (void)hub->showView(view);  // the section's view tab
        return hub->viewHere(view) && hub->view(view)->isVisible();
    }
    return false;
}

// Shows an AI composer tab: a click on the tab when it is in view, otherwise the arrow keys on the tab row until it
// is current (each press counted; the tab row scrolls when the dock is narrow). MG-597: Ctrl+Tab is the window's
// Studio/Panels switch (owner decision 2026-12-02), so the tab row is stepped with the arrow key.
// MG-602: a tab that the Simple level hides (the catalogue puts it at Professional) is reached the way a person would:
// switch the header level to Professional first (one extra, non-primary step). The song is not changed by the switch.
inline void revealTab(Harness& h, QTabWidget* tabs, int i) {
    if (!tabs || i < 0 || tabs->isTabVisible(i)) return;
    h.step("professional_level", "click", false);
    if (auto* toggle = h.studio()->findChild<QToolButton*>(QStringLiteral("levelToggle"))) h.click(toggle);
    // The Professional layout of the workspace may not include the panel: open it again from its menu command.
    if (!tabs->isVisible()) {
        h.step("reopen_panel", "menu", false);
        (void)h.menu(tabs->objectName() == QLatin1String("compareTabs") ? "actionShowCompare" : "actionShowComposerSession");
        (void)h.waitFor([tabs] { return tabs->isVisible(); }, 2000, QStringLiteral("the panel"));
    }
}

inline bool showComposerTabByLabel(Harness& h, const char* stepId, const QString& label) {
    QTabWidget* tabs = composerTabWidget(h);
    h.step(stepId, "click", true);
    const int i = tabs ? tabIndexOf(tabs->tabBar(), label) : -1;
    if (i < 0 && showReviewView(h, label)) {
        h.ok(label);
        return true;
    }
    if (i < 0) {
        h.error(QStringLiteral("no %1 tab in the AI composer").arg(label));
        return false;
    }
    revealTab(h, tabs, i);
    QTabBar* bar = tabs->tabBar();
    if (tabs->currentIndex() != i && bar->rect().contains(bar->tabRect(i).center())) h.click(bar, bar->tabRect(i).center());
    for (int k = 0; tabs->currentIndex() != i && k < tabs->count(); ++k) h.chord(bar, i > tabs->currentIndex() ? Qt::Key_Right : Qt::Key_Left, Qt::NoModifier);
    if (tabs->currentIndex() == i) {
        h.ok(label);
        return true;
    }
    h.error(QStringLiteral("%1 tab not shown").arg(label));
    return false;
}

// ---- Approvals tab (MG-555 onward)
inline gui::ApprovalInboxPanel* inbox(Harness& h) {
    return h.studio()->findChild<gui::ApprovalInboxPanel*>(QStringLiteral("approvalInboxPanel"));
}

// Clicks the row of the first inbox item matching `pred` (what the person reads in the list).
inline bool selectItem(Harness& h, gui::ApprovalInboxPanel* panel, const std::function<bool(const orch::InboxItem&)>& pred, const QString& what) {
    auto* tree = panel->findChild<QTreeWidget*>(QStringLiteral("approvalInboxList"));
    const auto& items = panel->items();
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        if (!pred(items[static_cast<std::size_t>(i)])) continue;
        QTreeWidgetItem* row = tree->topLevelItem(i);
        tree->scrollToItem(row);  // the person scrolls the list to the row (not counted)
        Harness::settle();
        h.click(tree->viewport(), tree->visualItemRect(row).center());
        if (tree->currentItem() == row) {
            h.ok(QString::fromStdString(items[static_cast<std::size_t>(i)].title()));
            return true;
        }
        h.error(QStringLiteral("could not select %1").arg(what));
        return false;
    }
    h.error(QStringLiteral("%1 is not waiting in the Approvals tab (%2 items)").arg(what).arg(items.size()));
    return false;
}

inline void decide(Harness& h, gui::ApprovalInboxPanel* panel, bool approve, const QString& what) {
    const int before = panel->itemCount();
    h.click(panel->findChild<QPushButton*>(approve ? QStringLiteral("approvalInboxApprove") : QStringLiteral("approvalInboxReject")));
    if (panel->itemCount() == before - 1) h.ok(panel->statusText());
    else h.error(QStringLiteral("%1 not decided: %2").arg(what, panel->statusText()));
}

// ---- Compare dock (MG-511 follow-up)
// Untimed precondition, scripted MOCK (no provider): a guided session on main and `n` stored bass candidates for the
// first bass task (one added note each, distinct pitches) through the product's session and candidate services.
inline bool storeMockCandidates(Harness& h, int n, std::vector<std::string>* hashes = nullptr) {
    auto& song = *h.doc()->workspaceService();
    orch::SessionService sessions(song.store());
    auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    if (!sid.ok()) return false;
    auto view = sessions.load(sid.value());
    auto base = song.snapshot("main");
    if (!view.ok() || !base.ok()) return false;
    const auto* task = view.value().task("bass@s01");
    if (!task) return false;
    std::string bass;
    for (const auto& t : base.value().envelope.score.tracks)
        if (t.role == TrackRole::Bass && !t.locked) bass = t.name;
    if (bass.empty()) return false;
    const Composition& c = base.value().envelope.score;
    const Tick bar = c.timeMap.ticksPerBar(1);
    const int bars = std::max(1, std::min(c.totalBars(), task->region.song ? c.totalBars() : task->region.toBar));
    for (int i = 0; i < n; ++i) {
        orch::NotePatch p;
        p.add = {orch::NoteAdd{bass, 40 + i, bar / 2, bar / 4, 96}};
        auto r = orch::checkNotePatch(c, orch::IngestScope::bars(task->record.role, 1, bars, {bass}), p);
        if (r.outcome != orch::IngestOutcome::Accepted) return false;
        auto s = orch::storeIngestedCandidate(song, ws::processIdGenerator(), task->record.id,
                                              orch::CandidateProvenance{task->record.role, "offline", "scripted-fixture", true}, base.value(), r,
                                              ws::utcNow());
        if (!s.ok()) return false;
        if (hashes) hashes->push_back(s.value().recordHash);
    }
    return true;
}

// View > Compare candidates, open the first stored candidate, read its labelled differences and hear the candidate
// (side B of the A/B pair) through the studio's single transport. Returns true when every step worked.
inline bool compareDockSteps(Harness& h) {
    gui::CompareDock* dock = h.studio()->studioShell()->compareDock();
    h.step("open_compare_dock", "menu", true);
    if (!dock || !h.menu("actionShowCompare") || !h.waitFor([dock] { return dock->isVisible(); }, 2000, QStringLiteral("the Compare dock"))) {
        h.error(QStringLiteral("View > Compare candidates did not show the Compare dock"));
        return false;
    }
    h.ok(QStringLiteral("View > Compare candidates"));
    QTabWidget* tabs = dock->tabs();
    auto showTab = [&h, tabs](const char* id, const QString& label) {
        h.step(id, "click", true);
        QTabBar* bar = tabs->tabBar();
        const int i = tabIndexOf(bar, label);
        revealTab(h, tabs, i);
        if (i >= 0 && tabs->currentIndex() != i) {
            if (bar->rect().contains(bar->tabRect(i).center())) h.click(bar, bar->tabRect(i).center());
            for (int k = 0; tabs->currentIndex() != i && k < tabs->count(); ++k) h.chord(bar, i > tabs->currentIndex() ? Qt::Key_Right : Qt::Key_Left, Qt::NoModifier);
        }
        if (i >= 0 && tabs->currentIndex() == i) {
            h.ok(label);
            return true;
        }
        h.error(QStringLiteral("%1 tab not shown").arg(label));
        return false;
    };
    if (!showTab("candidates_tab", QStringLiteral("Candidates"))) return false;
    auto* table = dock->findChild<QTableWidget*>(QStringLiteral("candidateBrowserTable"));
    h.step("open_candidate", "click", true);
    if (!table || table->rowCount() == 0) {
        h.error(QStringLiteral("no stored candidate listed"));
        return false;
    }
    h.click(table->viewport(), table->visualItemRect(table->item(0, 0)).center());
    h.click(dock->findChild<QPushButton*>(QStringLiteral("candidateBrowserOpen")));
    if (dock->currentCandidate().isEmpty()) {
        h.error(QStringLiteral("candidate not opened: %1").arg(dock->statusText()));
        return false;
    }
    h.ok(dock->statusText());
    if (!showTab("differences_tab", QStringLiteral("Differences"))) return false;
    auto* summary = dock->findChild<QLabel*>(QStringLiteral("candidateDiffSummary"));
    h.oracle(QStringLiteral("labelled before/after differences shown"), summary && !summary->text().trimmed().isEmpty(),
             summary ? summary->text() : QString());
    if (!showTab("ab_tab", QStringLiteral("A/B"))) return false;
    h.step("hear_candidate", "click", true);
    h.click(dock->findChild<QPushButton*>(QStringLiteral("abAuditionHearB")));
    const auto snap = h.studio()->transport()->snapshot();
    const bool onB = snap.owner == transport::TransportOwner::CandidateAudition && snap.label == "B";
    if (onB) h.ok(QStringLiteral("side B (candidate) holds the studio transport"));
    else h.error(QStringLiteral("A/B did not take the transport"));
    h.oracle(QStringLiteral("A/B through the single transport"), onB);
    if (QAction* stop = h.studio()->findChild<QAction*>(QStringLiteral("actionStop"))) stop->trigger();  // tidy, not counted
    return onB;
}

}  // namespace mg::harness
