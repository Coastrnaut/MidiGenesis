#pragma once
// MG-295 MIDI production export: articulation mapping (keyswitches / controllers), controller lanes, per-track
// MIDI stems sharing the full song's conductor track, stem metadata (mg.stems v1) and a generated DAW import
// checklist. Pure C++20 (mg_core): no Qt, no network. The project is never modified: maps and lanes are applied
// to an in-memory copy at export time. With default options the full-song file is byte-identical to
// midi::writeSmf(midi::compositionToSmf(c)).
#include <cstdint>
#include <map>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/articulation_names.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

// ---------------- articulation maps (mg.articulation_map v1) ----------------
enum class ArticulationMode : std::uint8_t { None, Keyswitch, Controller };
struct ArticulationMapping {
    ArticulationMode mode = ArticulationMode::None;
    int pitch = 0;       // keyswitch key 0..127
    int controller = 0;  // controller 0..119, never reserved
    int value = 0;       // controller value 0..127
};
struct ArticulationMap {
    std::string id = "none";
    Tick leadTicks = 0;    // keyswitch lead before the note (resolved to >= 1)
    Tick lengthTicks = 0;  // keyswitch length (resolved to >= 1)
    int velocity = 100;    // keyswitch velocity 1..127
    ArticulationMapping entries[kArticulationCount];
    const ArticulationMapping& at(Articulation a) const { return entries[static_cast<int>(a)]; }
    bool isNone() const;
};
std::vector<std::string> builtinArticulationProfiles();  // none, keyswitch-basic, cc-basic
Result<ArticulationMap> builtinArticulationMap(const std::string& name, int ppq);
Result<ArticulationMap> parseArticulationMap(const std::string& jsonText, int ppq);
// Controllers refused for lanes and articulation controllers: bank select (0, 32), data entry (6, 38),
// data increment/decrement and NRPN/RPN (96..101) and channel mode messages (120..127).
bool isReservedController(int controller);

// ---------------- controller lanes (mg.controller_lanes v1) ----------------
enum class LaneTarget : std::uint8_t { Controller, PitchBend, ChannelPressure };
enum class LaneInterpolation : std::uint8_t { Step, Linear };
struct LanePoint { Tick tick = 0; int value = 0; };
struct ControllerLane {
    std::size_t trackIndex = 0;  // 0-based index into Composition::tracks (resolved)
    LaneTarget target = LaneTarget::Controller;
    int controller = 0;
    LaneInterpolation interpolation = LaneInterpolation::Step;
    Tick resolutionTicks = 0;  // resolved to >= 1
    bool replace = false;
    std::vector<LanePoint> points;  // strictly increasing ticks
    std::string targetName() const;  // "cc:11", "pitch_bend", "channel_pressure"
};
inline constexpr std::size_t kMaxProductionJsonBytes = 1u << 20;
inline constexpr std::size_t kMaxLanes = 64;
inline constexpr std::size_t kMaxLaneEvents = 200'000;
Result<std::vector<ControllerLane>> parseControllerLanes(const std::string& jsonText, const Composition& c);
// Rendered (tick, value) pairs of one lane: step = one per point; linear = every resolution step, rounded half away
// from zero, ending on the last point; consecutive equal values dropped.
std::vector<LanePoint> renderLane(const ControllerLane& lane);

// ---------------- production export ----------------
// MG-1040 (R8F12-AC02): one section clip of the pack. A non-empty `section` resolves to that section's start bar and
// bars; otherwise startBar (1-based) and bars are used. The region is half-open [start tick, end tick).
struct ClipRequest {
    std::string name;
    int startBar = 0;
    int bars = 0;
    std::string section;
};
struct ProductionOptions {
    ArticulationMap articulation;  // default "none"
    std::vector<ControllerLane> lanes;
    bool excludeMuted = false;  // MG-1390: muted tracks are left out of the song file, the stems and the clips
    std::string name;  // folder / song file stem; empty = composition title
    bool createFolders = false;  // MG-1520: make the missing folders of parentDir; they are removed again if the export fails
    bool programChanges = true;  // MG-2246: false leaves out program changes and bank selects (controllers 0 and 32)
    bool songMarks = false;  // MG-1527: midi::addSongMarks, also in each track's own file
    bool planMarks = false;  // MG-2723: midi::addPlanMarks for the song file only; off keeps its bytes
    // MG-3540: set for a song whose tracks are the lanes of a DAW layout (export/lane_export.h). The files are then named
    // after their lanes, hold no tempo and no metre, tempo.mid carries both, and stems.json holds this report as lane_layout.
    Json laneReport;
    std::vector<ClipRequest> clips;  // MG-1040: written under clips/<folder>/; empty = no clips (song and stems unchanged)
    // MG-1077 test hook (as BundleOptions::failAfterFile): after writing this relative file the export fails with
    // production.io and removes its staging folder; empty = off (outputs byte-identical).
    std::string failAfterFile;
    std::function<void()> beforeFailure;  // MG-1520 test hook: called just before that simulated failure; empty = off
};
// MG-1786: the one default of the production export for the studio window and the headless `studio export --format
// production`: the name, the "none" articulation map at ppq, every non-empty track, program changes on. Callers change only
// what the person chose, so the two routes cannot drift.
ProductionOptions defaultProductionOptions(const std::string& name, int ppq);
// MG-1040: what one clip holds and what its edges did (stems.json v3 `clips[]`). Ticks of pickups and tails are
// absolute song ticks; sustain edge ticks are local clip ticks.
struct ClipNote { std::size_t track = 0; int pitch = 0; Tick start = 0, end = 0, cutEnd = 0; };  // track 1-based
struct ClipSustain { std::size_t track = 0; std::string edge; Tick tick = 0; };  // edge "start" | "end"
struct ClipControllerState { std::size_t track = 0; int controller = 0; int value = 0; };
struct ClipStartState { std::size_t track = 0; LaneTarget target = LaneTarget::PitchBend; int value = 0; };  // MG-3481: carried to the clip's first tick
struct ClipRecord {
    std::string name, folder;
    int startBar = 0, bars = 0;  // 1-based start bar
    Tick startTick = 0, endTick = 0, lengthTicks = 0;
    std::vector<std::pair<std::size_t, std::string>> files;  // (1-based track index, relative file)
    std::vector<std::size_t> empty;                          // 1-based track indexes with nothing in the region
    std::vector<ClipNote> pickups, tails;
    std::vector<ClipSustain> sustain;
    std::vector<ClipControllerState> controllerState;
    std::vector<ClipStartState> startState;
};
// MG-1431: one event that the articulation map adds to a track.
struct ArticulationEvent {
    Articulation articulation = Articulation::Normal;
    ArticulationMode mode = ArticulationMode::None;
    int number = 0;            // keyswitch key or controller number
    int value = 0;             // keyswitch velocity or controller value
    Tick start = 0, end = 0;   // a controller event has end == start
};
struct StemStats {
    std::size_t trackIndex = 0;
    std::string excluded;  // "", "empty", "muted"
    std::string articulation;  // "applied", "none", "skipped_percussion"
    int noteCount = 0, keyswitchCount = 0, keyswitchClamped = 0, mixedChords = 0, articulationEvents = 0;
    int pitchMin = -1, pitchMax = -1;
    Tick firstTick = -1, lastTick = -1;
    std::vector<std::pair<std::string, int>> laneEvents;  // target name -> events
    std::vector<ArticulationEvent> added;  // in time order
};
struct ProductionSmf {
    midi::SmfFile song;  // track 0 = conductor; track i+1 = composition track i
    std::vector<StemStats> stems;  // one per composition track
    Tick endTick = 0;
    int keyswitches = 0, laneEvents = 0;
    midi::SmfExportReport midiReport;  // MG-830: rewrites and approximated keys of the song file (stems share them)
    // MG-2112: tracks whose last pitch bend was not centre and got a bend back to centre at their end, one line each:
    // track N "Name": pitch bend back to centre at tick T
    std::vector<std::string> bendsCentred;
};
Result<ProductionSmf> buildProductionSmf(const Composition& c, const ProductionOptions& opt);
// MG-1390: the file that is written as the song file. Without opt.excludeMuted it is p.song unchanged; with it, the
// conductor track (so also the project's end) and every track whose stem is not excluded as "muted", in project order.
midi::SmfFile songFileSmf(const ProductionSmf& p, const ProductionOptions& opt);
// The part of p.midiReport that speaks about the written song file: lines of left-out tracks are dropped, the other
// track numbers follow the written file.
midi::SmfExportReport songFileReport(const ProductionSmf& p, const ProductionOptions& opt);
// Conductor track + composition track `trackIndex` of an already built production file.
midi::SmfFile stemSmf(const ProductionSmf& p, std::size_t trackIndex);

struct ProductionResult {
    std::string directory;
    std::vector<std::string> files;  // relative, written order
    std::string songSha256;
    int stems = 0, excluded = 0, keyswitches = 0, laneEvents = 0;
    Json metadata;  // stems.json document
    midi::SmfExportReport midiReport;  // MG-830: export report of <name>.mid (files.front()), shown by the CLI
    std::vector<ClipRecord> clips;     // MG-1040
    std::vector<std::string> bendsCentred;  // MG-2112: ProductionSmf::bendsCentred, printed as midi_bend_centred: lines
    std::vector<std::string> dawWarnings;   // MG-2318: dawExportWarnings of the written song, printed as daw_warning: lines
};
// MG-1040: the clip file of one exported track: the conductor reduced to the region (state at the start at local 0,
// changes inside at local ticks), the track's in-region events at local ticks with tails cut at the clip end, pickups
// skipped, CC64 edges made explicit, end of track at the clip length. Fills the per-track parts of `rec`; returns
// false when the track has nothing in the region (no file is written).
bool clipSmf(const ProductionSmf& p, std::size_t trackIndex, ClipRecord& rec, midi::SmfFile& out);
// Writes <parentDir>/<name>/ {<name>.mid, stems/NN-<track>.mid, stems.json, daw_import_checklist.md} through a
// staging folder renamed into place; refuses an existing destination (production.exists) and leaves nothing behind
// on failure. A missing parentDir is production.no_parent unless opt.createFolders is set; a path through a file always is.
Result<ProductionResult> exportProductionMidi(const Composition& c, const std::string& parentDir, const ProductionOptions& opt);
// MG-1431: the keyswitches and controller events an export with these options would add, and the controller events each
// track would hold, as text lines. Refuses what exportProductionMidi refuses, except for the folder; writes nothing.
Result<std::string> articulationPreview(const Composition& c, const ProductionOptions& opt);
// MG-3555: one clip per section that has bars, in song order. Sections whose names would give the same folder are told
// apart by a number: "chorus", "chorus 2".
std::vector<ClipRequest> sectionClips(const Composition& c);
// Reads the text of --clips: "all", or items separated by commas, each the name of a clip of sectionClips or
// NAME=FIRST-LAST (bars from 1). Errors: production.clip_text (an empty item), production.clip_range (an unknown name,
// no sections). Whether the bars are inside the song is checked by productionClips and by the export.
Result<std::vector<ClipRequest>> parseClips(const std::string& text, const Composition& c);
// The clips of opt.clips with the files that the export writes for them; only bars, folder, files and empty are filled.
// Writes nothing. Errors: production.clip_range.
Result<std::vector<ClipRecord>> productionClips(const Composition& c, const ProductionSmf& built, const ProductionOptions& opt);
// What `midi-export --preview --clips` prints: one line per clip. Errors: those of the export.
Result<std::string> clipPreview(const Composition& c, const ProductionOptions& opt);
std::string dawImportChecklist(const Json& stemsMetadata);

// MG-1391: the one DAW import on record. The checklist states it as a record of other files and never as a result of
// the export it lies beside. CTest governance.daw_checklist_record compares it with
// tests/daw/records/reaper-import-2026-12-01.json; a new record changes both.
struct DawImportRecord {
    std::string daw, version, date, method;
    int files = 0;
    int smfExportVersion = 0;
    std::vector<std::string> checks;
};
DawImportRecord recordedDawImport();

// MG-1091 (FR-006): the DAW hosts qualified for the current SMF export version, compiled in because the product never
// reads the docs. daw.support compares it with the support table generated from tests/daw/evidence/; a new
// passed summary changes both.
struct DawQualified {
    int smfExportVersion = 0;
    std::vector<std::string> hosts;
};
DawQualified qualifiedDawHosts();

std::string gmProgramName(int program);  // General MIDI 1 program name, 0..127

// MG-3540: a report beside the music, both or neither. Writes `report`, then calls `music`, which must write the music in one
// last step or leave everything as it was. So music that stood there before never has to be put back. If either step fails, the
// report is taken back: the file that stood there before, or none. The message says that nothing changed, or which file holds
// what when that fails too. `write` is midi::writeFileAtomic unless a test gives another one.
using FileWriter = std::function<Status(const std::string& path, const std::vector<std::uint8_t>& bytes)>;
Status writeReportThenMusic(const std::string& report, const std::string& text, const std::function<Status()>& music, const FileWriter& write = {});

}  // namespace mg::exporter
