#pragma once
// MGL arrangement language (MG-154). Contract: specs/154-mg-154-arrangement-language/contracts/arrangement-language.md
// and mgl-ast-v1.md §9.3. Compiles track roles, instrumentation, density, section-specific strategies and energy ramps
// into an arrangement with exact section boundaries (ticks from the MG-151 timeline, seconds from the canonical score
// time map) and builds a note-free composition skeleton. Reads the strategy registry; never runs a generator.
// Part of mg_core: no Qt, no I/O.
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

// MG-621: the one track parameter that is not an engine parameter. `PARAM density_mode = 1` on a track or IN block
// lengthens the notes kept by DENSITY over the time of the dropped notes (0 = gaps, the MG-164 default). Validated
// like an integer engine parameter 0..1; the compiler removes it before running the engine.
inline constexpr const char* kDensityModeParam = "density_mode";
// MG-3756: a track parameter (track level only, any engine) used with ARRANGE ENERGY: the track rests in sections whose
// ENERGY is below this value (0..1). Removed before the engine runs, like density_mode.
inline constexpr const char* kEnergyEntryParam = "energy_entry";


struct ArrangementSection {
    std::string name;
    std::string type;  // empty when not given
    int startBar = 1;  // MGL bar
    int bars = 0;
    Tick startTick = 0;
    Tick endTick = 0;
    double startSeconds = 0.0;
    double endSeconds = 0.0;
    std::optional<double> energyStart, energyEnd, tension;
    std::optional<std::string> harmony;
};

struct ArrangementTrack {
    std::string name;
    TrackRole role = TrackRole::Other;
    std::string instrument;
    int channel = 1;  // MIDI channel 1..16 (human numbering)
    int program = 0;  // GM program 0..127
    std::string engine;  // default strategy (may be empty)
    std::optional<double> density;
};

// MG-3812: an anchor of the plan in ticks of the song.
struct CellAnchor {
    Tick start = 0;
    Tick duration = 0;
    int pitch = 60;
    int velocity = 96;
};

struct ArrangementCell {
    std::size_t track = 0;
    std::size_t section = 0;
    std::string engine;
    std::string theme;  // MG-617: theme or phrase tiled in this cell when engine is empty (override THEME, else track THEME)
    std::vector<MotifTransform> themeTransforms;  // MG-2370: the override THEME's transforms, applied before tiling
    std::optional<double> density;
    std::map<std::string, double> params;
    std::optional<double> variation;
    bool muted = false;
    std::optional<double> energyStart, energyEnd;
    std::vector<CellAnchor> anchors;  // MG-3812: the cell plays a melody around these notes; engine and theme are empty then
};

struct Arrangement {
    std::vector<ArrangementSection> sections;
    std::vector<ArrangementTrack> tracks;
    std::vector<ArrangementCell> cells;  // track-major, sections in order, active sections only
    Tick endTick = 0;
    double endSeconds = 0.0;
    std::vector<std::optional<double>> barEnergy;  // index 0 = MGL bar 1
    std::optional<double> energyAtBar(int bar) const;
    const ArrangementCell* cell(const std::string& track, const std::string& section) const;
};

struct ArrangementResult {
    std::optional<Arrangement> arrangement;
    std::vector<Diagnostic> diagnostics;
    bool ok() const { return arrangement.has_value(); }
};

struct ChannelAssignment {
    std::vector<int> channels;  // per track, 1..16 (0 when none could be assigned)
    std::vector<Diagnostic> diagnostics;  // mgl.arr.too_many_tracks (error), mgl.arr.channel_conflict (warning)
};

// Channels: explicit CHANNEL wins; drum/percussion roles get 10; others the lowest free 1..16 except 10. With CHANNELS REPEAT
// (MG-3546) the others then take 1..9 and 11..16 again in turn, and one mgl.arr.channel_conflict says so.
ChannelAssignment assignChannels(const Document& doc);

// MG-3538: the lowest tuning that an INSTRUMENT of the plan names (drop_d_bass); nullptr = standard tuning.
const theory::LowTuning* planTuning(const Document& doc);

// MG-3812: the pitches a track may play: REGISTER when both ends are given, otherwise the range of its instrument.
std::pair<int, int> trackRange(const TrackStmt& t);

// Arrangement rules (mgl.arr.* plus engine/parameter rules for overrides); called by validateSemantics.
std::vector<Diagnostic> checkArrangement(const Document& doc, const gen::GeneratorRegistry& registry);

// MG-1972: warnings mgl.sem.register_engine_fit. It runs engines to find out, so only the plan check (checkPlan) calls it: the
// preview promises to run none, and an engine that a caller of the compiler added hears only of the parts it really plays.
std::vector<Diagnostic> checkRegisterFit(const Document& doc, const gen::GeneratorRegistry& registry);

// Compiles a semantically valid document; diagnostics are returned (and no arrangement) when it cannot.
ArrangementResult compileArrangement(const Document& doc, const MusicalTimeline& timeline);

// Note-free composition: title, time map, key, sections, tracks (ids allocated in declaration order).
Composition arrangementSkeleton(const Arrangement& a, const Document& doc, const MusicalTimeline& timeline);

}  // namespace mg::mgl
