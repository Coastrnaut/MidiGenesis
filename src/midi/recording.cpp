#include "midigenesis/midi/recording.h"

#include <algorithm>
#include <cmath>

#include "midigenesis/orchestration/state.h"

namespace mg::midi::recording {

void TakeCapture::start(std::int64_t originMs, BeforeOrigin rule) {
    active_ = true;
    origin_ = originMs;
    rule_ = rule;
    dropped_.clear();
    open_.clear();
    done_.clear();
}

void TakeCapture::feed(const live::ShortMessage& m) {
    if (!active_) return;
    if (m.kind == live::MessageKind::NoteOn && rule_ == BeforeOrigin::Drop && m.timeMs < origin_) {
        dropped_.emplace_back(m.data1, m.channel);  // MG-1573: played during the count-in
        return;
    }
    if (m.kind == live::MessageKind::NoteOff && !dropped_.empty()) {
        const auto d = std::find(dropped_.begin(), dropped_.end(), std::pair<int, int>{m.data1, m.channel});
        if (d != dropped_.end()) {
            dropped_.erase(d);
            return;
        }
    }
    if (m.kind == live::MessageKind::NoteOn) {
        CapturedNote n;
        n.pitch = m.data1;
        n.velocity = m.data2;
        n.channel = m.channel;
        n.onMs = rel(m.timeMs);
        open_.push_back(n);
    } else if (m.kind == live::MessageKind::NoteOff) {
        auto it = std::find_if(open_.begin(), open_.end(), [&](const CapturedNote& n) { return n.pitch == m.data1 && n.channel == m.channel; });
        if (it == open_.end()) return;  // a release of a key held before recording began
        CapturedNote n = *it;
        open_.erase(it);
        n.offMs = std::max(rel(m.timeMs), n.onMs + 1);
        done_.push_back(n);
    }
}

std::vector<CapturedNote> TakeCapture::finish(std::int64_t stopMs) {
    const std::int64_t stop = rel(stopMs);
    for (auto n : open_) {
        n.offMs = std::max(stop, n.onMs + 1);
        done_.push_back(n);
    }
    open_.clear();
    active_ = false;
    std::vector<CapturedNote> out = std::move(done_);
    done_.clear();
    std::stable_sort(out.begin(), out.end(), [](const CapturedNote& a, const CapturedNote& b) {
        return a.onMs != b.onMs ? a.onMs < b.onMs : a.pitch < b.pitch;
    });
    return out;
}

void TakeCapture::cancel() {
    active_ = false;
    open_.clear();
    done_.clear();
}

std::vector<Note> takeToNotes(const std::vector<CapturedNote>& take, const TimeMap& map, Tick startTick) {
    std::vector<Note> out;
    out.reserve(take.size());
    const double base = map.tickToSeconds(startTick);
    for (const auto& c : take) {
        Note n;
        n.pitch = std::clamp(c.pitch, 0, 127);
        n.velocity = std::clamp(c.velocity, 1, 127);
        n.start = map.secondsToTick(base + static_cast<double>(c.onMs) / 1000.0);
        const Tick end = map.secondsToTick(base + static_cast<double>(c.offMs) / 1000.0);
        n.duration = std::max<Tick>(1, end - n.start);
        out.push_back(n);
    }
    return out;
}

std::vector<Note> quantizePreview(const std::vector<Note>& notes, Tick grid, int strengthPercent) {
    std::vector<Note> out = notes;
    const int strength = std::clamp(strengthPercent, 0, 100);
    if (grid <= 0 || strength == 0) return out;
    for (auto& n : out) {
        const Tick nearest = ((n.start + grid / 2) / grid) * grid;
        const Tick delta = nearest - n.start;
        n.start += static_cast<Tick>(std::llround(static_cast<double>(delta) * strength / 100.0));
        if (n.start < 0) n.start = 0;
    }
    return out;
}

Status applyTake(Composition& c, StableId trackId, const std::vector<Note>& notes) {
    auto it = std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == trackId; });
    if (it == c.tracks.end()) return Status::fail("record.no_track", "the armed track no longer exists");
    if (it->locked) return Status::fail("edit.locked", "the track is locked: unlock it to record into it");
    if (notes.empty()) return Status::fail("record.empty", "the take has no notes");
    for (const auto& n : notes)
        if (n.pitch < 0 || n.pitch > 127 || n.duration < 1 || n.start < 0) return Status::fail("record.range", "a recorded note is out of range");
    Composition next = c;
    Track& t = next.tracks[static_cast<std::size_t>(it - c.tracks.begin())];
    const bool sorted = std::is_sorted(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    for (auto n : notes) {
        n.id = next.allocateId();
        n.locked = false;
        if (sorted) {
            // Inserted after every existing note with the same onset: existing notes keep their order and bytes.
            auto pos = std::upper_bound(t.notes.begin(), t.notes.end(), n.start, [](Tick s, const Note& x) { return s < x.start; });
            t.notes.insert(pos, n);
        } else {
            t.notes.push_back(n);
        }
    }
    // The workspace's lock authority (also enforced again by the workspace service on commit).
    if (auto v = orch::lockViolations(c, next); !v.empty()) return Status::fail("edit.locked", "the take would change locked material: " + v.front());
    c = std::move(next);
    return okStatus();
}

}  // namespace mg::midi::recording
