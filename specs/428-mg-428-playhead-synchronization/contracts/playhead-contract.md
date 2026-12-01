# Contract: playhead (mg::roll, Qt-free) and the roll/transport bridge

```cpp
Tick tickAtSeconds(const TimeMap& map, double seconds);   // exact floor; <= 0 or NaN -> 0; clamped to kMaxTick
double secondsAtTick(const TimeMap& map, Tick tick);      // exact micros / 1e6; tick clamped to [0, kMaxTick]
struct PlayheadView { bool visible = false; Tick tick = 0; bool playing = false; TickRange loop{}; bool stale = false; };
inline constexpr int kFollowEdgePercent = 10;
class FollowController {
public:
    bool enabled() const; bool suspended() const; bool active() const;  // enabled && !suspended
    void setEnabled(bool on);
    void onManualHorizontalNavigation(bool playing);  // suspends when playing and enabled
    void onPlaybackStarted();                          // resume
    void onSeek();                                     // resume
    void pressF();                                     // suspended -> resume; active -> off; off -> on
    // Returns true when vp.scrollX was changed. Defers (returns false) while gestureActive.
    bool onUpdate(Viewport& vp, const PlayheadView& p, bool gestureActive);
    std::string text() const;  // "Follow on" / "Follow paused (you scrolled). Press F to follow again." / "Follow off"
};
void appendPlayheadOverlay(DrawList& list, const PlayheadView& p, const Viewport& vp, const RenderTheme& theme);
std::string playheadText(const PlayheadView& p, const TimeMap& map);  // "Playhead 3.1.0, playing, loop 2.1.0-4.1.0"
```

Widget: `setPlayhead(const PlayheadView&)`, `playhead()`, `followController()`; signals `seekRequested(Tick)`,
`loopRequested(mg::roll::TickRange)`, `loopClearRequested()`. Bridge: `RollTransportBridge(TransportService*,
LayeredRollWidget*, const Composition* song)`, `refresh()`, `requestCount()`.
