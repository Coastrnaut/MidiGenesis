#pragma once
// MG-522 MIDI recording (Qt-free). TakeCapture turns timestamped live messages (MG-521) into notes in milliseconds
// relative to the take origin; takeToNotes places them on the song's tempo map from a start tick; quantizePreview
// returns a moved copy (starts toward the grid by a strength percentage, durations kept, S605) and never edits its
// input; applyTake is the one mutation: it appends the take to an unlocked track and leaves every existing note,
// every other track and every locked object byte-identical (refusals: record.no_track, edit.locked, record.empty).
#include <cstdint>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/live.h"

namespace mg::midi::recording {

struct CapturedNote {
    int pitch = 60;
    int velocity = 90;
    int channel = 0;
    std::int64_t onMs = 0;   // relative to the take origin, >= 0
    std::int64_t offMs = 0;  // > onMs
    bool operator==(const CapturedNote&) const = default;
};

// MG-1573: what a take does with a note begun before its origin. AtOrigin (MG-522, the default): the note counts as at
// the origin. Drop (recording after a count-in): the note and its release are ignored.
enum class BeforeOrigin { AtOrigin, Drop };

class TakeCapture {
public:
    // Starts a take; originMs is the input clock (driver ms) at the moment recording began (after a count-in: the end
    // of the count-in, which may be later than the messages arriving now).
    void start(std::int64_t originMs, BeforeOrigin rule = BeforeOrigin::AtOrigin);
    bool active() const { return active_; }
    // Note on opens a note; note off closes the oldest open note of that pitch and channel. Other messages are ignored.
    // Messages stamped before the origin count as at the origin.
    void feed(const live::ShortMessage& m);
    // Ends the take: notes still held are closed at stopMs. Returns the notes sorted by onset, then pitch.
    std::vector<CapturedNote> finish(std::int64_t stopMs);
    // Ends the take and discards it.
    void cancel();
    std::size_t openNotes() const { return open_.size(); }
    std::size_t closedNotes() const { return done_.size(); }

private:
    std::int64_t rel(std::int64_t ms) const { return ms < origin_ ? 0 : ms - origin_; }
    bool active_ = false;
    std::int64_t origin_ = 0;
    BeforeOrigin rule_ = BeforeOrigin::AtOrigin;
    std::vector<std::pair<int, int>> dropped_;  // (pitch, channel) of notes begun before the origin, until released
    std::vector<CapturedNote> open_, done_;
};

// Places captured notes on the tempo map: onset tick = secondsToTick(tickToSeconds(startTick) + onMs / 1000);
// duration >= 1 tick; velocity clamped to 1..127. Note ids are 0 (applyTake allocates them).
std::vector<Note> takeToNotes(const std::vector<CapturedNote>& take, const TimeMap& map, Tick startTick);

// Quantize preview: each onset moves strengthPercent (0..100) of the way to the nearest multiple of grid; durations
// and pitches are unchanged. grid <= 0 or strength 0 returns an unchanged copy.
std::vector<Note> quantizePreview(const std::vector<Note>& notes, Tick grid, int strengthPercent);

// Appends `notes` to `track` with fresh ids. Refusals leave `c` unchanged.
Status applyTake(Composition& c, StableId track, const std::vector<Note>& notes);

// MG-1636 (CAP-0229 AC1): overdub against the click with latency compensation; overdub or replace as one change.
// A recording offset is a stated number of whole milliseconds, 0..kMaxRecordOffsetMs, default 0; it is a recording
// setting, never stored in a song or project.
enum class TakeMode { Overdub, Replace };
inline constexpr int kMaxRecordOffsetMs = 500;
struct KeepResult {
    std::size_t added = 0, removed = 0;
};
// Moves every captured note earlier by `offsetMs`: on = max(0, on - offset); off = max(on + 1, off - offset); order is
// kept; offset 0 returns an equal vector. It is applied after capture, so the count-in drop rule (MG-1573) still reads
// the raw arrival time. Refusal: record.offset_range (outside 0..500; never clamped).
Result<std::vector<CapturedNote>> compensate(const std::vector<CapturedNote>& take, int offsetMs);
// Keeps a placed take as ONE change of `c`. Overdub: the same song as applyTake (removed 0). Replace: the unlocked
// notes of the armed track whose start lies in [spanStart, spanEnd) (the take's start tick to the tick where recording
// stopped) are removed, then the take is added. Refusals (the song unchanged): record.no_track, edit.locked (the track
// is locked, a locked note starts in the span, or the result changes material of a note or region lock; checked on the
// take itself for workspace and classic songs alike), record.empty, record.range, record.span (spanEnd < spanStart).
Result<KeepResult> applyTakeMode(Composition& c, StableId track, const std::vector<Note>& notes, TakeMode mode, Tick spanStart, Tick spanEnd);

}  // namespace mg::midi::recording
