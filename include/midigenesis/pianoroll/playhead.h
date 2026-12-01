#pragma once
// Layered piano roll: playhead, follow, loop band and seek conversions (MG-428). Qt-free, part of mg_core.
// The transport (MG-512) owns position, play state and loop; the roll only displays them (PlayheadView) and sends
// seek/loop requests. Conversions are exact through the song's tempo map (MG-513). FollowController decides page
// scrolling; a manual horizontal navigation while playing suspends it until F, a seek or a new playback start.
// Nothing here touches the song: playhead updates are display-only at any rate.
#include <cstdint>
#include <string>

#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

inline constexpr int kFollowEdgePercent = 10;  // page when the playhead enters the right 10%; land at 10%

Tick tickAtSeconds(const TimeMap& map, double seconds);  // exact floor; <= 0, NaN -> 0; clamped to kMaxTick
double secondsAtTick(const TimeMap& map, Tick tick);     // exact micros rounded up to 1 us; round trip exact; clamped

struct PlayheadView {
    bool visible = false;  // a song is loaded in the transport (and not stale)
    Tick tick = 0;
    bool playing = false;
    TickRange loop{};      // empty = no loop
    bool stale = false;    // transport material out of date with the song: playhead hidden, status says so
    bool operator==(const PlayheadView&) const = default;
};

class FollowController {
public:
    bool enabled() const { return enabled_; }
    bool suspended() const { return suspended_; }
    bool active() const { return enabled_ && !suspended_; }
    void setEnabled(bool on);
    // Horizontal scroll, horizontal zoom, view-width paging or fit by the musician: suspends while playing.
    void onManualHorizontalNavigation(bool playing);
    void onPlaybackStarted();  // resume
    void onSeek();             // resume
    void pressF();             // suspended -> resume; active -> off; off -> on
    // Returns true when vp.scrollX changed. Deferred (false, nothing changed) while a gesture is active. A resume
    // (onPlaybackStarted/onSeek/pressF/setEnabled) arms one jump that brings an off-screen playhead into view even
    // when not playing.
    bool onUpdate(Viewport& vp, const PlayheadView& p, bool gestureActive);
    std::string text() const;  // "Follow on" / "Follow paused (you scrolled). Press F to follow again." / "Follow off"

private:
    bool enabled_ = true;
    bool suspended_ = false;
    bool jumpArmed_ = false;
};

// Loop band (Grid layer: translucent rect + two edge lines) and playhead line (Overlay layer), culled to the list.
void appendPlayheadOverlay(DrawList& list, const PlayheadView& p, const Viewport& vp, const RenderTheme& theme);
// "Playhead 3.1.0, playing, loop 2.1.0-4.1.0" / "Playhead hidden: playback is out of date with the song" / "No playhead".
std::string playheadText(const PlayheadView& p, const TimeMap& map);

}  // namespace mg::roll
