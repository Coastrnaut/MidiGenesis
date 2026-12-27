// Layered piano roll selection tools (MG-419). Qt-free.
#include "midigenesis/pianoroll/select.h"

#include <algorithm>
#include <iterator>
#include <set>
#include <tuple>

namespace mg::roll {

namespace {

bool byId(const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; }

bool selectable(const EditScope& scope, const NoteItem& n, const std::vector<int>& rows) {
    return scope.contains(n.trackId) && !n.locked && pitchShown(rows, n.pitch);
}

bool intersects(const PixelRect& a, const PixelRect& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

auto orderKey(const NoteItem& n) { return std::make_tuple(n.start, n.pitch, n.noteId); }

std::vector<NoteTarget> ordered(const Scene& scene, const EditScope& scope, const std::vector<int>& rows, bool withLocked) {
    std::vector<const NoteItem*> v;
    for (const auto& t : scene.tracks())
        if (scope.contains(t.trackId))
            for (const auto& n : t.items)
                if ((withLocked || !n.locked) && pitchShown(rows, n.pitch)) v.push_back(&n);
    std::sort(v.begin(), v.end(), [](const NoteItem* a, const NoteItem* b) { return orderKey(*a) < orderKey(*b); });
    std::vector<NoteTarget> out;
    out.reserve(v.size());
    for (const NoteItem* n : v) out.push_back({n->noteId, n->trackId});
    return out;
}

}  // namespace

bool pitchShown(const std::vector<int>& rows, int pitch) { return rows.empty() || std::find(rows.begin(), rows.end(), pitch) != rows.end(); }

std::vector<NoteTarget> notesInRect(const Scene& scene, const EditScope& scope, const Viewport& vp, const PixelRect& r) {
    std::vector<NoteTarget> out;
    if (r.w <= 0 || r.h <= 0) return out;
    const TickRange ticks = vp.ticksCovering(r.x, r.x + r.w);
    // Rows touched by the rectangle (pitch decreases downwards); clamped to 0..127.
    PitchRange pitches{std::clamp(vp.pitchAtY(r.y + r.h - 1), kMinPitch, kMaxPitch), std::clamp(vp.pitchAtY(r.y), kMinPitch, kMaxPitch)};
    std::vector<std::uint32_t> idx;
    for (const auto& t : scene.tracks()) {
        if (!scope.contains(t.trackId)) continue;
        idx.clear();
        t.query(ticks, pitches, idx);  // interval index: candidates only
        for (std::uint32_t i : idx) {
            const NoteItem& n = t.items[i];
            if (selectable(scope, n, vp.rows) && intersects(vp.noteRect(n), r)) out.push_back({n.noteId, n.trackId});
        }
    }
    std::sort(out.begin(), out.end(), byId);
    return out;
}

std::vector<NoteTarget> notesStartingIn(const Scene& scene, const EditScope& scope, TickRange r, const std::vector<int>& rows) {
    std::vector<NoteTarget> out;
    if (r.end <= r.begin) return out;
    std::vector<std::uint32_t> idx;
    for (const auto& t : scene.tracks()) {
        if (!scope.contains(t.trackId)) continue;
        idx.clear();
        t.query(r, PitchRange{kMinPitch, kMaxPitch}, idx);  // overlapping candidates; keep those starting inside
        for (std::uint32_t i : idx) {
            const NoteItem& n = t.items[i];
            if (selectable(scope, n, rows) && n.start >= r.begin && n.start < r.end) out.push_back({n.noteId, n.trackId});
        }
    }
    std::sort(out.begin(), out.end(), byId);
    return out;
}

std::vector<NoteTarget> combineSelection(const std::vector<NoteTarget>& current, const std::vector<NoteTarget>& picked,
                                         SelectMode mode) {
    std::vector<NoteTarget> out;
    switch (mode) {
        case SelectMode::Replace: out = picked; break;
        case SelectMode::Add:
            std::set_union(current.begin(), current.end(), picked.begin(), picked.end(), std::back_inserter(out), byId);
            break;
        case SelectMode::Toggle:
            std::set_symmetric_difference(current.begin(), current.end(), picked.begin(), picked.end(), std::back_inserter(out), byId);
            break;
    }
    out.erase(std::unique(out.begin(), out.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId == b.noteId; }),
              out.end());
    return out;
}

std::vector<NoteTarget> scopeOrder(const Scene& scene, const EditScope& scope, const std::vector<int>& rows) {
    return ordered(scene, scope, rows, false);
}

std::vector<NoteTarget> cursorOrder(const Scene& scene, const EditScope& scope, const std::vector<int>& rows) {
    return ordered(scene, scope, rows, true);
}

StableId stepCursor(const Scene& scene, const EditScope& scope, StableId cursor, CursorStep step, const std::vector<int>& rows) {
    const std::vector<NoteTarget> order = cursorOrder(scene, scope, rows);
    if (order.empty()) return 0;
    std::size_t at = order.size();
    for (std::size_t i = 0; i < order.size(); ++i)
        if (order[i].noteId == cursor) at = i;
    if (at == order.size()) return step == CursorStep::Prev ? order.back().noteId : order.front().noteId;
    switch (step) {
        case CursorStep::Next: return at + 1 < order.size() ? order[at + 1].noteId : cursor;
        case CursorStep::Prev: return at > 0 ? order[at - 1].noteId : cursor;
        case CursorStep::Up:
        case CursorStep::Down: break;
    }
    const bool up = step == CursorStep::Up;
    const NoteItem* c = scene.findNote(cursor);
    const NoteItem* chord = nullptr;  // sounding at the cursor's start, nearest pitch in the direction
    const NoteItem* near = nullptr;   // otherwise: nearest start among higher/lower pitches
    for (const auto& t : order) {
        const NoteItem* n = scene.findNote(t.noteId);
        if (up ? n->pitch <= c->pitch : n->pitch >= c->pitch) continue;
        if (n->start <= c->start && n->end() > c->start) {
            if (!chord || (up ? n->pitch < chord->pitch : n->pitch > chord->pitch) ||
                (n->pitch == chord->pitch && orderKey(*n) < orderKey(*chord)))
                chord = n;
        }
        const auto dist = [&](const NoteItem* x) { return x->start > c->start ? x->start - c->start : c->start - x->start; };
        if (!near || dist(n) < dist(near) || (dist(n) == dist(near) && std::make_tuple(n->start, n->noteId) < std::make_tuple(near->start, near->noteId)))
            near = n;
    }
    if (chord) return chord->noteId;
    return near ? near->noteId : cursor;
}

IdSelection resolveIds(const Scene& scene, const EditScope& scope, const std::vector<StableId>& ids, const std::vector<int>& rows) {
    IdSelection r;
    std::set<StableId> seen;
    for (StableId id : ids) {
        if (!seen.insert(id).second) continue;
        const NoteItem* n = scene.findNote(id);
        if (!n) r.rejected.push_back({id, "missing"});
        else if (!scope.contains(n->trackId)) r.rejected.push_back({id, "out_of_scope"});
        else if (n->locked) r.rejected.push_back({id, "locked"});
        else if (!pitchShown(rows, n->pitch)) r.rejected.push_back({id, "hidden_row"});
        else r.selected.push_back({n->noteId, n->trackId});
    }
    std::sort(r.selected.begin(), r.selected.end(), byId);
    return r;
}

SelectionSummary selectionSummary(const std::vector<NoteTarget>& selection) {
    SelectionSummary s;
    std::set<StableId> tracks;
    for (const auto& t : selection) tracks.insert(t.trackId);
    s.notes = selection.size();
    s.tracks = tracks.size();
    if (s.notes == 0) {
        s.text = "No notes selected";
        return s;
    }
    s.text = std::to_string(s.notes) + (s.notes == 1 ? " note" : " notes") + " selected in " + std::to_string(s.tracks) +
             (s.tracks == 1 ? " track" : " tracks");
    if (s.notes <= kSummaryMaxIds) {
        s.text += ":";
        for (std::size_t i = 0; i < selection.size(); ++i)
            s.text += (i ? ", " : " ") + std::to_string(selection[i].noteId);
    }
    return s;
}

void SelectionHistory::record(const std::vector<NoteTarget>& now) {
    if (now == now_) return;
    if (past_.size() == kCapacity) past_.erase(past_.begin());
    past_.push_back(std::move(now_));
    now_ = now;
}

std::optional<std::vector<NoteTarget>> SelectionHistory::back(const Scene& scene, const EditScope& scope, const std::vector<int>& rows) {
    while (!past_.empty()) {
        const std::vector<NoteTarget> was = std::move(past_.back());
        past_.pop_back();
        std::vector<StableId> ids;
        for (const NoteTarget& t : was) ids.push_back(t.noteId);
        std::vector<NoteTarget> left = resolveIds(scene, scope, ids, rows).selected;
        if (left.empty() || left == now_) continue;
        now_ = left;
        return left;
    }
    return std::nullopt;
}

void SelectionHistory::clear() {
    now_.clear();
    past_.clear();
}

}  // namespace mg::roll
