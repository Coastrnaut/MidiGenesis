#pragma once
// MG-515 instrument browser (Qt-free): the General MIDI 1 program list grouped in its 16 families of 8, a
// case-insensitive search, a single-pitch audition composition that always ends in silence (no stuck notes), and the
// one-step "set track instrument" edit that respects locks and the GM percussion channel. Names are the GM1 program
// names already used by production MIDI export (gmProgramName); no sound data or SoundFont is involved.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

struct GmProgram {
    int program = 0;  // 0..127 (displayed 1..128)
    std::string name;
    int family = 0;   // 0..15
    std::string familyName;
};
const char* gmFamilyName(int family);          // "Piano" .. "Sound effects"; "unknown" out of range
const std::vector<GmProgram>& gmPrograms();     // all 128 in program order
// Empty query = all. Matches the program name or family name (case-insensitive substring, every whitespace-separated
// word must match) or the 1-based program number ("1".."128"). family >= 0 restricts to one family.
std::vector<GmProgram> searchGmPrograms(std::string_view query, int family = -1);

struct PitchPreviewRequest {
    int program = 0;       // 0..127
    int channel = 0;       // 0..15; channel 9 auditions a percussion key
    int pitch = 60;        // 0..127
    int velocity = 90;     // 1..127
    Tick lengthTicks = 480;  // one beat at 120 BPM (0.5 s)
};
// A one-note composition (120 BPM) whose single note ends after lengthTicks: the render always ends in silence.
// Errors: preview.bad_pitch, preview.bad_program, preview.bad_channel, preview.bad_length.
Result<Composition> makePitchPreview(const PitchPreviewRequest& r);

// The browser's edit: track program, as one document mutation. Errors: instrument.no_track, instrument.locked,
// instrument.drum_track (GM1 percussion channel 10 has no melodic programs), instrument.bad_program.
Status setTrackInstrument(Composition& c, StableId track, int program);

}  // namespace mg::exporter
