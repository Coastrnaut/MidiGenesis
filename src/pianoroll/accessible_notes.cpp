// MG-530 accessible notes of the layered roll (see accessible_notes.h). Qt-free.
#include "midigenesis/pianoroll/accessible_notes.h"

#include <algorithm>
#include <numeric>

#include "midigenesis/pianoroll/drums.h"
#include "midigenesis/pianoroll/gesture.h"

namespace mg::roll {

namespace {

std::string plural(std::int64_t n, std::string_view one, std::string_view many) {
    return std::to_string(n) + " " + std::string(n == 1 ? one : many);
}

bool intersectsView(const PixelRect& r, const Viewport& vp) {
    return r.x < vp.width && r.x + r.w > 0 && r.y < vp.height && r.y + r.h > 0;
}

}  // namespace

NoteWording noteWording(const Scene& scene, const Composition* song, StableId trackId, const TimeMap* map, bool pitchView) {
    NoteWording w;
    w.timeMap = map;
    const auto& tracks = scene.tracks();
    for (std::size_t i = 0; i < tracks.size(); ++i)
        if (tracks[i].trackId == trackId) w.trackNumber = int(i) + 1;
    if (song)
        for (const Track& t : song->tracks)
            if (t.id == trackId) w.trackName = t.name;
    w.drumNames = w.trackNumber != 0 && lanePresentation(scene, trackId, pitchView).drumNames();
    return w;
}

std::string positionWords(Tick start, const TimeMap* map) {
    if (!map || start < 0) return "tick " + std::to_string(start);
    const MusicalPosition p = map->positionAt(start);
    std::string s = "bar " + std::to_string(p.bar + 1) + " beat " + std::to_string(p.beat + 1);
    if (p.tick != 0) s += ", tick " + std::to_string(p.tick);
    return s;
}

std::string lengthWords(Tick duration, Tick start, const TimeMap* map) {
    const std::string ticks = plural(duration, "tick", "ticks");
    if (!map || start < 0 || duration <= 0) return ticks;
    const Tick beat = map->ticksPerBeat(map->tickToBar(start).bar);
    if (beat <= 0) return ticks;
    const Tick whole = duration / beat, rem = duration % beat;
    std::string s;
    if (rem == 0) {
        s = plural(whole, "beat", "beats");
    } else {
        const Tick g = std::gcd(rem, beat);
        const std::string frac = std::to_string(rem / g) + "/" + std::to_string(beat / g);
        s = whole == 0 ? frac + " beat" : std::to_string(whole) + " " + frac + " beats";
    }
    return s + " (" + ticks + ")";
}

std::string describeNote(const NoteItem& n, const NoteWording& w, const NoteStates& st) {
    std::string s = pitchName(n.pitch) + " (" + std::to_string(n.pitch) + ")";
    if (w.drumNames) {
        const std::string_view drum = gmPercussionName(n.pitch);
        if (!drum.empty()) s += " " + std::string(drum);
    }
    s += ", " + positionWords(n.start, w.timeMap);
    s += ", length " + lengthWords(n.duration, n.start, w.timeMap);
    s += ", velocity " + std::to_string(n.velocity);
    if (w.trackNumber > 0) {
        s += ", track " + std::to_string(w.trackNumber);
        if (!w.trackName.empty()) s += " " + w.trackName;
    } else {
        s += ", track ID " + std::to_string(n.trackId);
    }
    if (st.cursor) s += ", note cursor";
    if (st.selected) s += ", selected";
    if (st.locked) s += ", locked";
    if (st.context) s += ", context, not editable";
    if (st.outsideView) s += ", outside the view";
    return s;
}

RegionLockState regionLockState(const std::vector<RegionLock>& locks, const NoteItem& n) {
    RegionLockState out;
    const Tick end = n.start + std::max<Tick>(n.duration, 1);
    const RegionLock* best = nullptr;
    for (const auto& l : locks) {  // stored sorted by id
        if (!(l.kinds & kRegionNotes) || !regionLockCovers(l, n.trackId)) continue;
        if (!(n.start < l.end && end > l.start)) continue;
        if (!best || (l.aspect == "all" && best->aspect != "all")) best = &l;
        if (best->aspect == "all") break;
    }
    if (!best) return out;
    out.protects = true;
    out.full = best->aspect == "all";
    const char* what = best->aspect == "time" ? "start and length locked" : best->aspect == "edit" ? "pitch and velocity locked" : "locked";
    out.words = std::string(what) + " by a region lock: " + best->reason;
    return out;
}

AccessibleNoteList accessibleNotes(const Scene& scene, const LayerOrder& order, const Viewport& vp, const EditScope& scope,
                                   const std::vector<StableId>& selected, StableId cursor, std::size_t cap) {
    AccessibleNoteList out;
    const auto makeEntry = [&](const NoteItem& n) {
        AccessibleNote a;
        a.noteId = n.noteId;
        a.trackId = n.trackId;
        a.rect = vp.noteRect(n);
        a.states.cursor = n.noteId == cursor && cursor != 0;
        a.states.selected = std::binary_search(selected.begin(), selected.end(), n.noteId);
        a.states.locked = n.locked;
        a.states.context = !scope.contains(n.trackId);
        return a;
    };
    std::vector<std::pair<const NoteItem*, AccessibleNote>> found;
    const TickRange ticks = vp.visibleTicks();
    const PitchRange pitches = vp.visiblePitches();
    std::vector<std::uint32_t> idx;
    for (const TrackItems& t : scene.tracks()) {
        const LayerView* lv = order.find(t.trackId);
        if (!lv || !lv->visible) continue;
        idx.clear();
        t.query(ticks, pitches, idx);
        for (std::uint32_t i : idx) {
            const NoteItem& n = t.items[i];
            AccessibleNote a = makeEntry(n);
            if (intersectsView(a.rect, vp)) found.emplace_back(&n, a);
        }
    }
    std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) {
        const NoteItem& a = *x.first;
        const NoteItem& b = *y.first;
        if (a.start != b.start) return a.start < b.start;
        if (a.pitch != b.pitch) return a.pitch > b.pitch;
        if (a.trackId != b.trackId) return a.trackId < b.trackId;
        return a.noteId < b.noteId;
    });
    out.inView = found.size();
    out.capped = found.size() > cap;
    out.listed = std::min(found.size(), cap);
    bool cursorListed = false;
    for (std::size_t i = 0; i < found.size() && i < cap; ++i) {
        out.notes.push_back(found[i].second);
        cursorListed = cursorListed || found[i].second.states.cursor;
    }
    if (cursor != 0 && !cursorListed) {
        for (const auto& f : found)  // in view but beyond the cap
            if (f.first->noteId == cursor) {
                out.notes.push_back(f.second);
                cursorListed = true;
            }
        if (!cursorListed)
            if (const NoteItem* n = scene.findNote(cursor)) {
                const LayerView* lv = order.find(n->trackId);
                if (lv && lv->visible) {
                    AccessibleNote a = makeEntry(*n);
                    a.states.outsideView = true;
                    out.notes.push_back(a);
                }
            }
    }
    return out;
}

std::string accessibleSummary(const AccessibleNoteList& list, std::string_view cursorWords, std::size_t selectedCount,
                              std::string_view activeTrackWords) {
    std::string s = cursorWords.empty() ? std::string("No note cursor.") : "Note cursor: " + std::string(cursorWords) + ".";
    s += " " + plural(std::int64_t(selectedCount), "note", "notes") + " selected.";
    s += " Active track: " + std::string(activeTrackWords) + ".";
    s += " " + plural(std::int64_t(list.inView), "note", "notes") + " in view";
    if (list.capped) s += "; first " + std::to_string(list.listed) + " listed";
    return s + ".";
}

StableId nextEditableLayer(const Scene& scene, const LayerOrder& order, StableId from, int step) {
    std::vector<StableId> cand;
    for (const TrackItems& t : scene.tracks()) {
        const LayerView* lv = order.find(t.trackId);
        if (lv && lv->visible && lv->editable) cand.push_back(t.trackId);
    }
    if (cand.empty()) return 0;
    const auto it = std::find(cand.begin(), cand.end(), from);
    if (it == cand.end()) return step >= 0 ? cand.front() : cand.back();
    const auto n = std::int64_t(cand.size());
    const std::int64_t i = std::int64_t(it - cand.begin());
    const std::int64_t s = step >= 0 ? 1 : -1;
    return cand[std::size_t(((i + s) % n + n) % n)];
}

}  // namespace mg::roll
