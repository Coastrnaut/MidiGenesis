#pragma once
// MG-3572: canonical listing of a Standard MIDI file (rules "mid-canon/1") for byte-independent comparison. Written
// from the SMF specification; shares no code with any writer (in particular not the MG Chart writer). Qt-free.
#include <cstdint>
#include <string>
#include <vector>

namespace mg::midi::canon {

inline constexpr const char* kCanonRules = "mid-canon/1";

struct CanonListing {
    bool ok = false;
    std::string reason;              // why decoding stopped (when !ok)
    std::vector<std::string> header;  // the rules line and "format F ppq P tracks N"
    struct Track {
        std::string name;                 // first track-name event at tick 0, or empty
        std::vector<std::string> events;  // "tick kind fields", in file order
    };
    std::vector<Track> tracks;
    std::string text() const;    // header lines, then per track "track i name \"...\"" and its events, LF ended
    std::string sha256() const;  // SHA-256 of text()
};

// Decodes format 0 and 1 files: running status, note-on with loudness 0 as "off", any delta encoding. Leaves out
// text, copyright, instrument, lyric, cue, program-name, device, sequencer-specific, channel-prefix and port metas,
// system-exclusive data, later track names and the end-of-track tick.
CanonListing decodeCanonical(const std::vector<std::uint8_t>& bytes);

// Empty when equal; otherwise the first difference: "header: <a> | <b>", "track T missing in rebuilt|delivered",
// "track T name: <a> | <b>" or "track T event E tick K: <a> | <b>" (a side without the event shows "missing").
std::string compareCanonical(const CanonListing& rebuilt, const CanonListing& delivered);

}  // namespace mg::midi::canon
