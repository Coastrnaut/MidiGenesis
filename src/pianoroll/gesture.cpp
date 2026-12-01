// Layered piano roll gesture controller (MG-413). Qt-free.
#include "midigenesis/pianoroll/gesture.h"

#include <algorithm>
#include <cstdlib>
#include <limits>

namespace mg::roll {

namespace {

std::string id(StableId v) { return std::to_string(v); }

GestureResult refuse(const char* code, std::string message) {
    GestureResult r;
    r.kind = GestureResult::Kind::Refused;
    r.code = code;
    r.message = std::move(message);
    return r;
}

GestureResult changed(bool c) {
    GestureResult r;
    r.kind = c ? GestureResult::Kind::SelectionChanged : GestureResult::Kind::None;
    return r;
}

}  // namespace

void RollGesture::setScope(EditScope scope) {
    scope_ = std::move(scope);
    cancel();
    cancelPick();
    std::erase_if(selection_, [&](const NoteTarget& t) { return !scope_.contains(t.trackId); });
}

std::vector<StableId> RollGesture::selectedIds() const {
    std::vector<StableId> ids;
    for (const auto& t : selection_) ids.push_back(t.noteId);
    return ids;
}

void RollGesture::syncSelection(const Scene& scene) {
    cancelPick();  // MG-415: a song change closes an open overlap list without applying anything
    std::erase_if(selection_, [&](const NoteTarget& t) {
        const NoteItem* n = scene.findNote(t.noteId);
        return !n || n->trackId != t.trackId || !scope_.contains(t.trackId);
    });
}

void RollGesture::select(NoteTarget t, bool additive) {
    auto it = std::lower_bound(selection_.begin(), selection_.end(), t.noteId,
                               [](const NoteTarget& a, StableId b) { return a.noteId < b; });
    const bool present = it != selection_.end() && it->noteId == t.noteId;
    if (additive) {
        if (present) selection_.erase(it);
        else selection_.insert(it, t);
    } else {
        selection_ = {t};
    }
}

GestureResult RollGesture::press(const Scene& scene, const LayerOrder& order, const Viewport& vp, std::int64_t x,
                                 std::int64_t y, bool additive) {
    // MG-415: pressing again at the same pixel while the overlap list is open cycles it; elsewhere closes it.
    if (!picks_.empty() && x == pickX_ && y == pickY_) {
        cyclePick(1);
        GestureResult r;
        r.kind = GestureResult::Kind::Ambiguous;
        r.picks = picks_;
        return r;
    }
    cancelPick();
    cancel();
    if (scope_.empty()) {
        std::string why = scope_.excluded.empty() ? std::string("no_active") : scope_.excluded.front().reason;
        if (!scope_.excluded.empty() && scope_.excluded.front().trackId)
            why += " (track " + id(scope_.excluded.front().trackId) + ")";
        return refuse("pianoroll.no_edit_scope", "Nothing can be edited here: " + why + ".");
    }
    const HitPolicy policy = scope_.mode == EditMode::Focus ? HitPolicy::ActiveTrackOnly : HitPolicy::AllEditable;
    const HitResult h = hitTest(scene, order, vp, x, y, policy);
    std::vector<HitCandidate> inScope, editable;
    for (const auto& c : h.candidates)
        if (scope_.contains(c.trackId)) {
            inScope.push_back(c);
            if (c.editable) editable.push_back(c);
        }
    if (editable.empty()) {
        if (!inScope.empty())
            return refuse("pianoroll.note_locked", "Note " + id(inScope.front().noteId) + " is locked and cannot be changed.");
        const HitResult ins = hitTest(scene, order, vp, x, y, HitPolicy::Inspect);
        for (const auto& c : ins.candidates) {
            if (scope_.contains(c.trackId)) continue;
            const std::string how = scope_.mode == EditMode::Focus
                                        ? "Make track " + id(c.trackId) + " active to edit it."
                                        : "Track " + id(c.trackId) + " is not in the edit scope.";
            return refuse("pianoroll.ghost_not_editable",
                          "Note " + id(c.noteId) + " belongs to track " + id(c.trackId) + " (context). " + how);
        }
        // Empty space: a plain click clears the selection.
        if (additive || selection_.empty()) return changed(false);
        selection_.clear();
        return changed(true);
    }
    // MG-415: never guess between overlapping editable notes. With two or more candidates the press uses a candidate
    // that is already selected; if none is (or the press is additive), the musician picks from a list first.
    auto isSelected = [&](StableId nid) {
        return std::any_of(selection_.begin(), selection_.end(), [&](const NoteTarget& t) { return t.noteId == nid; });
    };
    const HitCandidate* chosen = &editable.front();
    if (editable.size() >= 2) {
        auto sel = std::find_if(editable.begin(), editable.end(), [&](const HitCandidate& c) { return isSelected(c.noteId); });
        if (additive || sel == editable.end()) {
            for (const auto& c : editable)
                if (const NoteItem* n = scene.findNote(c.noteId)) picks_.push_back({c.noteId, c.trackId, describeCandidate(*n)});
            pickIndex_ = 0;
            pickAdditive_ = additive;
            pickX_ = x;
            pickY_ = y;
            GestureResult r;
            r.kind = GestureResult::Kind::Ambiguous;
            r.picks = picks_;
            r.message = std::to_string(picks_.size()) + " notes overlap here; choose one.";
            return r;
        }
        chosen = &*sel;
    }
    const HitCandidate& target = *chosen;
    const std::vector<NoteTarget> before = selection_;
    if (additive) {
        select({target.noteId, target.trackId}, true);
        return changed(selection_ != before);
    }
    const bool inSel = std::any_of(selection_.begin(), selection_.end(), [&](const NoteTarget& t) { return t.noteId == target.noteId; });
    if (!inSel) select({target.noteId, target.trackId}, false);
    state_ = State::Pressed;
    pressKind_ = target.part == HitPart::ResizeEnd ? EditKind::Resize : EditKind::Move;
    pressNote_ = target.noteId;
    pressX_ = x;
    pressY_ = y;
    return changed(selection_ != before);
}

void RollGesture::move(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (state_ == State::Idle) return;
    if (state_ == State::Pressed && std::abs(x - pressX_) <= kDragThresholdPx && std::abs(y - pressY_) <= kDragThresholdPx) return;
    state_ = State::Dragging;
    Tick dt = vp.firstTickAtX(x) - vp.firstTickAtX(pressX_);
    int dp = vp.pitchAtY(y) - vp.pitchAtY(pressY_);
    Tick minStart = std::numeric_limits<Tick>::max(), maxEnd = 0, minDur = std::numeric_limits<Tick>::max();
    int minPitch = kMaxPitch, maxPitch = kMinPitch;
    preview_.notes.clear();
    for (const auto& t : selection_) {
        const NoteItem* n = scene.findNote(t.noteId);
        if (!n) continue;
        preview_.notes.push_back(n->noteId);
        minStart = std::min(minStart, n->start);
        maxEnd = std::max(maxEnd, n->end());
        minDur = std::min(minDur, n->duration);
        minPitch = std::min(minPitch, n->pitch);
        maxPitch = std::max(maxPitch, n->pitch);
    }
    preview_.active = !preview_.notes.empty();
    preview_.kind = pressKind_;
    preview_.deltaTick = preview_.deltaDuration = 0;
    preview_.deltaPitch = 0;
    if (!preview_.active) return;
    // MG-417: snap the pressed note's start (Move) or end (Resize) from the total displacement (never accumulated).
    const NoteItem* anchor = snapping() ? scene.findNote(pressNote_) : nullptr;
    if (pressKind_ == EditKind::Move) {
        if (anchor) dt = snapTick(anchor->start + dt, snap_.division, *snapMap_) - anchor->start;
        preview_.deltaTick = std::clamp<Tick>(dt, -minStart, kMaxTick - maxEnd);
        preview_.deltaPitch = std::clamp(dp, kMinPitch - minPitch, kMaxPitch - maxPitch);
    } else {
        if (anchor) {
            Tick end = snapTick(anchor->end() + dt, snap_.division, *snapMap_);
            if (end <= anchor->start) end = gridNext(anchor->start, snap_.division, *snapMap_);  // >= one grid step
            dt = end - anchor->end();
        }
        preview_.deltaDuration = std::clamp<Tick>(dt, 1 - minDur, kMaxTick - maxEnd);
    }
}

NoteEdit RollGesture::makeEdit(EditKind kind) const {
    NoteEdit e;
    e.kind = kind;
    e.targets = selection_;
    e.scopeToken = scope_.token();
    if (kind == EditKind::Move) {
        e.deltaTick = preview_.deltaTick;
        e.deltaPitch = preview_.deltaPitch;
    } else if (kind == EditKind::Resize) {
        e.deltaDuration = preview_.deltaDuration;
    }
    return e;
}

GestureResult RollGesture::release(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (state_ == State::Idle) return {};
    move(scene, vp, x, y);
    GestureResult r;
    const bool nonzero = preview_.active && (preview_.deltaTick != 0 || preview_.deltaPitch != 0 || preview_.deltaDuration != 0);
    if (state_ == State::Dragging && nonzero) {
        r.kind = GestureResult::Kind::Edit;
        r.edit = makeEdit(pressKind_);
    }
    cancel();
    return r;
}

void RollGesture::cancel() {
    state_ = State::Idle;
    preview_ = DragPreview{};
    pressNote_ = 0;
}

GestureResult RollGesture::deleteSelection() {
    cancel();
    if (selection_.empty()) return refuse("pianoroll.empty_selection", "Nothing is selected.");
    GestureResult r;
    r.kind = GestureResult::Kind::Edit;
    r.edit = makeEdit(EditKind::Delete);
    return r;
}

GestureResult RollGesture::selectAll(const Scene& scene) {
    cancel();
    std::vector<NoteTarget> all;
    for (const auto& t : scene.tracks()) {
        if (!scope_.contains(t.trackId)) continue;
        for (const auto& n : t.items)
            if (!n.locked) all.push_back({n.noteId, n.trackId});
    }
    std::sort(all.begin(), all.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
    const bool c = all != selection_;
    selection_ = std::move(all);
    return changed(c);
}

GestureResult RollGesture::nudge(const Scene& scene, Tick deltaTick, int deltaPitch) {
    cancel();
    if (selection_.empty()) return refuse("pianoroll.empty_selection", "Nothing is selected.");
    Tick minStart = std::numeric_limits<Tick>::max(), maxEnd = 0;
    int minPitch = kMaxPitch, maxPitch = kMinPitch;
    for (const auto& t : selection_)
        if (const NoteItem* n = scene.findNote(t.noteId)) {
            minStart = std::min(minStart, n->start);
            maxEnd = std::max(maxEnd, n->end());
            minPitch = std::min(minPitch, n->pitch);
            maxPitch = std::max(maxPitch, n->pitch);
        }
    if (maxEnd == 0) return {};
    preview_.kind = EditKind::Move;
    preview_.deltaTick = std::clamp<Tick>(deltaTick, -minStart, kMaxTick - maxEnd);
    preview_.deltaPitch = std::clamp(deltaPitch, kMinPitch - minPitch, kMaxPitch - maxPitch);
    GestureResult r;
    if (preview_.deltaTick != 0 || preview_.deltaPitch != 0) {
        r.kind = GestureResult::Kind::Edit;
        r.edit = makeEdit(EditKind::Move);
    }
    preview_ = DragPreview{};
    return r;
}

void RollGesture::setSnap(const SnapSettings& settings, const TimeMap* map) {
    snap_ = settings;
    snapMap_ = map;
}

GestureResult RollGesture::nudgeGrid(const Scene& scene, int steps) {
    const Tick beat = snapMap_ ? snapMap_->ppq() : 480;
    if (!snapping() || steps == 0) return nudge(scene, Tick(steps) * beat, 0);
    // Anchor: the selected note with the earliest start (ties: lowest ID; the selection is ID-ordered).
    const NoteItem* anchor = nullptr;
    for (const auto& t : selection_)
        if (const NoteItem* n = scene.findNote(t.noteId))
            if (!anchor || n->start < anchor->start) anchor = n;
    if (!anchor) return nudge(scene, 0, 0);
    Tick pos = anchor->start;
    for (int i = 0; i < std::abs(steps); ++i)
        pos = steps > 0 ? gridNext(pos, snap_.division, *snapMap_)
                        : (pos <= 0 ? 0 : gridFloor(pos - 1, snap_.division, *snapMap_));
    return nudge(scene, pos - anchor->start, 0);
}

GestureResult RollGesture::changeVelocity(const Scene& scene, int deltaVelocity) {
    cancel();
    if (selection_.empty()) return refuse("pianoroll.empty_selection", "Nothing is selected.");
    int minV = 127, maxV = 1;
    bool any = false;
    for (const auto& t : selection_)
        if (const NoteItem* n = scene.findNote(t.noteId)) {
            minV = std::min(minV, n->velocity);
            maxV = std::max(maxV, n->velocity);
            any = true;
        }
    if (!any) return {};
    const int dv = std::clamp(deltaVelocity, 1 - minV, 127 - maxV);
    GestureResult r;
    if (dv != 0) {
        r.kind = GestureResult::Kind::Edit;
        r.edit = makeEdit(EditKind::Velocity);
        r.edit.deltaVelocity = dv;
    }
    return r;
}

std::string pitchName(int pitch) {
    static const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int pc = ((pitch % 12) + 12) % 12;
    const int octave = (pitch - pc) / 12 - 1;
    return std::string(kNames[pc]) + std::to_string(octave);
}

std::string describeCandidate(const NoteItem& n) {
    std::string s = "Note " + id(n.noteId) + ", track " + id(n.trackId) + ", " + pitchName(n.pitch) + " (" +
                    std::to_string(n.pitch) + "), ticks " + std::to_string(n.start) + "-" + std::to_string(n.end()) +
                    ", velocity " + std::to_string(n.velocity);
    if (n.locked) s += ", locked";
    return s;
}

void RollGesture::cyclePick(int step) {
    if (picks_.empty()) return;
    const auto n = std::int64_t(picks_.size());
    pickIndex_ = std::size_t(((std::int64_t(pickIndex_) + step) % n + n) % n);
}

void RollGesture::pickFirst() { pickIndex_ = 0; }

void RollGesture::pickLast() {
    if (!picks_.empty()) pickIndex_ = picks_.size() - 1;
}

GestureResult RollGesture::acceptPick(const Scene& scene) {
    if (picks_.empty()) return refuse("pianoroll.no_pick", "No overlap list is open.");
    const PickEntry e = picks_[pickIndex_];
    const bool additive = pickAdditive_;
    cancelPick();
    const NoteItem* n = scene.findNote(e.noteId);
    if (!n || n->trackId != e.trackId || n->locked || !scope_.contains(e.trackId))
        return refuse("pianoroll.pick_stale", "Note " + id(e.noteId) + " is no longer available; pick again.");
    select({e.noteId, e.trackId}, additive);
    return changed(true);
}

GestureResult RollGesture::pickNote(const Scene& scene, StableId noteId) {
    for (std::size_t i = 0; i < picks_.size(); ++i)
        if (picks_[i].noteId == noteId) {
            pickIndex_ = i;
            return acceptPick(scene);
        }
    return refuse("pianoroll.no_pick", "Note " + id(noteId) + " is not in the overlap list.");
}

void RollGesture::cancelPick() {
    picks_.clear();
    pickIndex_ = 0;
    pickAdditive_ = false;
}

std::vector<PixelRect> previewRects(const Scene& scene, const Viewport& vp, const DragPreview& p) {
    std::vector<PixelRect> out;
    if (!p.active) return out;
    for (StableId nid : p.notes) {
        const NoteItem* n = scene.findNote(nid);
        if (!n) continue;
        NoteItem m = *n;
        if (p.kind == EditKind::Move) {
            m.start += p.deltaTick;
            m.pitch += p.deltaPitch;
        } else if (p.kind == EditKind::Resize) {
            m.duration += p.deltaDuration;
        }
        out.push_back(vp.noteRect(m));
    }
    return out;
}

}  // namespace mg::roll
