# Contract: drum lanes (mg::roll, Qt-free)

```cpp
inline constexpr int kGmPercussionFirst = 35, kGmPercussionLast = 81, kGmPercussionCount = 47;
inline constexpr int kDrumLabelMinRow = 9;
std::string_view gmPercussionName(int note);          // "" outside 35..81
bool isPercussionChannel(int channel);                // channel == kPercussionChannel (9)
bool isValidChannel(int channel);                     // 0..15
std::string laneLabel(int note);                      // name, or "Note N"; "" outside 0..127
std::string laneDescription(int note);                // "Drum lane Bass Drum 1 (36)" / "Drum lane Note 20 (20)"
enum class LaneKind : std::uint8_t { PianoKeys, DrumLanes, PercussionPitchView };
enum class ChannelNotice : std::uint8_t { None, DrumRoleOffChannel, InvalidChannel };
struct LanePresentation { StableId trackId; LaneKind kind; ChannelNotice notice; int auditionChannel;
                          std::string modeText; std::string noticeText; };
LanePresentation lanePresentation(StableId trackId, int channel, TrackRole role, bool pitchView);
LanePresentation lanePresentation(const Scene&, StableId activeTrack, bool pitchView); // unknown -> PianoKeys, ch 0
DrumLaneLayout drumLaneLayout(const Viewport&);
```

Texts: modeText "Drum lanes (percussion channel 10)" / "Pitch view (percussion channel 10)" / "" (piano keys);
noticeText "Track uses channel N, not the percussion channel 10: rows show pitches" / "Track has an invalid channel
(V): rows show pitches" / "".

Audition seam (keyboard.h): `class ChannelAuditionOutput : public AuditionOutput { virtual void setChannel(int) = 0; }`;
the strip calls setChannel(presentation.auditionChannel) before each noteOn when the output implements it.

Widgets: `LayeredRollWidget::setPitchView(bool)`, `pitchView()`, `lanePresentation()`, signal
`lanePresentationChanged()`; Ctrl+Shift+D toggles. `PianoKeyboardWidget::setLanePresentation(const LanePresentation&)`,
`lanePresentation()`, `currentLaneLayout()`; attachRoll() follows the roll's presentation.
