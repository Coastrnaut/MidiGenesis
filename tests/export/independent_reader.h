#pragma once
// MG-1533 (CAP-0178 AC-4): an independent reader of written export files, for tests only. It is written from the Standard
// MIDI File 1.0 and the MusicXML 4.0 partwise formats and shares no code with src/midi or src/export (no product reader,
// no product writer). Offline, no third-party library.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace mgtest {

struct SmfNote { int track = 0, channel = 0, key = 0, velocity = 0; std::int64_t on = 0, off = -1; };
struct SmfReadResult {
    bool ok = false;
    std::string error;
    int format = 0, ppq = 0;
    std::vector<SmfNote> notes;
    int overlappingOns = 0;                 // note-ons of a key already sounding on that channel and track
    std::vector<std::int64_t> tempoTicks;   // every set-tempo meta
    std::vector<int> tempoMicros;
    std::vector<std::pair<int, int>> keySignatures;  // (sharps/flats, minor 0/1)
    std::map<int, int> controllerCounts;    // CC number -> events
    std::vector<std::string> texts;         // text meta events (type 1)
    std::vector<std::string> copyrights;    // copyright meta events (type 2)
};
SmfReadResult readSmfIndependently(const std::vector<std::uint8_t>& bytes);

struct ScoreNote { int part = 0; std::string step; int alter = 0, octave = 0, duration = 0; bool rest = false; };
struct ScoreReadResult {
    int parts = 0, notes = 0;
    int soundTempos = 0;            // <sound tempo="..."> elements
    std::vector<int> tempoValues;
    int accents = 0;                // <accent/> and <strong-accent/>
    int dynamicsMarks = 0;          // <dynamics> elements
    int perNoteDynamics = 0;        // <note ... dynamics="..."> attributes (per-note velocity)
    int controllerElements = 0;     // <pedal>, damper-pedal, soft-pedal, <bend>: what a controller could be written as
    std::string rights, aiMark;
    int divisions = 0;              // first <divisions> (all parts share it in these exports)
    std::vector<ScoreNote> noteList;  // every <note> in file order, part = 0-based <part> index     // <rights>, <miscellaneous-field name="midigenesis-ai-provenance">
};
ScoreReadResult readScoreIndependently(const std::string& xml);

}  // namespace mgtest
