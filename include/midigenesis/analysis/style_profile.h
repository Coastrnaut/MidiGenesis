#pragma once
// MG-1440: a style profile derived from the musician's own MIDI files, after they declare that they own the files or
// may use them. Simple statistics only (min, max, median, most frequent); no model is trained and no weights are stored.
// The profile records each file's name (no folder path) and SHA-256 and the declaration. Qt-free, offline. Contract:
// specs/1440-mg-1440-brief-adherence-report-musician-create/contracts/style-profile.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kStyleProfileSchema = "midigenesis.style_profile/1";
inline constexpr const char* kStyleDeclaration = "The person declared that they own these files or may use them (not verified).";
inline constexpr std::size_t kMaxStyleSources = 500;
inline constexpr std::size_t kMaxStylePrograms = 8;

struct StyleSource {
    std::string file;    // name only
    std::string sha256;  // of the file bytes
    const Composition* song = nullptr;
};

struct StyleProfile {
    std::vector<std::pair<std::string, std::string>> sources;  // (file, sha256) in name order
    int tempoMin = 0, tempoMax = 0, tempo = 0;                 // whole BPM
    std::optional<std::string> key;                            // "E:major"; none when no file has pitched notes
    double notesPerBar = 0.0;                                  // median, 2 decimals
    std::vector<int> programs;                                 // up to 8, most notes first, ties lower first
};

// `sources` must be non-empty, sorted by file name; the caller checks the declaration and the limits.
StyleProfile deriveStyleProfile(const std::vector<StyleSource>& sources);
Json styleProfileJson(const StyleProfile& p);

// The defaults `generate --style-profile` applies. Errors style.profile.schema / style.profile.declaration.
struct StyleDefaults {
    int tempo = 0;
    std::optional<std::string> key;
};
Result<StyleDefaults> styleProfileDefaults(const Json& profile);

}  // namespace mg::analysis
