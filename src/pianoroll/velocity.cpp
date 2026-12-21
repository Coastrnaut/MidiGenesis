// Layered piano roll velocity lane (MG-423). Qt-free.
#include "midigenesis/pianoroll/velocity.h"

#include <algorithm>
#include <cstdlib>
#include <tuple>

#include "midigenesis/pianoroll/gesture.h"  // pitchName
#include "midigenesis/pianoroll/select.h"   // pitchShown

namespace mg::roll {

int laneY(int velocity, int height) {
    const int h = std::max(2, height);
    const int v = std::clamp(velocity, kMinVelocity, kMaxVelocity);
    return (h - 1) - ((v - 1) * (h - 1) + 63) / 126;
}

int laneValueAt(std::int64_t y, int height) {
    const std::int64_t h = std::max(2, height);
    const std::int64_t yy = std::clamp<std::int64_t>(y, 0, h - 1);
    return int(1 + ((h - 1 - yy) * 126 + (h - 1) / 2) / (h - 1));
}

std::vector<VelocityBar> velocityBars(const Scene& scene, const LayerOrder& order, const Viewport& vp, const EditScope& scope,
                                      const std::vector<StableId>& selectedAscending) {
    std::vector<VelocityBar> out;
    std::size_t most = 0;  // MG-3081
    for (const LayerView& lv : order.layers)
        if (const TrackItems* t = lv.visible ? scene.track(lv.trackId) : nullptr) most += t->items.size();
    out.reserve(most);
    for (const LayerView& lv : order.layers) {
        if (!lv.visible) continue;
        const TrackItems* t = scene.track(lv.trackId);
        if (!t) continue;
        const bool context = !scope.contains(lv.trackId);
        for (const NoteItem& n : t->items) {
            const std::int64_t x = vp.xOfTick(n.start);
            if (x < 0 || x >= vp.width || !pitchShown(vp.rows, n.pitch)) continue;  // MG-1503: no bar for a note that the folded view hides
            VelocityBar b;
            b.noteId = n.noteId;
            b.trackId = n.trackId;
            b.x = x;
            b.velocity = n.velocity;
            b.context = context;
            b.editable = !context && !n.locked;  // a locked track is never in the scope
            b.selected = std::binary_search(selectedAscending.begin(), selectedAscending.end(), n.noteId);
            out.push_back(b);
        }
    }
    return out;
}

const VelocityBar* velocityBarAt(const std::vector<VelocityBar>& bars, std::int64_t x) {
    const VelocityBar* best = nullptr;
    for (const VelocityBar& b : bars) {
        if (!b.editable || std::llabs(b.x - x) > kVelocityHitPx) continue;
        if (!best) {
            best = &b;
            continue;
        }
        const auto key = [&](const VelocityBar& v) { return std::make_tuple(!v.selected, std::llabs(v.x - x), v.noteId); };
        if (key(b) < key(*best)) best = &b;
    }
    return best;
}

std::vector<NoteVelocity> velocityDelta(const Scene& scene, const std::vector<NoteTarget>& targets, int delta, bool perNote) {
    std::vector<NoteVelocity> out;
    int lo = kMaxVelocity, hi = kMinVelocity;
    for (const auto& t : targets)
        if (const NoteItem* n = scene.findNote(t.noteId)) {
            lo = std::min(lo, n->velocity);
            hi = std::max(hi, n->velocity);
        }
    const int groupDelta = std::clamp(delta, kMinVelocity - lo, kMaxVelocity - hi);
    for (const auto& t : targets)
        if (const NoteItem* n = scene.findNote(t.noteId))
            out.push_back({t.noteId, perNote ? std::clamp(n->velocity + delta, kMinVelocity, kMaxVelocity) : n->velocity + groupDelta});
    return out;
}

namespace {
// round(num / den) half away from zero, den > 0.
std::int64_t roundDiv(std::int64_t num, std::int64_t den) {
    return num >= 0 ? (2 * num + den) / (2 * den) : -((-2 * num + den) / (2 * den));
}
}  // namespace

std::vector<NoteVelocity> rampVelocities(const Scene& scene, const std::vector<NoteTarget>& targets, Tick t0, int v0, Tick t1, int v1) {
    std::vector<NoteVelocity> out;
    const Tick lo = std::min(t0, t1), hi = std::max(t0, t1);
    for (const auto& t : targets) {
        const NoteItem* n = scene.findNote(t.noteId);
        if (!n || n->start < lo || n->start > hi) continue;
        std::int64_t v = v1;
        if (t1 != t0) {
            std::int64_t num = std::int64_t(v1 - v0) * (n->start - t0);
            std::int64_t den = t1 - t0;
            if (den < 0) {
                num = -num;
                den = -den;
            }
            v = roundDiv(std::int64_t(v0) * den + num, den);  // the velocity value is rounded, not the step
        }
        out.push_back({t.noteId, int(std::clamp<std::int64_t>(v, kMinVelocity, kMaxVelocity))});
    }
    return out;
}

std::vector<NoteVelocity> rampSelection(const Scene& scene, const std::vector<NoteTarget>& targets) {
    const NoteItem* first = nullptr;
    const NoteItem* last = nullptr;
    for (const auto& t : targets)
        if (const NoteItem* n = scene.findNote(t.noteId)) {
            if (!first || n->start < first->start || (n->start == first->start && n->noteId < first->noteId)) first = n;
            if (!last || n->start > last->start || (n->start == last->start && n->noteId > last->noteId)) last = n;
        }
    if (!first) return {};
    return rampVelocities(scene, targets, first->start, first->velocity, last->start, last->velocity);
}

std::vector<NoteVelocity> rampByNoteOrder(const Scene& scene, const std::vector<NoteTarget>& targets) {
    std::vector<const NoteItem*> notes;
    for (const auto& t : targets)
        if (const NoteItem* n = scene.findNote(t.noteId)) notes.push_back(n);
    std::stable_sort(notes.begin(), notes.end(), [](const NoteItem* a, const NoteItem* b) {
        return std::tie(a->start, a->pitch, a->noteId) < std::tie(b->start, b->pitch, b->noteId);
    });
    std::vector<NoteVelocity> out;
    const std::int64_t last = std::int64_t(notes.size()) - 1;
    for (std::int64_t i = 0; i <= last; ++i) {
        const std::int64_t v0 = notes.front()->velocity, v1 = notes.back()->velocity;
        out.push_back({notes[std::size_t(i)]->noteId, int(last == 0 ? v0 : roundDiv(v0 * last + (v1 - v0) * i, last))});
    }
    return out;
}

std::vector<std::string> velocityChangeLines(const Scene& scene, const NoteEdit& edit) {
    std::vector<std::string> out;
    for (const NoteVelocity& v : edit.velocities)
        if (const NoteItem* n = scene.findNote(v.noteId); n && n->velocity != v.velocity)
            out.push_back(pitchName(n->pitch) + ": " + std::to_string(n->velocity) + " to " + std::to_string(v.velocity));
    return out;
}

NoteEdit velocityEdit(const Scene& scene, const std::vector<NoteTarget>& targets, const std::vector<NoteVelocity>& values,
                      const std::string& scopeToken) {
    NoteEdit e;
    e.kind = EditKind::VelocityValues;
    e.scopeToken = scopeToken;
    for (const auto& t : targets) {
        const NoteItem* n = scene.findNote(t.noteId);
        if (!n) continue;
        for (const auto& v : values)
            if (v.noteId == t.noteId && v.velocity != n->velocity) {
                e.targets.push_back(t);
                e.velocities.push_back(v);
                break;
            }
    }
    return e;
}

void VelocityLaneGesture::beginDrag(const Scene& scene, std::vector<NoteTarget> targets, StableId pressNote, std::int64_t y,
                                    int height, std::string scopeToken) {
    cancel();
    const NoteItem* n = scene.findNote(pressNote);
    if (!n) return;
    mode_ = Mode::Drag;
    targets_ = std::move(targets);
    pressNote_ = pressNote;
    pressY_ = y;
    height_ = std::max(2, height);
    scopeToken_ = std::move(scopeToken);
    pressValue_ = n->velocity;
    delta_ = 0;
}

void VelocityLaneGesture::beginRamp(const Scene&, std::vector<NoteTarget> targets, const Viewport&, std::int64_t x,
                                    std::int64_t y, int height, std::string scopeToken) {
    cancel();
    mode_ = Mode::Ramp;
    targets_ = std::move(targets);
    pressX_ = x;
    pressY_ = y;
    height_ = std::max(2, height);
    scopeToken_ = std::move(scopeToken);
    rampV0_ = rampV1_ = laneValueAt(y, height_);
}

bool VelocityLaneGesture::move(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (mode_ == Mode::Idle) return false;
    if (mode_ == Mode::Ramp) {
        rampV1_ = laneValueAt(y, height_);
        const Tick t0 = std::max<Tick>(0, vp.firstTickAtX(pressX_)), t1 = std::max<Tick>(0, vp.firstTickAtX(x));
        preview_ = rampVelocities(scene, targets_, t0, rampV0_, t1, rampV1_);
        return false;
    }
    delta_ = laneValueAt(y, height_) - laneValueAt(pressY_, height_);
    preview_ = velocityDelta(scene, targets_, delta_, perNote_);
    const int before = pressValue_;
    for (const auto& v : preview_)
        if (v.noteId == pressNote_) pressValue_ = v.velocity;
    return pressValue_ != before;
}

std::optional<NoteEdit> VelocityLaneGesture::release(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y) {
    if (mode_ == Mode::Idle) return std::nullopt;
    move(scene, vp, x, y);
    NoteEdit e = velocityEdit(scene, targets_, preview_, scopeToken_);
    cancel();
    if (e.targets.empty()) return std::nullopt;
    return e;
}

void VelocityLaneGesture::cancel() {
    mode_ = Mode::Idle;
    targets_.clear();
    preview_.clear();
    pressNote_ = 0;
    delta_ = 0;
    perNote_ = false;
}

std::string VelocityLaneGesture::describe() const {
    const auto count = [](std::size_t n) { return std::to_string(n) + (n == 1 ? " note" : " notes"); };
    if (mode_ == Mode::Drag)
        return "Velocity of " + count(targets_.size()) + ": " + (delta_ >= 0 ? "+" : "") + std::to_string(delta_) + " (now " +
               std::to_string(pressValue_) + ")" + (perNote_ ? ", each to its limit" : "");
    if (mode_ == Mode::Ramp)
        return "Ramp " + count(preview_.size()) + ": " + std::to_string(rampV0_) + " to " + std::to_string(rampV1_);
    return {};
}

void VelocityAudition::play(int pitch, int velocity) {
    if (!out_ || pitch < 0 || pitch > 127) return;
    velocity = std::clamp(velocity, kMinVelocity, kMaxVelocity);
    if (pitch == pitch_ && velocity == velocity_) return;
    stop();
    out_->noteOn(pitch, velocity);
    pitch_ = pitch;
    velocity_ = velocity;
}

void VelocityAudition::stop() {
    if (pitch_ >= 0 && out_) out_->noteOff(pitch_);
    pitch_ = -1;
    velocity_ = 0;
}

}  // namespace mg::roll
