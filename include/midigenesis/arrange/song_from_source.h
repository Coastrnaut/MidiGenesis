#pragma once
// MG-1066 (Round 8 F17-a): an 8-bar source (locked tracks = protected material, the source chord list = harmony)
// extended to a requested arrangement: exact total bars, protected copies, per-section role lists (dropout and
// re-entry), local fill/pickup transitions, a diagnosis with MG-1054 findings and a three-arm baseline comparison
// without a winner. Generated parts use the song engine's role runner steps (generators/song.h). Deterministic,
// offline, Qt-free (module `arrange`). Contract: specs/1066-mg-1066-eight-bar-source-song/contracts/song_from_source.md.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/jobs.h"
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
    // MG-1067 (all optional; the defaults keep the MG-1066 output byte-identical).
    std::optional<std::pair<int, int>> targetMeter;  // (numerator, denominator); refused when it differs from the source
    std::vector<int> additiveGroups;    // x/8 drum grouping (positive, summing to the numerator); default 5: 2+3, 7: 2+2+3, 9: 2+2+2+3
    int additiveHatsPerUnit = 1;        // MG-3497: closed hats per eighth in x/8 drums, 1..4 (1 = unchanged)
    Tick pickupTicks = 0;               // 0..one source bar: source notes starting in the last pickupTicks of bar 8
    std::string pickupPolicy = "repeat";  // repeat | into_next
    std::optional<jobs::CancelToken> cancel;
    std::int64_t deadlineMs = 0;        // 0 = none
    std::function<std::int64_t()> clockMs;  // default: steady clock in ms; read only at the check points
    std::size_t maxNotes = 200000;
    // MG-1418: false leaves out every planned transition (fills in Drums, pickups in the Transitions track) and changes
    // no other note: the song equals the same plan with every join "none"; the report names each join left out.
    bool transitions = true;
    // MG-3546: more than 15 melodic tracks are allowed and share the 15 melodic channels in turn (for a DAW).
    bool repeatChannels = false;
    // MG-1544 pad and bass guard on the generated Pad and Bass tracks (the source's own notes are never changed). Off =
    // unchanged; on is stored with the song, and the report names every repair.
    bool guardPadBass = false;
    std::vector<TrackRole> oneNoteRiff;
    std::function<void(int step)> onStep;  // test hook, called before every check point with its running index
};

struct SongFromSourceReport {
    std::vector<std::string> notes;
    std::vector<std::pair<std::string, std::vector<std::string>>> rolesPerSection;  // label -> role names with notes
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-1544: only with the guard
};

Result<Composition> songFromSource(const SongFromSourceRequest& req, SongFromSourceReport* report = nullptr);

// Codes (MG-1066): song_from_source.bad_source, no_harmony, bar_mismatch, bad_sections; (MG-1067): bad_source for a
// meter change inside the source, meter_conversion_unsupported, bad_groups, bad_pickup, cancelled, timeout, too_large.
// A failure never returns a partial composition.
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
