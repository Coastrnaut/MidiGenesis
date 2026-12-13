// Layered piano roll drum lanes (MG-426): GM1 percussion names, channel-only classification, lane presentation and
// lane layout. Qt-free.
#include "midigenesis/pianoroll/drums.h"

#include <algorithm>
#include <array>
#include <functional>
#include <set>

#include "midigenesis/pianoroll/keyboard.h"

namespace mg::roll {

namespace {
// General MIDI Level 1 percussion key map, notes 35..81 (S660; spelling as listed in S661).
constexpr std::array<std::string_view, kGmPercussionCount> kGm1 = {
    "Acoustic Bass Drum", "Bass Drum 1",    "Side Stick",     "Acoustic Snare", "Hand Clap",     "Electric Snare",
    "Low Floor Tom",      "Closed Hi Hat",  "High Floor Tom", "Pedal Hi-Hat",   "Low Tom",       "Open Hi-Hat",
    "Low-Mid Tom",        "Hi-Mid Tom",     "Crash Cymbal 1", "High Tom",       "Ride Cymbal 1", "Chinese Cymbal",
    "Ride Bell",          "Tambourine",     "Splash Cymbal",  "Cowbell",        "Crash Cymbal 2", "Vibraslap",
    "Ride Cymbal 2",      "Hi Bongo",       "Low Bongo",      "Mute Hi Conga",  "Open Hi Conga", "Low Conga",
    "High Timbale",       "Low Timbale",    "High Agogo",     "Low Agogo",      "Cabasa",        "Maracas",
    "Short Whistle",      "Long Whistle",   "Short Guiro",    "Long Guiro",     "Claves",        "Hi Wood Block",
    "Low Wood Block",     "Mute Cuica",     "Open Cuica",     "Mute Triangle",  "Open Triangle"};
static_assert(kGm1.size() == 47);

bool inRange(int note) { return note >= 0 && note <= kMaxPitch; }
}  // namespace

std::string_view gmPercussionName(int note) {
    if (note < kGmPercussionFirst || note > kGmPercussionLast) return {};
    return kGm1[std::size_t(note - kGmPercussionFirst)];
}

bool isValidChannel(int channel) { return channel >= 0 && channel <= 15; }
bool isPercussionChannel(int channel) { return channel == kPercussionChannel; }

std::string laneLabel(int note) {
    if (!inRange(note)) return {};
    const std::string_view name = gmPercussionName(note);
    return name.empty() ? "Note " + std::to_string(note) : std::string(name);
}

std::string laneDescription(int note) {
    if (!inRange(note)) return {};
    return "Drum lane " + laneLabel(note) + " (" + std::to_string(note) + ")";
}

LanePresentation lanePresentation(StableId trackId, int channel, TrackRole role, bool pitchView) {
    LanePresentation p;
    p.trackId = trackId;
    if (!isValidChannel(channel)) {
        p.notice = ChannelNotice::InvalidChannel;
        p.noticeText = "Track has an invalid channel (" + std::to_string(channel) + "): rows show pitches";
        return p;  // pitched, audition channel 0
    }
    p.auditionChannel = channel;
    if (isPercussionChannel(channel)) {
        p.kind = pitchView ? LaneMode::PercussionPitchView : LaneMode::DrumLanes;
        p.modeText = pitchView ? "Pitch view (percussion channel 10)" : "Drum lanes (percussion channel 10)";
        return p;
    }
    if (role == TrackRole::Drums || role == TrackRole::Percussion) {
        p.notice = ChannelNotice::DrumRoleOffChannel;
        p.noticeText = "Track uses channel " + std::to_string(channel + 1) +
                       ", not the percussion channel 10: rows show pitches";
    }
    return p;
}

LanePresentation lanePresentation(const Scene& scene, StableId activeTrack, bool pitchView) {
    const TrackItems* t = activeTrack ? scene.track(activeTrack) : nullptr;
    if (!t) {
        LanePresentation p;
        p.trackId = activeTrack;
        return p;
    }
    return lanePresentation(activeTrack, t->channel, t->role, pitchView);
}

DrumLaneLayout drumLaneLayout(const Viewport& vp) {
    DrumLaneLayout l;
    l.labelsShown = vp.rowHeight >= kDrumLabelMinRow;
    // Same visible rows as the piano keyboard (one source of row geometry).
    const KeyboardLayout keys = keyboardLayout(vp);
    l.rows.reserve(keys.keys.size());
    for (const KeyRow& k : keys.keys) {
        LaneRow r;
        r.pitch = k.pitch;
        r.y = k.y;
        r.h = k.h;
        r.named = !gmPercussionName(k.pitch).empty();
        r.labelled = l.labelsShown;
        if (r.labelled) r.label = vp.rows.empty() || !r.named ? laneLabel(k.pitch) : std::to_string(k.pitch) + " " + laneLabel(k.pitch);
        r.description = laneDescription(k.pitch);
        l.rows.push_back(std::move(r));
    }
    return l;
}

std::vector<int> usedDrumRows(const Scene& scene, const LayerOrder& order, const std::vector<int>& added) {
    std::set<int, std::greater<>> rows;
    for (int p : added)
        if (inRange(p)) rows.insert(p);
    for (const TrackItems& t : scene.tracks()) {
        const LayerView* l = order.find(t.trackId);
        if (!l || !l->visible || !isPercussionChannel(t.channel)) continue;
        for (const NoteItem& n : t.items) rows.insert(n.pitch);
    }
    return {rows.begin(), rows.end()};
}

}  // namespace mg::roll
