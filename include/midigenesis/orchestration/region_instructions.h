#pragma once
// Region instructions (MG-453). Contract: specs/453-mg-453-region-instructions/contracts/region-instructions.md.
// The person attaches a prompt to a region of the song: an inclusive bar range, chosen tracks (none = every track),
// optionally chosen notes, constraints and a role. Resolving it against a song version gives the exact scope - the
// half-open tick range from the song's time map, the resolved tracks, the notes whose onset lies inside (in scope),
// notes sounding into the range from before (context only), the chosen notes, counts of everything left out, and the
// locked material inside - with every problem as a field diagnostic. The payload is exactly what a provider would
// receive (instruction, constraints, scope, tempo/metre/key, overlapping chords, in-scope notes only) together with a
// plain-language scope text, so the scope is shown before anything could be sent. A result for an instruction is
// checked with the MG-362 scope and lock checker (bars, tracks, footprint, locks) plus the chosen-note rule: when notes
// are chosen, only those may be modified or removed. Instructions are stored as immutable person-only records (brief
// blobs + region.instruction events keyed by the workspace id, naming the song version). Nothing here contacts a
// provider or writes a song version. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRegionInstructionSchema = "mg.region.instruction/1";
inline constexpr const char* kRegionInstructionPayloadSchema = "mg.region.instruction.payload/1";
inline constexpr const char* kRegionInstructionEventSchema = "mg.region.instruction.event/1";
inline constexpr const char* kRegionInstructionEvent = "region.instruction";
inline constexpr std::size_t kMaxInstructionTextBytes = 2000;
inline constexpr std::size_t kMaxInstructionTracks = 64;
inline constexpr std::size_t kMaxInstructionNotes = 512;
inline constexpr std::size_t kMaxInstructionConstraints = 16;
inline constexpr std::size_t kMaxInstructionConstraintBytes = 500;
inline constexpr int kMaxInstructionBar = 100000;
inline constexpr const char* kDefaultInstructionRole = "revision_specialist";

struct RegionInstruction {
    std::string text;
    int fromBar = 1, toBar = 1;          // 1-based, inclusive
    std::vector<std::string> tracks;     // names; empty = every track
    std::vector<StableId> notes;         // chosen notes (optional)
    std::vector<std::string> constraints;
    std::string role = kDefaultInstructionRole;
    bool operator==(const RegionInstruction&) const = default;
};

struct InstructionDiagnostic {
    std::string code;   // instruction.<field>
    std::string field;  // text, bars, tracks[i], notes[i], constraints[i], role
    std::string message;
    bool operator==(const InstructionDiagnostic&) const = default;
};

struct ScopedTrack {
    std::string name;
    std::size_t index = 0;
    StableId id = 0;
};
struct OmittedTrack {
    std::string name;
    std::size_t notes = 0;
};

struct InstructionScope {
    std::vector<InstructionDiagnostic> diagnostics;
    Tick fromTick = 0, toTick = 0;  // [fromTick, toTick)
    std::vector<ScopedTrack> tracks;
    std::vector<StableId> inScope;       // onset inside the range on scoped tracks, track then time order
    std::vector<StableId> soundingInto;  // onset before the range, still sounding at fromTick (context only)
    std::vector<StableId> chosen;
    std::vector<OmittedTrack> omittedTracks;  // tracks outside the instruction with their note counts
    std::size_t omittedNotes = 0;             // every note not in scope and not sounding into it
    std::vector<std::string> locked;          // protected material inside the scope, readable
    bool beyondEnd = false;                   // the range ends after the song's last bar
    bool ok() const { return diagnostics.empty(); }
};
InstructionScope resolveInstruction(const Composition& song, const RegionInstruction& instruction);

struct InstructionPayload {
    Json payload;           // mg.region.instruction.payload/1
    std::string scopeText;  // plain-language scope, shown before anything could be sent
    InstructionScope scope;
};
// Error orch.instruction.invalid (first diagnostic in the message). `versionLabel` names the song version (e.g. the
// revision id) in the scope text.
Result<InstructionPayload> instructionPayload(const Composition& song, const RegionInstruction& instruction, std::string_view versionLabel);

// MG-362 checkNotePatch with the instruction's bars, tracks and role, plus: when notes are chosen, modifications and
// removals of other notes are refused (ingest.instruction). Invalid instructions quarantine (ingest.instruction).
IngestResult checkInstructionPatch(const Composition& base, const RegionInstruction& instruction, const NotePatch& patch);

Json regionInstructionToJson(const RegionInstruction& instruction);
Result<RegionInstruction> regionInstructionFromJson(const Json& j);  // orch.instruction.record

struct StoredInstruction {
    RegionInstruction instruction;
    std::string hash;  // brief blob hash of the canonical record
    ws::RevisionId revision;
    std::string token;
    std::string branch;
    std::string summary;
    ws::EventId event;
    ws::UtcTime at;
};
// Person only (orch.instruction.not_permitted); resolved against the head of `branch` (orch.instruction.invalid);
// read-only workspaces refused (ws.service.read_only). One store transaction: blob + event.
Result<StoredInstruction> saveRegionInstruction(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view branch,
                                                const RegionInstruction& instruction, const TaskActor& actor, ws::UtcTime at);
// Oldest first; every record hash verified (orch.instruction.damaged).
Result<std::vector<StoredInstruction>> listRegionInstructions(ws::WorkspaceService& song);
Result<StoredInstruction> loadRegionInstruction(ws::WorkspaceService& song, std::string_view hash);  // orch.instruction.unknown

}  // namespace mg::orch
