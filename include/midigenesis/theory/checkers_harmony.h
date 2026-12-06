#pragma once
// MG-753 (R6-215) located cadence checker and notes-to-chord labeller. Contract:
// specs/753-mg-753-located-harmony-and-cadence-checkers/contracts/cadence-checker-api.md (reader copy:
// docs/lab/engineering/rounds/round6/contracts/cadence-checker.md). Classifies the cadence at every phrase end by
// section 11 of the frozen theory definitions (PAC, IAC, DC, PC, HC, none) in two separately reported modes:
//  - realised_notes: harmonic spans cut at label changes over beat windows, labelled by labelSpan in the MG-736
//    notes_only key (or a supplied key); never reads the chord map or the declared key;
//  - chord_map: the declared chord map and the declared key, with the bass and top read from the notes.
// Findings are mg.theory.finding/1 objects (rule cad.type). Pure, Qt-free, no I/O.
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::theory {

struct SpanLabelOptions {
    double coverageFloor = 2.0 / 3.0;
};

struct SpanLabel {
    enum class Status { Labelled, Unknown, Unlabelled };
    Status status = Status::Unlabelled;
    std::string roman;   // vocabulary roman | "unknown" | ""
    std::string reason;  // "empty" | "no_template" | "low_coverage" | "tie" | ""
    int root = -1;
    std::string quality;
    std::vector<int> pitchClasses;
    double coverage = 0;
    int bass = -1;  // lowest voice's lowest pitch sounding at the span start, -1 = none
    std::array<long long, 12> weights{};
    std::vector<std::pair<int, std::string>> tied;
};

// Labels the notes of the voices in `voiceOrder` (track indexes, highest first; empty = every non-percussion track)
// sounding in [start, end) in `key`.
SpanLabel labelSpan(const Composition& c, Tick start, Tick end, const KeySignature& key,
                    const std::vector<std::size_t>& voiceOrder = {}, const SpanLabelOptions& o = {});
Json toJson(const SpanLabel& l);

// FR-023 quantisation guard by theory-definitions version (MG-885, MG-756 red team B2). V1 (MG-753, default): a voice
// note is off-grid when its onset or its end is not a PPQ/4 or PPQ/6 grid point. V2: onset only, after the version 2
// `pre/1` onset snap (contracts/theory-definitions-v2.md); note ends never count. V2 reports record the guard as
// `quantisation_guard: "v2_onset_pre1"`; V1 reports carry no such field (byte-identical to MG-753).
enum class QuantisationGuard { V1, V2 };
inline constexpr const char* kQuantisationGuardV2 = "v2_onset_pre1";

// Theory-definitions version 2 `pre/1` onset snap: the nearest PPQ/4 or PPQ/6 grid point within PPQ/16 ticks
// (inclusive; the PPQ/4 point first on a tie), or nullopt when the tick is farther than PPQ/16 from every grid point.
// Grid steps and the window use integer division of `ppq`; a zero step disables that grid. Shared with MG-877.
std::optional<Tick> snapOnsetPre1(Tick t, int ppq);

// MG-890 (seam deviation 3): voice separation by theory-definitions version 2 V7 `sep/1`. None (default): MG-753
// behaviour, byte-identical. Sep1: every voice track with two overlapping positive-duration notes is replaced in the
// voice order by its monophonic lines "<track name>.<k>" before any reading of either mode; the quantisation guard still
// reads the input notes; no report is diagnostic_polyphonic; reports record `voice_separation` and `separated_tracks`.
enum class VoiceSeparation { None, Sep1 };
inline constexpr const char* kVoiceSeparationSep1 = "sep/1";

// sep/1 lines of one track (R-890-1, R-890-2): the line of a positive-duration note n is 1 + the number of the track's
// positive-duration notes sounding at n's onset (onset <= t < end) that rank above n (a higher pitch, or the same pitch
// earlier in the note list). Returns, per line k = 1..K, the note indexes of that line in onset order (ties by note
// list order); inside a line each note ends at min(its end, the next onset in the line). Empty when no two
// positive-duration notes of the track overlap (the track is not separated). Zero-duration notes are in no line.
// `ranks`, when given, receives each returned line's pitch rank k (the line's name suffix; a rank no note takes is
// skipped, so ranks can have gaps, as V7 names a line by its rank).
std::vector<std::vector<std::size_t>> sep1Lines(const Track& t, std::vector<int>* ranks = nullptr);

struct CadenceOptions {
    std::optional<std::vector<Tick>> phraseEnds;
    std::optional<std::vector<std::size_t>> voiceOrder;  // track indexes, highest first
    SpanLabelOptions label;
    QuantisationGuard quantisationGuard = QuantisationGuard::V1;
    VoiceSeparation voiceSeparation = VoiceSeparation::None;  // MG-890
};

struct CadenceFinding {
    std::string subtype;  // PAC, IAC, HC, PC, DC, none
    std::vector<int> tracks;
    std::vector<std::string> voices;
    int bar = 1;
    double beat = 1.0;
    Tick tick = 0;
    Json evidence = Json::object();
};

struct CadenceNotApplicable {
    std::optional<Tick> tick;  // nullopt: rule level
    std::string reason;
    std::string detail;
};

struct CadenceModeReport {
    std::string mode;       // realised_notes | chord_map
    std::optional<KeySignature> key;
    std::string keySource;  // notes_only | supplied | declared
    Json keyEstimate;       // realised notes_only: MG-736 toJson
    std::string keyScope;   // song | phrase_end
    std::string voiceOrderSource;  // declared | mean_pitch
    std::vector<std::string> voices;
    std::string scope;
    std::vector<std::string> scopeFlags;
    std::vector<int> polyphonicTracks;
    std::size_t offGridNotes = 0;
    QuantisationGuard quantisationGuard = QuantisationGuard::V1;  // the guard that set scope and offGridNotes
    VoiceSeparation voiceSeparation = VoiceSeparation::None;      // MG-890
    std::vector<int> separatedTracks;                             // MG-890: source track indexes, ascending
    std::vector<std::string> limitations;
    double coverageFloor = 0;
    Json spans = Json::array();  // realised: [start, end, label] per harmonic span
    std::vector<Tick> phraseEnds;
    std::vector<CadenceFinding> findings;
    std::vector<CadenceNotApplicable> notApplicable;
};

struct CadenceResult {
    CadenceModeReport realised;
    CadenceModeReport chordMap;
};

CadenceModeReport checkCadencesChordMap(const Composition& c, const CadenceOptions& o = {});
// Error: cadence.key_not_notes_only (the key result's mode is not NotesOnly).
Result<CadenceModeReport> checkCadencesRealised(const Composition& c, const analysis::KeyEstimateResult& notesOnlyKey,
                                                const CadenceOptions& o = {});
CadenceModeReport checkCadencesRealisedWithKey(const Composition& c, const KeySignature& supplied, const CadenceOptions& o = {});
// Runs analysis::estimateKeyWith(c, {mode = NotesOnly}) and both modes.
Result<CadenceResult> checkCadences(const Composition& c, const CadenceOptions& o = {});

Json findingToJson(const CadenceFinding& f);
Json toJson(const CadenceModeReport& r);  // canonical, sorted keys
Json toJson(const CadenceResult& r);

}  // namespace mg::theory
