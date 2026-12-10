#pragma once
// MG-1066 (Round 8 F17-a): an 8-bar source (locked tracks = protected material, the source chord list = harmony)
// extended to a requested arrangement: exact total bars, protected copies, per-section role lists (dropout and
// re-entry), local fill/pickup transitions, a diagnosis with MG-1054 findings and a three-arm baseline comparison
// without a winner. Generated parts use the song engine's role runner steps (generators/song.h). Deterministic,
// offline, Qt-free (module `arrange`). Contract: specs/1066-mg-1066-eight-bar-source-song/contracts/song_from_source.md.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

inline constexpr int kSourceBars = 8;
inline constexpr const char* kTransitionsTrack = "Transitions";

struct SourceSection {
    std::string label;
    std::string type = "custom";
    int bars = 8;                       // 1..512
    double energy = 0.5;                // 0..1
    std::vector<TrackRole> roles;       // roles that sound in this section
    bool carriesSource = true;          // source tracks are copied here (when their role is listed)
    std::string transitionIn = "none";  // none | fill | pickup (never on the first section)
};

struct SongFromSourceRequest {
    Composition source;                 // exactly 8 bars, at least one chord
    std::vector<SourceSection> sections;  // 1..32
    int requestedBars = 0;              // must equal the sum of section bars (<= 512)
    std::string preset = "synthwave";
    std::uint64_t seed = 1;
};

struct SongFromSourceReport {
    std::vector<std::string> notes;
    std::vector<std::pair<std::string, std::vector<std::string>>> rolesPerSection;  // label -> role names with notes
};

Result<Composition> songFromSource(const SongFromSourceRequest& req, SongFromSourceReport* report = nullptr);

// Baseline arm 1: every source track and the chords repeated through the same sections (no generation, no dropout).
Composition repeatOnly(const Composition& source, const std::vector<SourceSection>& sections);

// Role names (roleName) of the tracks that have a note starting in each section of `song`, in section order.
std::vector<std::vector<std::string>> sectionRoles(const Composition& song);

// Codes: arrangement.truncated, arrangement.repeat_only, arrangement.role_missing, arrangement.role_unexpected,
// arrangement.protected_changed, arrangement.transition_scope (all hard).
std::vector<analysis::Finding> diagnoseArrangement(const Composition& song, const SongFromSourceRequest& req);

struct ArmSummary {
    std::string arm;  // repeat_only | existing | proposed
    std::string sha;  // SMF sha256
    int bars = 0;
    std::vector<std::vector<std::string>> rolesPerSection;
    int findings = 0;
};
// No winner, rank or score: every arm is reported with the same fields and an uncertainty note.
struct ArmComparison {
    std::vector<ArmSummary> arms;
    std::string uncertainty;
};
Result<ArmComparison> compareArms(const SongFromSourceRequest& req);

}  // namespace mg::arrange
