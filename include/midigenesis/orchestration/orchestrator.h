#pragma once
// Orchestrator role (MG-211). Contract: specs/211-mg-211-orchestrator-role/contracts/orchestrator-api.md.
// Resolves each track's instrument from the MG-030 instrument table (plan instrument, program within the role, or the
// role default) and reviews instrument constraints (range, polyphony, articulation) by bar and track, plus per-section
// role balance over four layers (foreground, harmony, bass, rhythm), crowded or missing foreground, register masking
// of the foreground and doubling, and a texture profile. Proposes recoloured or re-textured parts for one track and
// section from the registered orchestration-texture, instrument-idiom and voice-leading strategies (optionally with a
// new instrument of the same role family), each dry-run on a private project copy and kept only when it satisfies the
// instrument constraints and the balance rules. Offline and deterministic; an enabled provider may add a short
// commentary over the symbolic findings only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kOrchestratorRole = "orchestrator";
inline constexpr std::size_t kMaxOrcCandidates = 8;
inline constexpr double kMinOrcDistance = 0.1;
inline constexpr int kMaskingSemitones = 3;
inline constexpr double kDoublingShare = 0.75;
inline constexpr int kDoublingMinNotes = 4;
inline constexpr int kMaxForeground = 2;

enum class OrcLayer { Foreground, Harmony, Bass, Rhythm };
std::string orchestraLayerName(OrcLayer layer);  // foreground | harmony | bass | rhythm
// Drums, percussion or MIDI channel 10 -> Rhythm; lead, winds, brass -> Foreground; bass -> Bass; others -> Harmony.
OrcLayer orchestraLayer(const Track& track);

struct OrcAssignment {
    std::string track;
    OrcLayer layer = OrcLayer::Harmony;
    std::string instrument;  // MG-030 instrument name
    int program = 0;
    int low = 0, high = 127;
    int maxPolyphony = 1;
    std::vector<Articulation> articulations;
    std::string source;  // tuning | plan | program | role_default | rhythm
};

// Resolution order (spec Clarifications): the low tuning of the plan (MG-3547), plan INSTRUMENT with a matching program, the first instrument of the
// track's role with its program, the role default. Rhythm tracks resolve to the role default with source "rhythm".
OrcAssignment resolveInstrument(const mgl::Document& plan, const Track& track);

struct OrcSection {
    std::string section;
    int firstBar = 1;  // 1-based
    std::vector<std::string> active;  // tracks with a note starting in the section, score order
    int foreground = 0, harmony = 0, bass = 0, rhythm = 0;
    int maxVoices = 0;  // simultaneous pitched notes
    int lowest = 0, highest = 0;  // pitched range (0 when no pitched note)
};

struct OrcFinding {
    // orc.range | orc.polyphony | orc.articulation | orc.crowded_foreground | orc.no_foreground | orc.masking | orc.doubling
    std::string code;
    FindingSeverity severity = FindingSeverity::Warning;
    int bar = 1;
    std::string section;
    std::vector<std::string> tracks;
    Tick tick = 0;
    int pitch = -1;
    std::string explanation;
};

struct OrcOptions {
    std::string section;  // "" = every section
    std::size_t maxFindings = 500;
};

struct OrcReview {
    std::vector<OrcAssignment> assignments;
    std::vector<OrcSection> sections;
    std::vector<OrcFinding> findings;  // ordered by bar, code, tracks
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.orc.no_tracks | orch.orc.bad_request
    bool truncated = false;
};

OrcReview analyseOrchestration(const Snapshot& snapshot, const OrcOptions& options = {}, const RoleContext& ctx = {});
Json orchestrationReviewToJson(const OrcReview& review);

struct OrcRequest {
    std::string track;
    std::string section;     // plan section name
    std::string instrument;  // "" = keep; else an MG-030 instrument of the track's role
    bool allowDoubling = false;
    std::size_t candidates = 4;
    std::vector<std::string> strategies;  // optional explicit list (category orchestration, idiom or voice_leading)
    // MG-2374: optional texture style. "" = the MG-211 route unchanged; kVoicedPairTexture keeps only candidates whose
    // section part is a voiced pair (isVoicedPair), refuses one-voice instruments and tries max(4 x candidates,
    // 2 x strategies) attempts. The chosen strategy is written to the plan as the track's engine, as before.
    std::string texture;
};

struct OrcCandidate {
    std::string id;
    std::string strategy;
    std::uint64_t seed = 0;
    std::string instrument;
    int program = 0;
    std::vector<Note> notes;  // section notes of the dry run
    double median = 0;
    double separation = 1;
    double centrality = 0;
    bool doublesForeground = false;
    std::map<std::string, double> metrics;  // registry metric id -> normalized value (whole dry-run score)
    double distanceToCurrent = 1;
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
};

struct OrcError {
    std::string code;  // orch.orc.*
    std::string message;
};

struct OrcResult {
    std::vector<OrcCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    OrcAssignment instrument;  // the instrument every candidate was checked against
    OrcError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

// MG-2374: the voiced-pair texture style and its rule: notes grouped by exact start tick; every group has exactly two
// notes 3..12 semitones apart, and at every group's tick at most two notes sound.
inline constexpr const char* kVoicedPairTexture = "voiced_pair";
bool isVoicedPair(const std::vector<Note>& part);

OrcResult proposeOrchestration(const Snapshot& snapshot, const OrcRequest& request, const RoleContext& ctx = {});
ChangeRequest orchestrationProposal(const Snapshot& snapshot, const OrcCandidate& candidate);

}  // namespace mg::orch
