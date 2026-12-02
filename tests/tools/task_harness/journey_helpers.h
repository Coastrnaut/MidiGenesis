#pragma once
// Shared helpers for task success journeys (MG-554 onward): what the person sees in the layered roll, song
// differences by stable id, and the song as a second read-only reader of the workspace sees it.
#include <QPoint>
#include <QTabBar>
#include <QTabWidget>
#include <optional>
#include <set>
#include <string>

#include "approval_inbox_panel.h"
#include "harness.h"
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

// Opens the AI composer through View > Composer workbench (a counted menu step).
inline bool openComposer(Harness& h, const char* stepId) {
    h.step(stepId, "menu", true);
    const bool shown = h.menu("actionComposerWorkbench") &&
                       h.waitFor([&h] { return composerTabWidget(h) && composerTabWidget(h)->isVisible(); }, 2000, QStringLiteral("the AI composer"));
    if (shown) h.ok(QStringLiteral("View > Composer workbench"));
    return shown;
}

// Shows an AI composer tab: a click on the tab when it is in view, otherwise Ctrl+Tab on the tab widget until it
// is current (each press counted; the tab row scrolls when the dock is narrow).
inline bool showComposerTabByLabel(Harness& h, const char* stepId, const QString& label) {
    QTabWidget* tabs = composerTabWidget(h);
    h.step(stepId, "click", true);
    const int i = tabs ? tabIndexOf(tabs->tabBar(), label) : -1;
    if (i < 0) {
        h.error(QStringLiteral("no %1 tab in the AI composer").arg(label));
        return false;
    }
    QTabBar* bar = tabs->tabBar();
    if (tabs->currentIndex() != i && bar->rect().contains(bar->tabRect(i).center())) h.click(bar, bar->tabRect(i).center());
    for (int k = 0; tabs->currentIndex() != i && k < tabs->count(); ++k) h.chord(tabs, Qt::Key_Tab, Qt::ControlModifier);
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

}  // namespace mg::harness
