#pragma once
// MG-4183: a setting that leaves a part without notes is named. A cell (a track in a section) whose ENGINE wrote notes and
// whose own DENSITY or the ARRANGE ENERGY thinning removed them all gets the note `mgl.compile.setting_silences`. DENSITY 0 is
// known without running an engine, so the shared check below names it on every surface (`mgl compile`, `mgl validate`, MCP
// mgl.validate and the studio's check, like the pickup warnings); compile names the other cases after the engines ran. A
// note only: no note of the song, no byte and no exit code changes. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

extern const char* const kSettingSilencesCode;  // "mgl.compile.setting_silences", defined in src/mgl/silent_cells.cpp beside its message

// MG-3756: the ENERGY below which an ENGINE cell rests under ARRANGE ENERGY: its PARAM energy_entry, else 0.4 for pad,
// strings, arpeggio, winds, brass and percussion; none for other roles.
std::optional<double> energyEntry(const ArrangementCell& cell, TrackRole role);

// True when ARRANGE ENERGY rests this ENGINE cell (the compiler then runs no engine for it).
bool energyRests(const Document& doc, const ArrangementCell& cell, TrackRole role);

// The note for one silenced cell. `setting` is "DENSITY 0", "DENSITY 0.05" or "ARRANGE ENERGY 0.1"; `engineNotes` is the
// count the engine wrote (0: not known, as in validate, and not printed).
Diagnostic settingSilencesNote(const Document& doc, std::size_t track, const std::string& section, const std::string& setting,
                               std::size_t engineNotes);

// True when a PATCH adds a NOTE to the track in this section, so the part isn't silent whatever its setting took away.
bool patchAddsNotes(const Document& doc, std::size_t track, const ArrangementSection& section);

// One note for each ENGINE cell with DENSITY 0 that is not muted, not rested by ARRANGE ENERGY and gets no PATCH note.
std::vector<Diagnostic> silencedCellDiagnostics(const Document& doc, const Arrangement& a);

// "0.05" for 0.05, "0" for 0 (the %g form the other DENSITY notes print).
std::string settingNumber(double v);

}  // namespace mg::mgl
