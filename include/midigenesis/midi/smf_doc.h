#pragma once
// MG-917 (Round 7 G3): the event model of the experiment scripts' SMF reader (scripts/experiments/smf.py) over the core
// reader readSmf, for `studio smf dump|diff|write`, `studio lab control` and `studio lab perturb`.
//
// A document is {format, ppq, tracks: [{name, events}]} with absolute ticks, events in file order and these kinds, each
// written to JSON as an array exactly like smf.py's tuples:
//   [tick, "on", ch, pitch, vel]       note-on with velocity > 0
//   [tick, "off", ch, pitch]           note-off, or note-on with velocity 0
//   [tick, "tempo", usec]              meta 0x51
//   [tick, "metre", num, den]          meta 0x58, den = 2^payload[1]
//   [tick, "meta", type, "hex"]        any other meta except end of track (0x2F, never listed)
//   [tick, "ctl", status, "hex"]       SysEx (status F0/F7, payload) and every other channel event (data bytes)
// A track's name is the first 0x03 meta, decoded as Latin-1 (UTF-8 in JSON). The reader is readSmf, so a file readSmf
// refuses (truncated, format 2, SMPTE, no end of track) is refused here too, where smf.py may have read something.
// Qt-free; contract specs/917-mg-917-studio-smf-dump-and-diff/contracts/smf-cli.md.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"

namespace mg::midi::doc {

enum class Kind { On, Off, Tempo, Metre, Meta, Ctl };

struct Event {
    std::int64_t tick = 0;
    Kind kind = Kind::Meta;
    std::int64_t a = 0, b = 0, c = 0;  // on: ch, pitch, vel; off: ch, pitch; tempo: usec; metre: num, den; meta/ctl: type or status
    std::string hex;                   // meta and ctl payload, lower-case hex
    bool operator==(const Event& o) const = default;
};

struct Track {
    std::string name;  // raw bytes of the first 0x03 meta (Latin-1)
    std::vector<Event> events;
};

struct Doc {
    int format = 1;
    int ppq = 480;
    std::vector<Track> tracks;
};

// One note as smf.notes gives it: track, onset, pitch, duration, velocity, channel.
using Note = std::array<std::int64_t, 6>;

Result<Doc> read(const std::vector<std::uint8_t>& bytes);
// smf.notes: per track, note-ons paired first-in first-out with the next note-off of the same channel and pitch;
// unmatched events are ignored; sorted by the whole tuple.
std::vector<Note> notes(const Doc& d);
// smf.tempo_map and smf.metre_map: sorted and without duplicates.
std::vector<std::array<std::int64_t, 2>> tempoMap(const Doc& d);
std::vector<std::array<std::int64_t, 3>> metreMap(const Doc& d);
// smf.first_difference: null when every event is equal, else {track, track_name, event_index, tick, a, b}.
Json firstDifference(const Doc& a, const Doc& b);
// smf.write: events in list order, ticks absolute (refused when they decrease: smf.ticks_decrease), an "off" written as
// 0x80 velocity 0, end of track added.
Result<std::vector<std::uint8_t>> write(const Doc& d);
// The E64 rebuild: the document with its note events replaced by `notes` (an on and an off per note, appended after the
// kept events), each track stable-sorted by (tick, other < off < on).
Result<Doc> rebuild(const Doc& d, const std::vector<Note>& notes);

// E07 method 1 and 2 between two files (the e07 compare without the drop report): notes as multisets of (track name,
// onset, pitch, duration, velocity, channel) with b's ticks scaled by ppq_a / ppq_b, tempo and metre sets, onset/pitch F1.
// With `dropItems` (an array, the export report's items) it also reports reported, unreported and drop_items.
Json compareNotes(const Doc& a, const Doc& b, const Json* dropItems);

// Python round(x, 6) for a finite double (correctly rounded, ties to even), as e07 reports precision, recall and F1.
double pyRound6(double x);

Json eventJson(const Event& e);
Result<Event> eventFromJson(const Json& j);
Json toJson(const Doc& d);  // {format, ppq, tracks: [{name, events}]}
Result<Doc> fromJson(const Json& j);
Json notesJson(const std::vector<Note>& n);
Result<std::vector<Note>> notesFromJson(const Json& j);

// validity.py smf_bytes: format 1, PPQ 480, a conductor track (tempo 500000, 4/4), one named track per voice on channel
// = voice index, velocity 80; doc {voices: [{name, notes: [{tick, dur, pitch}]}]}.
Result<std::vector<std::uint8_t>> writeVoices(const Json& doc);
// e59 write_smf: format 0, PPQ 480, tempo, metre, C major key signature, then the notes' events sorted as e59 sorts its
// (tick, off 0 / on 1, bytes) tuples; notes are (onset, pitch, duration, velocity).
struct ControlNote {
    std::int64_t onset = 0, pitch = 0, duration = 0, velocity = 0;
};
Result<std::vector<std::uint8_t>> writeControl(std::int64_t tempoUsec, int num, int den, const std::vector<ControlNote>& notes);

// ---- one cell of a song file (MG-3436, shared with MG-3437) ----
// Contract: specs/3436-mg-3436-plan-cell-edit-isolation/contracts/cell-scope.md.
// Bars count from 1 at tick 0 of the file, so a pickup bar is bar 1. A time signature starts a new bar; 4/4 before the
// first one. A note belongs to the cell when its note-on lies in the cell; every other event is outside.
inline constexpr int kMaxScopeBar = 1'000'000;

struct BarScope {
    std::string track;  // the exact track name bytes
    int from = 1;
    int to = 1;  // inclusive
    bool operator==(const BarScope&) const = default;
};
// "TRACK:N" or "TRACK:N-M"; the last ':' separates the bars. Anything else: smf.scope.syntax.
Result<BarScope> parseBarScope(const std::string& text);
std::string barScopeText(const BarScope& s);

struct CellTicks {
    std::size_t track = 0;  // index into Doc::tracks
    Tick begin = 0;
    Tick end = 0;  // half open
};
// smf.scope.unknown_track, smf.scope.ambiguous_track (two tracks with that name), smf.scope.metre (no usable bar lines).
Result<CellTicks> locateCell(const Doc& d, const BarScope& s);

// Everything outside the cell, for a byte comparison of two files: each chunk as it is in the file, except the cell's
// track, where every event that is not a note of the cell is written as its absolute tick and its bytes. Equal results
// mean that nothing outside the cell changed; they do not say which notes inside the cell changed.
Result<std::vector<std::uint8_t>> outsideBytes(const std::vector<std::uint8_t>& smf, const BarScope& s);

}  // namespace mg::midi::doc
