#pragma once
// Stable note event identities on exported MIDI bytes and their pairing (F15/F16 follow-up for MG-3622/MG-3623;
// Codex review point 2, requested by Music through the PM). Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"

namespace mg::midi {

struct NoteEvent {
    int track = 0;            // index of the MTrk chunk
    std::string trackName;    // first track-name meta event (raw bytes), empty when none
    Tick onset = 0, end = 0;  // an unterminated note ends at the track's last tick
    int pitch = 0, velocity = 0, channel = 0;
    int occurrence = 0;       // index among the track's notes with the same name, onset and pitch, in file order
    std::string id;           // first 16 hex of sha256(name \x1f onset \x1f pitch \x1f occurrence)
    // MG-3678: the track's controller 7 and 11 values on the note's channel in effect at its attack (unset when never
    // set before it), as the review scripts' mirror reads them. Not part of the `events` output.
    std::optional<int> cc7, cc11;
};

// Every note of the file, per track in file order. Deterministic: the same bytes give the same records.
Result<std::vector<NoteEvent>> noteEvents(const std::vector<std::uint8_t>& bytes);
std::string noteEventId(const std::string& trackName, Tick onset, int pitch, int occurrence);

struct EventPair {
    std::size_t a = 0, b = 0;  // indices into the two event lists
    std::string kind;  // "exact" (same id), "register" (same onset and pitch class), "pitch" (same onset, other pitch),
                       // "onset" (same pitch, onset moved)
    bool velocityChanged = false, lengthChanged = false;
};
struct EventPairing {
    std::vector<EventPair> pairs;
    std::vector<std::size_t> unresolvedA, unresolvedB;  // ambiguous or unmatched: never counted as unchanged
};

// Pairs per track name: exact ids first; then, among the notes left, unique matches only: the one note on each side
// with the same onset and pitch class (a register move), the one note on each side at an onset (a pitch change), then a note with the same pitch whose onset moved by 1..tolerance ticks where the
// match is unique both ways. Velocity and length changes keep the id. Anything else is unresolved.
EventPairing pairEvents(const std::vector<NoteEvent>& a, const std::vector<NoteEvent>& b, Tick tolerance = 2);

}  // namespace mg::midi
