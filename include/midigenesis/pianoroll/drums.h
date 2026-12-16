#pragma once
// Layered piano roll: drum lanes (MG-426). Qt-free, part of mg_core.
// A track is percussion exactly when its MIDI channel is the General MIDI percussion channel (channel 10, zero-based
// kPercussionChannel = 9); name and role never decide. For the active track the roll derives a LanePresentation:
// piano keys (pitched), drum lanes (rows named with the General MIDI Level 1 percussion key map, S660/S661) or pitch
// view on a percussion track. Drum lanes keep the roll's linear pitch rows (Viewport::yOfPitch), so hit testing, snap,
// selection and editing are unchanged; only the strip and the note labels read differently. View state only: nothing
// here changes the song.
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

inline constexpr int kGmPercussionFirst = 35;
inline constexpr int kGmPercussionLast = 81;
inline constexpr int kGmPercussionCount = kGmPercussionLast - kGmPercussionFirst + 1;  // 47
inline constexpr int kDrumLabelMinRow = 9;  // rows lower than this are not labelled (names are never truncated)

std::string_view gmPercussionName(int note);  // GM1 name for 35..81, "" otherwise
bool isValidChannel(int channel);             // 0..15
bool isPercussionChannel(int channel);        // channel == kPercussionChannel
std::string laneLabel(int note);              // GM name, or "Note N"; "" outside 0..127
std::string laneDescription(int note);        // "Drum lane Bass Drum 1 (36)"; "" outside 0..127

enum class LaneMode : std::uint8_t { PianoKeys, DrumLanes, PercussionPitchView };
enum class ChannelNotice : std::uint8_t { None, DrumRoleOffChannel, InvalidChannel };

struct LanePresentation {
    StableId trackId = 0;
    LaneMode kind = LaneMode::PianoKeys;
    ChannelNotice notice = ChannelNotice::None;
    int auditionChannel = 0;  // zero-based 0..15; kPercussionChannel for percussion tracks
    std::string modeText;     // "Drum lanes (percussion channel 10)" / "Pitch view (percussion channel 10)" / ""
    std::string noticeText;   // channel mismatch or invalid channel, "" otherwise
    bool drumNames() const { return kind == LaneMode::DrumLanes; }
    bool operator==(const LanePresentation&) const = default;
};

// pitchView only matters for percussion tracks. Invalid channels are presented as pitched with audition channel 0.
LanePresentation lanePresentation(StableId trackId, int channel, TrackRole role, bool pitchView);
// From the scene's track (channel and role); unknown or 0 track -> piano keys, no notice.
LanePresentation lanePresentation(const Scene& scene, StableId activeTrack, bool pitchView);

struct LaneRow {
    int pitch = 0;
    std::int64_t y = 0;  // = Viewport::yOfPitch(pitch), the roll's row
    std::int64_t h = 0;  // = rowHeight
    bool named = false;  // has a GM percussion name
    bool labelled = false;
    std::string label;        // laneLabel(pitch) when labelled; "36 Bass Drum 1" in the folded view
    std::string description;  // laneDescription(pitch), always set
    bool operator==(const LaneRow&) const = default;
};

struct DrumLaneLayout {
    std::vector<LaneRow> rows;  // visible rows, top to bottom (pitch descending); same rows as keyboardLayout
    bool labelsShown = false;   // rowHeight >= kDrumLabelMinRow
};

DrumLaneLayout drumLaneLayout(const Viewport& vp);

// MG-1503 folded view of a drum track: the pitches with a note in a visible percussion track, and the `added` ones,
// highest first. Empty (= show every row) when there are none.
std::vector<int> usedDrumRows(const Scene& scene, const LayerOrder& order, const std::vector<int>& added);

}  // namespace mg::roll
