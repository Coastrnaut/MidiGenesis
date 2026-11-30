#pragma once
// Private musical-context support for the generator, harmony and melody tools (MG-187+): bounded schema fragments for key,
// meter, tempo, bars, chords, register, role and seed, and the builder that turns validated arguments into a gen::StrategyInput
// (chords one per bar, cycled; roman numerals or chord symbols). Toolservice layer only (no Qt, no I/O).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/tool_registry.h"

namespace mg::mcp::music {

inline constexpr std::int64_t kMaxSeed = 9007199254740991;  // 2^53 - 1 (exact in every JSON implementation)
inline constexpr int kMaxBars = 64;
inline constexpr std::size_t kMaxChords = 64;

Json seedSchema();
Json keySchema();
Json meterSchema();
Json chordsSchema();
Json roleSchema();
std::vector<std::string> roleNames();
// Adds key, meter, bpm, start_bar, bars, chords, low, high (and role when withRole) to an object schema's properties.
void addContextProperties(Json& objectSchema, bool withRole = true);

struct ContextError {
    std::string code;
    std::string message;
    std::string path;
};

struct BuiltContext {
    gen::StrategyInput input;
    std::string tonicName;
    bool preferFlats = false;
    std::vector<std::string> chordTexts;  // as used, one per bar of the span (cycled)
    Json summary;                         // context record for provenance
};

// Register defaults by role (catalog fixture convention).
void defaultRegister(TrackRole role, int& low, int& high);

// Key from args["key"] (default C major).
std::optional<ContextError> keyFrom(const Json& args, KeySignature& key, std::string& tonicName);

// Spelling preference: the caller's tonic spelling decides (Gb -> flats, F# -> sharps); natural tonics use the theory default.
bool prefersFlats(const KeySignature& key, const std::string& tonicName);

// One chord item (roman numeral relative to the key, or chord symbol) -> chord; error code mcp.context.bad_chord.
Result<theory::Chord> chordFrom(const std::string& text, const KeySignature& key);

// Builds the full context. `role` is used as given (callers resolve defaults).
std::optional<ContextError> buildContext(const Json& args, TrackRole role, BuiltContext& out);

ToolOutcome contextFailure(const ContextError& e);

// Note records: start, duration, end, bar (1-based), tick_in_bar, pitch, velocity.
Json notesJson(const std::vector<Note>& notes, const TimeMap& tm);
Json noteItemSchema();

}  // namespace mg::mcp::music
