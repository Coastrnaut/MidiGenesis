#pragma once
// MG-516 track mixer (Qt-free). Two kinds of values with distinct meanings:
//  * Score values, saved with the project and changed as undoable document edits:
//      - mute / solo: playback flags (respected by preview renders; standard MIDI export keeps every track; production
//        MIDI export drops muted tracks only when "exclude muted" is chosen, MG-295);
//      - MIDI volume (CC7) and MIDI pan (CC10) at tick 0: written into exported MIDI. FluidSynth renders them; the
//        original oscillator does not interpret controllers (documented, not emulated).
//  * Preview-only values (PreviewMix): trim in dB and preview mute per track. Never stored in the score, never
//    exported; applied to a render copy only.
// Solo rule: a track is audible when it is not muted (score or preview) and either no track is soloed or it is
// soloed. Mute wins over solo; several soloed tracks are all audible.
#include <map>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

inline constexpr int kCcVolume = 7;
inline constexpr int kCcPan = 10;

int midiVolumeOf(const Track& t);  // CC7 value at tick 0, or -1 when the track has none
int midiPanOf(const Track& t);     // CC10 value at tick 0 (64 = centre), or -1
// value -1 removes the tick-0 controller; 0..127 sets (inserts or replaces) it. Errors: mixer.no_track,
// mixer.locked (controllers are track content), mixer.bad_value.
Status setMidiVolume(Composition& c, StableId track, int value);
Status setMidiPan(Composition& c, StableId track, int value);
// Playback flags; allowed on locked tracks (locks protect musical content, not monitoring). Error: mixer.no_track.
Status setTrackMute(Composition& c, StableId track, bool muted);
Status setTrackSolo(Composition& c, StableId track, bool solo);
// MG-1659 exclusive solo: `track` soloed and every other track's solo cleared, as one change (nothing else changes).
// Errors: mixer.no_track; mixer.no_change when `track` already is the only soloed track (the song is unchanged).
Status setExclusiveSolo(Composition& c, StableId track);

struct PreviewStrip {
    double trimDb = 0.0;       // -24..+12 dB, applied as a velocity scale in the preview render only
    bool previewMute = false;
    bool operator==(const PreviewStrip&) const = default;
};
struct PreviewMix {
    std::map<StableId, PreviewStrip> strips;
    bool neutral() const;      // no trim and no preview mute anywhere
    std::string key() const;   // stable text identifying the mix ("" when neutral), for render cache keys
    bool operator==(const PreviewMix&) const = default;
};

enum class Audibility { Audible, Muted, PreviewMuted, SoloedElsewhere, Empty };
const char* audibilityName(Audibility a);  // audible, muted, preview_muted, soloed_elsewhere, empty
Audibility audibility(const Composition& c, StableId track, const PreviewMix& mix = {});
// The preview render copy: preview-muted tracks are muted, trims scale note velocities (clamped 1..127). The input
// is not modified; nothing of the mix can reach the score or an export.
Composition applyPreviewMix(const Composition& c, const PreviewMix& mix);

}  // namespace mg::exporter
