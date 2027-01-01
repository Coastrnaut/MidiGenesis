// Layered piano roll gesture controller (MG-413). Qt-free.
#include "midigenesis/pianoroll/gesture.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <tuple>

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
    r.chose = true;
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

bool RollGesture::setShownRows(const Scene* scene, const std::vector<int>& rows) {
    const std::vector<NoteTarget> before = selection_;
    rows_ = rows;
    if (scene) syncSelection(*scene);
    return selection_ != before;
}

void RollGesture::syncSelection(const Scene& scene) {
    if (state_ == State::Pressed || state_ == State::Dragging) cancel();  // MG-421: a song change ends a drag
    cancelPick();  // MG-415: a song change closes an open overlap list without applying anything
    std::erase_if(selection_, [&](const NoteTarget& t) {
        const NoteItem* n = scene.findNote(t.noteId);
        return !n || n->trackId != t.trackId || !scope_.contains(t.trackId) || !pitchShown(rows_, n->pitch);
    });
    // MG-419: a cursor on a note that no longer exists (or left the scope) is dropped.
    if (cursor_) {
        const NoteItem* c = scene.findNote(cursor_);
        if (!c || !scope_.contains(c->trackId) || !pitchShown(rows_, c->pitch)) cursor_ = 0;
    }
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
    // MG-420: in the draw tool a press that does not hit an editable note of the scope starts a new note.
    if (tool_ == RollTool::Draw) {
        bool onEditable = false;
        if (!scope_.empty()) {
            const HitPolicy pol = scope_.mode == EditMode::Focus ? HitPolicy::ActiveTrackOnly : HitPolicy::AllEditable;
            for (const auto& cand : hitTest(scene, order, vp, x, y, pol).candidates)
                onEditable |= cand.editable && scope_.contains(cand.trackId);
        }
        if (!onEditable) return startDraw(scene, vp, x, y);
    }
    // MG-5334: a locked track is told as such: its code gives the step that unlocks it.
    const auto lockedOut = [&](StableId trackId) {
        return std::any_of(scope_.excluded.begin(), scope_.excluded.end(),
                           [&](const ScopeExclusion& ex) { return ex.trackId == trackId && ex.reason == "track_locked"; });
    };
    if (scope_.empty()) {
        for (const auto& ex : scope_.excluded)
            if (lockedOut(ex.trackId)) return refuse("pianoroll.track_locked", "Nothing can be edited here: track " + id(ex.trackId) + " is locked.");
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
        for (const auto& c : ins.candidates)  // MG-5334: a track that was chosen and is locked comes before one that wasn't chosen
            if (lockedOut(c.trackId)) return refuse("pianoroll.track_locked", "Track " + id(c.trackId) + " is locked.");
        for (const auto& c : ins.candidates) {
            if (scope_.contains(c.trackId)) continue;
            const std::string how = scope_.mode == EditMode::Focus
                                        ? "Make track " + id(c.trackId) + " active to edit it."
                                        : "Track " + id(c.trackId) + " is not in the edit scope.";
            return refuse("pianoroll.ghost_not_editable",
                          "Note " + id(c.noteId) + " belongs to track " + id(c.trackId) + " (context). " + how);
        }
        // Empty space (MG-419): start a lasso, or a time range with Alt. A plain press clears the selection first (as
        // before MG-419); Shift adds and Ctrl toggles what the lasso covers on release.
        preSelection_ = selection_;  // MG-2161: comes back when the lasso is given up, as after a given-up drag
        const bool cleared = !additive && !shift_ && !selection_.empty();
        if (cleared) selection_.clear();
        if (!additive && !shift_) timeRange_ = {};
        state_ = State::Marquee;
        marqueeRange_ = alt_;
        marqueeMode_ = additive ? SelectMode::Toggle : shift_ ? SelectMode::Add : SelectMode::Replace;
        marqueeBase_ = selection_;
        pressX_ = curX_ = x;
        pressY_ = curY_ = y;
        GestureResult result = changed(cleared);
        result.chose = cleared;  // MG-4079: a lasso has only begun
        return result;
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
    if (shift_ && !additive) {  // MG-419: Shift+click adds the note (no toggle, no drag)
        selection_ = combineSelection(selection_, {{target.noteId, target.trackId}}, SelectMode::Add);
        return changed(selection_ != before);
    }
    if (additive) {
        select({target.noteId, target.trackId}, true);
        return changed(selection_ != before);
    }
    if (const NoteItem* tn = scene.findNote(target.noteId)) setDefaultVelocity(tn->velocity);  // MG-420
    const bool inSel = std::any_of(selection_.begin(), selection_.end(), [&](const NoteTarget& t) { return t.noteId == target.noteId; });
    preSelection_ = before;  // MG-421: restored if this press or drag is cancelled
    if (!inSel) select({target.noteId, target.trackId}, false);
    state_ = State::Pressed;
    pressKind_ = target.part == HitPart::ResizeEnd     ? EditKind::Resize
                 : target.part == HitPart::ResizeStart ? EditKind::ResizeStart
                                                       : EditKind::Move;
    pressNote_ = target.noteId;
    pressX_ = x;
    pressY_ = y;
    GestureResult result = changed(selection_ != before);
    result.chose = !inSel;  // MG-4079: a note that is selected already may be dragged now, which is an edit; see release()
    return result;
}

void RollGesture::move(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (state_ == State::Idle) return;
    if (state_ == State::Drawing) {  // MG-420: lengthen the preview; leaving the pitch range cancels
        const int p = vp.pitchAtY(y);
        if (p < kMinPitch || p > kMaxPitch) {
            cancel();
            return;
        }
        curX_ = x;
        curY_ = y;
        if (lastLength_ > 0 && std::abs(x - pressX_) <= kDragThresholdPx) {  // MG-1560: not dragged yet
            draw_.duration = std::clamp<Tick>(lastLength_, 1, kMaxTick - draw_.start);
            return;
        }
        const Tick tp = std::clamp<Tick>(vp.firstTickAtX(x), 0, kMaxTick);
        const Tick end = snapping() ? snapTick(tp, snap_.division, *snapMap_) : tp;
        draw_.duration = std::clamp<Tick>(end - draw_.start, draw_.minDuration, kMaxTick - draw_.start);
        return;
    }
    if (state_ == State::Marquee) {  // MG-419: the lasso rectangle is the only preview
        curX_ = x;
        curY_ = y;
        return;
    }
    if (state_ == State::Pressed && std::abs(x - pressX_) <= kDragThresholdPx && std::abs(y - pressY_) <= kDragThresholdPx) return;
    state_ = State::Dragging;
    Tick dt = vp.firstTickAtX(x) - vp.firstTickAtX(pressX_);
    int dp = vp.dragPitchAtY(y) - vp.dragPitchAtY(pressY_);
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
    preview_.axis = Axis::None;
    if (!preview_.active) return;
    // MG-417: snap the pressed note's start (Move, ResizeStart) or end (Resize) from the total displacement (never
    // accumulated).
    const NoteItem* anchor = snapping() ? scene.findNote(pressNote_) : nullptr;
    if (pressKind_ == EditKind::Move) {
        // MG-421: with the constraint held only the axis with the larger pixel displacement changes (ties: time).
        // MG-1564: with the first-axis lock the axis is decided once and stays.
        const std::int64_t across = std::abs(x - pressX_), up = std::abs(y - pressY_);
        const Axis larger = across >= up ? Axis::Time : Axis::Pitch;
        if (firstAxisLock_ && firstAxis_ == Axis::None && std::max(across, up) >= kAxisPx) firstAxis_ = larger;
        preview_.axis = firstAxisLock_ ? firstAxis_ : constrain_ ? larger : Axis::None;
        if (preview_.axis == Axis::Time) dp = 0;
        if (preview_.axis == Axis::Pitch) dt = 0;
        if (anchor && preview_.axis != Axis::Pitch) dt = snapTick(anchor->start + dt, snap_.division, *snapMap_) - anchor->start;
        preview_.deltaTick = std::clamp<Tick>(dt, -minStart, kMaxTick - maxEnd);
        preview_.deltaPitch = std::clamp(dp, kMinPitch - minPitch, kMaxPitch - maxPitch);
    } else if (pressKind_ == EditKind::ResizeStart) {
        // MG-421 start handle: the end stays; the pressed note's start lands on the grid (at most the last grid
        // position before its end) and every selected note keeps at least one tick.
        if (anchor) {
            Tick start = snapTick(anchor->start + dt, snap_.division, *snapMap_);
            start = std::min(start, gridFloor(anchor->end() - 1, snap_.division, *snapMap_));
            dt = start - anchor->start;
        }
        preview_.deltaTick = std::clamp<Tick>(dt, -minStart, minDur - 1);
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
    } else if (kind == EditKind::ResizeStart) {
        e.deltaTick = preview_.deltaTick;
    } else if (kind == EditKind::Resize) {
        e.deltaDuration = preview_.deltaDuration;
    }
    return e;
}

GestureResult RollGesture::release(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (state_ == State::Idle) return {};
    if (state_ == State::Drawing) {
        move(scene, vp, x, y);
        GestureResult r;
        if (state_ == State::Drawing && draw_.active) {
            r.kind = GestureResult::Kind::Edit;
            r.edit.kind = EditKind::Create;
            r.edit.scopeToken = scope_.token();
            r.edit.creations = {{draw_.trackId, draw_.start, draw_.duration, draw_.pitch, draw_.velocity}};
            defaultVelocity_ = draw_.velocity;
        }
        reset();
        return r;
    }
    if (state_ == State::Marquee) {
        curX_ = x;
        curY_ = y;
        const bool dragged = std::abs(x - pressX_) > kDragThresholdPx || std::abs(y - pressY_) > kDragThresholdPx;
        GestureResult r;
        if (dragged) {
            const PixelRect rc = marqueeRect();
            const TickRange span{vp.firstTickAtX(rc.x), vp.firstTickAtX(rc.x + rc.w)};
            if (marqueeRange_) timeRange_ = {std::clamp<Tick>(span.begin, 0, kMaxTick), std::clamp<Tick>(span.end, 0, kMaxTick)};
            const std::vector<NoteTarget> picked =
                marqueeRange_ ? notesStartingIn(scene, scope_, span, rows_)
                              : notesInRect(scene, scope_, vp, rc);
            std::vector<NoteTarget> next = combineSelection(marqueeBase_, picked, marqueeMode_);
            const bool c = next != selection_;
            selection_ = std::move(next);
            r = changed(c);
        }
        reset();
        return r;
    }
    move(scene, vp, x, y);
    GestureResult r;
    const bool nonzero = preview_.active && (preview_.deltaTick != 0 || preview_.deltaPitch != 0 || preview_.deltaDuration != 0);
    if (state_ == State::Dragging && nonzero) {
        r.kind = GestureResult::Kind::Edit;
        r.edit = makeEdit(pressKind_);
        rememberLength(scene, pressNote_, r.edit);
    }
    r.chose = state_ == State::Pressed;  // MG-4079: a click without a drag chooses what is selected there
    // MG-2888 (ruling 615, later spec; US1 "bars 1 and 2 chosen and note 3 clicked ... seven notes are unchanged"): a click
    // without a drag on one of several selected notes chooses that note alone. A drag still moves all of them.
    if (state_ == State::Pressed && selection_.size() > 1) {
        const auto it = std::find_if(selection_.begin(), selection_.end(), [&](const NoteTarget& t) { return t.noteId == pressNote_; });
        if (it != selection_.end()) {
            selection_ = {*it};
            r.kind = GestureResult::Kind::SelectionChanged;
        }
    }
    reset();
    return r;
}

void RollGesture::reset() {
    draw_ = DrawPreview{};
    state_ = State::Idle;
    preview_ = DragPreview{};
    pressNote_ = 0;
    preSelection_.clear();
    constrain_ = false;
    firstAxis_ = Axis::None;
}

bool RollGesture::cancel() {
    // MG-421: a cancelled note press, drag or lasso leaves the selection as it was before the press.
    bool restored = false;
    if ((state_ == State::Pressed || state_ == State::Dragging || state_ == State::Marquee) && selection_ != preSelection_) {
        selection_ = preSelection_;
        restored = true;
    }
    reset();
    return restored;
}

bool RollGesture::forgetSong() {
    cancelPick();
    const bool had = !selection_.empty() || !preSelection_.empty();
    reset();
    selection_.clear();
    marqueeBase_.clear();
    cursor_ = 0;
    timeRange_ = {};
    lastLength_ = 0;
    return had;
}

GestureResult RollGesture::refuseWithoutSelection() const {
    if (scope_.empty())  // MG-5334: nothing can be selected in a locked track, so the lock is the reason
        for (const auto& ex : scope_.excluded)
            if (ex.reason == "track_locked") return refuse("pianoroll.track_locked", "Nothing can be edited here: track " + id(ex.trackId) + " is locked.");
    return refuse("pianoroll.empty_selection", "Nothing is selected.");
}

GestureResult RollGesture::deleteSelection() {
    cancel();
    if (selection_.empty()) return refuseWithoutSelection();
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
            if (!n.locked && pitchShown(rows_, n.pitch)) all.push_back({n.noteId, n.trackId});
    }
    std::sort(all.begin(), all.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
    const bool c = all != selection_;
    selection_ = std::move(all);
    return changed(c);
}

GestureResult RollGesture::nudge(const Scene& scene, Tick deltaTick, int deltaPitch) {
    cancel();
    if (selection_.empty()) return refuseWithoutSelection();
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
        rememberLength(scene, selection_.front().noteId, r.edit);
    }
    preview_ = DragPreview{};
    return r;
}

PixelRect RollGesture::marqueeRect() const {
    const std::int64_t x0 = std::min(pressX_, curX_), x1 = std::max(pressX_, curX_);
    const std::int64_t y0 = std::min(pressY_, curY_), y1 = std::max(pressY_, curY_);
    return {x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

GestureResult RollGesture::stepCursor(const Scene& scene, CursorStep step, bool extend) {
    cancel();
    cursor_ = roll::stepCursor(scene, scope_, cursor_, step, rows_);
    const NoteItem* n = cursor_ ? scene.findNote(cursor_) : nullptr;
    if (!n) return {};
    const std::vector<NoteTarget> before = selection_;
    const NoteTarget t{n->noteId, n->trackId};
    if (n->locked) {  // MG-1564: a stop to read; it is never selected, so no edit key can reach it
        if (!extend) selection_.clear();
        return changed(selection_ != before);
    }
    selection_ = extend ? combineSelection(selection_, {t}, SelectMode::Add) : std::vector<NoteTarget>{t};
    return changed(selection_ != before);
}

GestureResult RollGesture::toggleCursor(const Scene& scene) {
    cancel();
    const NoteItem* n = cursor_ ? scene.findNote(cursor_) : nullptr;
    if (!n || n->locked || !scope_.contains(n->trackId) || !pitchShown(rows_, n->pitch)) return {};
    selection_ = combineSelection(selection_, {{n->noteId, n->trackId}}, SelectMode::Toggle);
    return changed(true);
}

GestureResult RollGesture::focusNote(const Scene& scene, StableId noteId) {
    const NoteItem* n = scene.findNote(noteId);
    if (!n || !scope_.contains(n->trackId) || !pitchShown(rows_, n->pitch)) return {};
    const bool moved = cursor_ != noteId;
    cursor_ = noteId;
    GestureResult r = changed(moved);
    r.chose = false;  // MG-4079: only the cursor moved
    return r;
}

GestureResult RollGesture::extendCursorTo(const Scene& scene, bool first) {
    cancel();
    const std::vector<NoteTarget> order = scopeOrder(scene, scope_, rows_);
    if (order.empty()) return {};
    // From the cursor's note, which may be a locked one (MG-1564); without a cursor the whole order.
    const NoteItem* c = cursor_ ? scene.findNote(cursor_) : nullptr;
    const auto key = [](const NoteItem& n) { return std::make_tuple(n.start, n.pitch, n.noteId); };
    std::vector<NoteTarget> picked;
    for (const NoteTarget& t : order) {
        const NoteItem* n = scene.findNote(t.noteId);
        if (!c || (first ? key(*n) <= key(*c) : key(*n) >= key(*c))) picked.push_back(t);
    }
    std::sort(picked.begin(), picked.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
    cursor_ = first ? order.front().noteId : order.back().noteId;
    const std::vector<NoteTarget> before = selection_;
    selection_ = combineSelection(selection_, picked, SelectMode::Add);
    return changed(selection_ != before);
}

GestureResult RollGesture::clearSelection() {
    cancel();
    timeRange_ = {};
    if (selection_.empty()) return {};
    selection_.clear();
    return changed(true);
}

GestureResult RollGesture::extendTimeRange(const Scene& scene, int steps) {
    cancel();
    TickRange r = timeRange_;
    if (r.empty()) {
        r = {kMaxTick, 0};
        for (const NoteTarget& t : selection_)
            if (const NoteItem* n = scene.findNote(t.noteId)) r = {std::min(r.begin, n->start), std::max(r.end, n->end())};
    }
    if (r.empty()) return refuse("pianoroll.no_time_range", "Select notes first, or hold Alt and drag over empty space to set a time range.");
    const Tick beat = snapMap_ ? snapMap_->ppq() : 480;
    const auto next = [&](Tick t) { return snapping() ? gridNext(t, snap_.division, *snapMap_) : t + beat; };
    const auto before = [&](Tick t) { return t <= 0 ? Tick(0) : snapping() ? gridFloor(t - 1, snap_.division, *snapMap_) : t - beat; };
    for (int i = 0; i < std::abs(steps); ++i) r.end = steps > 0 ? next(r.end) : before(r.end);
    r.end = std::min(std::max(r.end, next(r.begin)), kMaxTick);
    timeRange_ = r;
    const std::vector<NoteTarget> was = selection_;
    selection_ = notesStartingIn(scene, scope_, r, rows_);
    return changed(selection_ != was);
}

void RollGesture::rememberLength(const Scene& scene, StableId note, const NoteEdit& edit) {
    const NoteItem* n = scene.findNote(note);
    if (!n) return;
    Tick length = n->duration;
    if (edit.kind == EditKind::Resize) length += edit.deltaDuration;
    if (edit.kind == EditKind::ResizeStart) length -= edit.deltaTick;
    lastLength_ = std::max<Tick>(1, length);
}

GestureResult RollGesture::selectIds(const Scene& scene, const std::vector<StableId>& ids, SelectMode mode, IdSelection* report) {
    cancel();
    IdSelection r = resolveIds(scene, scope_, ids, rows_);
    const std::vector<NoteTarget> before = selection_;
    selection_ = combineSelection(selection_, r.selected, mode);
    if (report) *report = std::move(r);
    return changed(selection_ != before);
}

GestureResult RollGesture::refuseDraw() const {
    std::string why = "no_active";
    for (const auto& ex : scope_.excluded)
        if (ex.trackId == activeTrack_) why = ex.reason;
    if (activeTrack_ && why == "no_active" && !scope_.contains(activeTrack_)) why = "not in the edit scope";
    const std::string msg = "Cannot draw into track " + id(activeTrack_) + ": " + why + ".";
    return refuse(why == "track_locked" ? "pianoroll.track_locked" : "pianoroll.no_edit_scope", msg);
}

namespace {
Tick beatTicks(const TimeMap* map) { return map ? Tick(map->ppq()) : Tick(480); }
}  // namespace

GestureResult RollGesture::startDraw(const Scene&, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (!activeTrack_ || !scope_.contains(activeTrack_)) return refuseDraw();
    const int pitch = vp.pitchAtY(y);
    if (pitch < kMinPitch || pitch > kMaxPitch)
        return refuse("pianoroll.create_out_of_range", "There is no pitch here to draw a note on.");
    const Tick t = std::clamp<Tick>(vp.firstTickAtX(x), 0, kMaxTick - 1);
    const bool snap = snapping();
    const Tick start = snap ? std::min(gridFloor(t, snap_.division, *snapMap_), kMaxTick - 1) : t;
    Tick len = snap ? gridNext(start, snap_.division, *snapMap_) - start : beatTicks(snapMap_);
    len = std::clamp<Tick>(len, 1, kMaxTick - start);
    const Tick initial = lastLength_ > 0 ? std::clamp<Tick>(lastLength_, 1, kMaxTick - start) : len;  // MG-1560
    draw_ = DrawPreview{true, activeTrack_, start, initial, len, pitch, defaultVelocity_};
    state_ = State::Drawing;
    pressX_ = curX_ = x;
    pressY_ = curY_ = y;
    return {};
}

GestureResult RollGesture::createAtCursor(const Scene& scene, const Viewport& vp) {
    cancel();
    if (!activeTrack_ || !scope_.contains(activeTrack_)) return refuseDraw();
    const NoteItem* c = cursor_ ? scene.findNote(cursor_) : nullptr;
    const bool snap = snapping();
    Tick start = 0;
    int pitch = 60;
    if (c) {
        start = snap ? gridNext(c->start, snap_.division, *snapMap_) : c->start + beatTicks(snapMap_);
        pitch = c->pitch;
    } else {
        const Tick left = std::max<Tick>(0, vp.firstTickAtX(0));
        start = snap ? (left == 0 ? 0 : gridNext(left - 1, snap_.division, *snapMap_)) : left;
    }
    start = std::min(start, kMaxTick - 1);
    Tick len = snap ? gridNext(start, snap_.division, *snapMap_) - start : beatTicks(snapMap_);
    if (lastLength_ > 0) len = lastLength_;  // MG-1560
    len = std::clamp<Tick>(len, 1, kMaxTick - start);
    GestureResult r;
    r.kind = GestureResult::Kind::Edit;
    r.edit.kind = EditKind::Create;
    r.edit.scopeToken = scope_.token();
    r.edit.creations = {{activeTrack_, start, len, pitch, defaultVelocity_}};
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
    if (selection_.empty()) return refuseWithoutSelection();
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

GestureResult RollGesture::resizeEdge(const Scene& scene, Edge edge, int steps) {
    cancel();
    if (selection_.empty()) return refuseWithoutSelection();
    const NoteItem* anchor = nullptr;  // earliest start; ties: lowest ID (the selection is ID-ordered)
    Tick minStart = std::numeric_limits<Tick>::max(), maxEnd = 0, minDur = std::numeric_limits<Tick>::max();
    StableId shortest = 0;
    for (const auto& t : selection_)
        if (const NoteItem* n = scene.findNote(t.noteId)) {
            if (!anchor || n->start < anchor->start) anchor = n;
            minStart = std::min(minStart, n->start);
            maxEnd = std::max(maxEnd, n->end());
            if (n->duration < minDur) {
                minDur = n->duration;
                shortest = n->noteId;
            }
        }
    if (!anchor || steps == 0) return {};
    Tick delta = 0;
    const Tick from = edge == Edge::Start ? anchor->start : anchor->end();
    if (snapping()) {
        Tick pos = from;
        for (int i = 0; i < std::abs(steps); ++i)
            pos = steps > 0 ? gridNext(pos, snap_.division, *snapMap_) : (pos <= 0 ? 0 : gridFloor(pos - 1, snap_.division, *snapMap_));
        delta = pos - from;
    } else {
        delta = Tick(steps) * beatTicks(snapMap_);
    }
    const auto tooShort = [&] {
        return refuse("pianoroll.edit_nonpositive_length",
                      "Note " + id(shortest) + " would be shorter than one tick; nothing was changed.");
    };
    GestureResult r;
    if (edge == Edge::Start) {
        delta = std::max(delta, -minStart);
        if (minDur - delta < 1) return tooShort();
        if (delta == 0) return {};
        r.kind = GestureResult::Kind::Edit;
        r.edit = makeEdit(EditKind::ResizeStart);
        r.edit.deltaTick = delta;
        rememberLength(scene, anchor->noteId, r.edit);
    } else {
        delta = std::min(delta, kMaxTick - maxEnd);
        if (minDur + delta < 1) return tooShort();
        if (delta == 0) return {};
        r.kind = GestureResult::Kind::Edit;
        r.edit = makeEdit(EditKind::Resize);
        r.edit.deltaDuration = delta;
        rememberLength(scene, anchor->noteId, r.edit);
    }
    return r;
}

namespace {
std::string signedNumber(std::int64_t v) { return (v >= 0 ? "+" : "") + std::to_string(v); }
}  // namespace

std::string describePreview(const DragPreview& p) {
    if (!p.active) return {};
    const std::string count = std::to_string(p.notes.size()) + (p.notes.size() == 1 ? " note" : " notes");
    if (p.kind == EditKind::Resize) return "Resize end of " + count + ": " + signedNumber(p.deltaDuration) + " ticks";
    if (p.kind == EditKind::ResizeStart) return "Resize start of " + count + ": " + signedNumber(p.deltaTick) + " ticks";
    std::string s = "Move " + count + ": " + signedNumber(p.deltaTick) + " ticks, " + signedNumber(p.deltaPitch) + " semitones";
    if (p.axis == Axis::Time) s += ", time only";
    else if (p.axis == Axis::Pitch) s += ", pitch only";
    return s;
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
        } else if (p.kind == EditKind::ResizeStart) {
            m.start += p.deltaTick;
            m.duration -= p.deltaTick;
        }
        out.push_back(vp.noteRect(m));
    }
    return out;
}

}  // namespace mg::roll
