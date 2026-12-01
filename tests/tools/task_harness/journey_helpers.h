#pragma once
// Shared helpers for task success journeys (MG-554 onward): what the person sees in the layered roll, song
// differences by stable id, and the song as a second read-only reader of the workspace sees it.
#include <QPoint>
#include <QTabBar>
#include <optional>
#include <set>
#include <string>

#include "harness.h"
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

}  // namespace mg::harness
