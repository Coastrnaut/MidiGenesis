#pragma once
// MGL decompiler (MG-158). Contract: specs/158-mg-158-mgl-decompiler/contracts/decompiler.md and mgl-ast-v1.md §9.7.
// Turns a composition (or MIDI bytes through the existing importer) into an editable MGL plan: time map, key, sections,
// per-section harmony and engine-less tracks, with every note, controller change and pitch bend kept as an MG-155 exact-note
// directive so that compile(decompile(c)) reproduces the supported events. Everything MGL v1 cannot express is reported
// (stable code, count, first score path); nothing is dropped silently. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

// MG-665 (R6-224): a note that overlaps an earlier note of the same pitch on its track is not dropped; it goes to an
// overflow lane, a sibling plan track with the same role, channel and program named "<track>_overlap" (made unique),
// holding notes only. Lanes follow all original tracks in the plan.
struct OverflowLane {
    std::string name;       // plan track name of the lane
    std::size_t track = 0;  // score track index of the original track (index into DecompileResult::trackNames)
    bool operator==(const OverflowLane&) const = default;
};

struct DecompileResult {
    std::optional<Document> document;      // set iff no error diagnostics
    std::vector<Diagnostic> diagnostics;   // warnings/notes "<count> ..." with the first score path
    std::vector<std::string> trackNames;   // score track index -> plan track name
    std::vector<std::string> sectionNames; // score section index -> plan section name
    std::vector<std::string> fillerSections;  // plan sections added for gaps / tail / whole piece
    std::vector<OverflowLane> overflowLanes;  // MG-665: plan overflow lanes, by original track, then creation order
    bool ok() const { return document.has_value(); }
};

DecompileResult decompile(const Composition& c);
// MG-1398: the same for a project that carries the plan it was compiled from (mg::projectPlan). When that plan, compiled
// with the project's recorded seed, gives exactly the project's song, the plan itself is the result, with its ENGINEs,
// THEMEs and harmony names. Otherwise (the song was edited, or other compile options were used) the result is
// decompile(c) with the note mgl.decompile.plan_not_used in front.
DecompileResult decompile(const Composition& c, std::string_view plan);
inline constexpr std::string_view kPlanNotUsedCode = "mgl.decompile.plan_not_used";
// Imports Standard MIDI File bytes with midi::readSmf + smfToComposition, then decompiles. Malformed input: mgl.decompile.midi.
DecompileResult decompileMidi(const std::vector<std::uint8_t>& smfBytes);

// MG-3764: overlapLanes = true (the default, and every internal caller) keeps MG-665's lossless overflow lanes;
// false keeps each track whole: an earlier same-pitch note is shortened to end where the next one starts, and of two
// same-pitch notes starting together the earlier in (start, pitch, id) order is left out; both are counted
// (mgl.decompile.overlap_trimmed / overlap_merged). `midigenesis mgl decompile` uses false unless --overlap-lanes.
// MG-2628: readPickup reads a score whose bar 0 is a pickup (a short first meter at bar 0 that a PICKUP rebuilds
// exactly, no section or chord in bar 0, at least two bars) back as PICKUP, with plan bars equal to score bars. false
// gives the MG-665 output (a short first METER bar and a GAP filler section); a test seam, no CLI option.
struct DecompileOptions {
    bool overlapLanes = true;
    bool readPickup = true;
};
DecompileResult decompile(const Composition& c, const DecompileOptions& options);
DecompileResult decompile(const Composition& c, std::string_view plan, const DecompileOptions& options);
DecompileResult decompileMidi(const std::vector<std::uint8_t>& smfBytes, const DecompileOptions& options);

// Canonical comparable form of the events MGL supports. Program changes and pressure are excluded; for CC and pitch bend
// the last event per (tick, kind, controller) counts; same-pitch overlapping notes keep the earlier note (unless
// RoundtripOptions::keepOverlaps); chords are cut at bar lines; section labels are excluded (compare names through
// DecompileResult maps).
struct RoundtripProjection {
    int ppq = 480;
    std::vector<std::pair<Tick, std::uint32_t>> tempos;
    std::vector<std::tuple<int, int, int>> meters;  // score bar, numerator, denominator
    int keyTonic = 0;
    std::string keyScale;
    struct SectionRow { int startBar; int bars; std::string type; double energy; double tension; bool operator==(const SectionRow&) const = default; };
    struct ChordRow { Tick start; Tick duration; std::string symbol; int root; std::vector<int> pcs; int bass; bool operator==(const ChordRow&) const = default; };
    struct NoteRow { Tick start; Tick duration; int pitch; int velocity; int articulation; bool operator==(const NoteRow&) const = default; };
    struct ControlRow { Tick tick; int type; int a; int b; bool operator==(const ControlRow&) const = default; };
    struct TrackRow { int role; int channel; int program; std::vector<NoteRow> notes; std::vector<ControlRow> controls; bool operator==(const TrackRow&) const = default; };
    std::vector<SectionRow> sections;
    std::vector<ChordRow> chords;
    std::vector<TrackRow> tracks;
    bool operator==(const RoundtripProjection&) const = default;
    std::string describe() const;  // compact text for test failure messages
};

RoundtripProjection roundtripProjection(const Composition& c);

// MG-665: keepOverlaps = true keeps every note (sorted by start, pitch, duration, velocity, articulation), so a lossless
// comparison sees lost or added same-pitch overlapping notes. The default keeps the documented behaviour above.
struct RoundtripOptions {
    bool keepOverlaps = false;
};
RoundtripProjection roundtripProjection(const Composition& c, const RoundtripOptions& options);

// MG-665: copy of `compiled` (a compile of r.document) with the notes of every overflow lane track moved onto its original
// track (matched by plan track name) and the lane tracks removed.
Composition foldOverflowLanes(const Composition& compiled, const DecompileResult& r);

}  // namespace mg::mgl
