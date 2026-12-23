#pragma once
// MG-3607 (owner decision 108 contract A, rule 8C): the read-only identity check of a manual chart edit. It proves that a
// candidate keeps its parent's attacks one to one (counts, onsets, releases, lanes), the named anchors (motif heads,
// entries, exits, unisons, kick-bass, the lead/answer handoff) and byte identity outside the authorised phrase spans.
// One implementation for `midigenesis chart check --identity` and the MCP tool chart.identity_check. Both sides are read
// as Standard MIDI files through the mid-canon/1 decoder (midi/smf_canon.h), which shares no code with the chart writer;
// chart text is compiled first (the exported MIDI). Reads bytes only: no file, network, provider or mutation. Qt-free.
// Spec: specs/3607-mg-3607-identity-check/.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

inline constexpr const char* kIdentityRules = "mgchart-identity/2";  // owner decision 128
inline constexpr const char* kIdentitySchema = "mg.chart.identity/1";
inline constexpr const char* kIdentityAnchorsSchema = "mg.chart.identity-anchors/1";

// The seven checks a verdict can require, in report order (harmony: owner decision 111).
const std::vector<std::string>& identityChecks();
// Owner decision 128: true for the checks that decide the verdict (attacks, denominators); the rest only report.
bool identityCheckBlocks(const std::string& check);

struct IdentityAnchor {
    std::string kind;                 // motif_head entry exit unison kick_bass handoff (others: unknown, never a pass)
    std::string lane;                 // lane reference; empty: the phrase lane
    int tick = 0;                     // absolute tick of the anchor attack in the parent
    std::optional<int> pitch;         // one attack of a chord; none: every attack of the lane at the tick
    std::string withLane;             // second event of unison, kick_bass and handoff
    std::optional<int> withTick;      // default: tick
    std::optional<int> withPitch;
};
struct IdentityPhrase {
    std::string id, lane, link;       // link: a group of returns judged together ("" for none)
    std::string role;                 // owner decision 112: "hook" or "answer" keeps its exact interval sequence and
                                      // doublings (octave or unison notes in other lanes at the same onset); "" for none.
                                      // "quote" (a hook quote in any lane) is judged like a hook; "doubling" (a layer)
                                      // also keeps its octave relation to the lane named in `doubles`.
    std::string doubles;
    int start = 0, end = 0;           // half-open tick span [start, end)
    bool pitch = true, velocity = false;  // the fields non-anchor attacks inside the span may change
    std::vector<IdentityAnchor> anchors;
};
// Owner decision 111: the key and the chords a backing re-pitch is judged against. Pitch classes 0-11 (C = 0).
struct IdentityChord {
    std::string name;
    int start = 0, end = 0;             // half-open tick span
    std::vector<int> tones;             // chord tones (pitch classes)
};
struct IdentityHarmony {
    std::vector<int> scale;             // the key's scale tones
    std::vector<IdentityChord> chords;
};
// Owner decision 127: a backing riff and its repeats (half-open tick spans of one lane).
struct IdentityRiff {
    std::string id, lane;
    std::vector<std::pair<int, int>> occurrences;
};
struct IdentityAnchors {
    std::optional<Dialect> dialect;
    std::vector<std::string> required;  // empty after parsing means all seven
    std::string lead;                   // the lead lane reference (needed with backingRepitch)
    bool backingRepitch = false;        // backing (non-lead, non-drum) notes may move a half step in key and chord
    std::optional<IdentityHarmony> harmony;
    std::optional<std::vector<IdentityRiff>> riffs;  // required with backingRepitch (absent: unknown)
    bool onsetNudge = false;            // decision 114: onsets outside hook and answer phrases may move up to 15.0 ms
    std::vector<IdentityPhrase> phrases;
    Json raw;                           // the parsed object, hashed in the report
};

// The anchors file object (schema mg.chart.identity-anchors/1, see the spec). Refusal: chart.identity.anchors naming the
// first bad key or value.
Result<IdentityAnchors> identityAnchorsFromJson(const Json& j);

// The exported MIDI of chart text: compiled with the builder's rules (chart::compileChart). Refusal: chart.identity.chart
// with the first error finding. MG-4253: `warnings` takes filledRowWarnings of the chart.
Result<std::vector<std::uint8_t>> identityMidiOfChart(std::string_view text, Dialect dialect, std::vector<std::string>* warnings = nullptr);

struct IdentityInput {
    std::string kind;                   // "chart" or "midi"
    std::string sourceSha256;           // SHA-256 of the input bytes as given
    std::vector<std::uint8_t> smf;      // the MIDI compared
    std::vector<std::string> warnings;  // MG-4253: of a chart; named in the report's parent or candidate when there are any
};

// The report (schema mg.chart.identity/1): status pass | fail | unknown, first_failure, checks, lanes, phrases, links and
// a text summary in `text`. `dialect` resolves lane codes in the anchors (the anchors' own dialect when absent).
// Deterministic: the same inputs give the same bytes from Json::dump.
Json checkIdentity(const IdentityInput& parent, const IdentityInput& candidate, const IdentityAnchors& anchors,
                   std::optional<Dialect> dialect = std::nullopt);

// 0 pass, 5 fail, 7 unknown (the canonical exit table: validation, refused).
int identityExitCode(const Json& report);

}  // namespace mg::chart
