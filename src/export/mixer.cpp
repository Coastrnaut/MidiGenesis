// MG-516 track mixer core.
#include "midigenesis/export/mixer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace mg::exporter {

namespace {
int ccAtZero(const Track& t, int controller) {
    for (const auto& e : t.controls)
        if (e.type == ControlType::ControlChange && e.a == controller && e.tick == 0) return e.b;
    return -1;
}

Status setCcAtZero(Composition& c, StableId id, int controller, int value) {
    Track* t = c.findTrack(id);
    if (!t) return Status::fail("mixer.no_track", "the track no longer exists");
    if (t->locked) return Status::fail("mixer.locked", "the track is locked: unlock it to change its MIDI mix values");
    if (value < -1 || value > 127) return Status::fail("mixer.bad_value", "MIDI controller values are 0..127");
    auto& cs = t->controls;
    cs.erase(std::remove_if(cs.begin(), cs.end(),
                            [&](const ControlEvent& e) { return e.type == ControlType::ControlChange && e.a == controller && e.tick == 0; }),
             cs.end());
    if (value >= 0) {
        ControlEvent e;
        e.tick = 0;
        e.type = ControlType::ControlChange;
        e.a = controller;
        e.b = value;
        cs.push_back(e);
        t->sortEvents();
    }
    return okStatus();
}
}  // namespace

int midiVolumeOf(const Track& t) { return ccAtZero(t, kCcVolume); }
int midiPanOf(const Track& t) { return ccAtZero(t, kCcPan); }
Status setMidiVolume(Composition& c, StableId track, int value) { return setCcAtZero(c, track, kCcVolume, value); }
Status setMidiPan(Composition& c, StableId track, int value) { return setCcAtZero(c, track, kCcPan, value); }

Status setTrackMute(Composition& c, StableId id, bool muted) {
    Track* t = c.findTrack(id);
    if (!t) return Status::fail("mixer.no_track", "the track no longer exists");
    t->muted = muted;
    return okStatus();
}

Status setTrackSolo(Composition& c, StableId id, bool solo) {
    Track* t = c.findTrack(id);
    if (!t) return Status::fail("mixer.no_track", "the track no longer exists");
    t->solo = solo;
    return okStatus();
}

Status setExclusiveSolo(Composition& c, StableId id) {  // MG-1659
    if (!c.findTrack(id)) return Status::fail("mixer.no_track", "the track no longer exists");
    const bool already = std::all_of(c.tracks.begin(), c.tracks.end(), [id](const Track& t) { return t.solo == (t.id == id); });
    if (already) return Status::fail("mixer.no_change", "the track is already the only soloed track");
    for (Track& t : c.tracks) t.solo = (t.id == id);
    return okStatus();
}

bool PreviewMix::neutral() const {
    return std::all_of(strips.begin(), strips.end(), [](const auto& kv) { return kv.second.trimDb == 0.0 && !kv.second.previewMute; });
}

std::string PreviewMix::key() const {
    if (neutral()) return {};
    std::string k;
    char buf[64];
    for (const auto& [id, s] : strips) {
        if (s.trimDb == 0.0 && !s.previewMute) continue;
        std::snprintf(buf, sizeof buf, "%llu:%.2f:%d;", static_cast<unsigned long long>(id), s.trimDb, s.previewMute ? 1 : 0);
        k += buf;
    }
    return k;
}

const char* audibilityName(Audibility a) {
    switch (a) {
        case Audibility::Audible: return "audible";
        case Audibility::Muted: return "muted";
        case Audibility::PreviewMuted: return "preview_muted";
        case Audibility::SoloedElsewhere: return "soloed_elsewhere";
        case Audibility::Empty: return "empty";
    }
    return "audible";
}

Audibility audibility(const Composition& c, StableId id, const PreviewMix& mix) {
    const Track* t = nullptr;
    for (const auto& x : c.tracks)
        if (x.id == id) t = &x;
    if (!t) return Audibility::Empty;
    if (t->muted) return Audibility::Muted;
    if (auto it = mix.strips.find(id); it != mix.strips.end() && it->second.previewMute) return Audibility::PreviewMuted;
    const bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& x) { return x.solo; });
    if (anySolo && !t->solo) return Audibility::SoloedElsewhere;
    if (t->notes.empty()) return Audibility::Empty;
    return Audibility::Audible;
}

Composition applyPreviewMix(const Composition& c, const PreviewMix& mix) {
    Composition out = c;
    for (auto& t : out.tracks) {
        auto it = mix.strips.find(t.id);
        if (it == mix.strips.end()) continue;
        if (it->second.previewMute) t.muted = true;
        const double db = std::clamp(it->second.trimDb, -24.0, 12.0);
        if (db != 0.0) {
            const double g = std::pow(10.0, db / 20.0);
            for (auto& n : t.notes) n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity * g)), 1, 127);
        }
    }
    return out;
}

}  // namespace mg::exporter
