#pragma once
// Inline correction (MG-456). Contract: specs/456-mg-456-inline-correction/contracts/inline-correction.md.
// The person asks for a targeted revision of one stored candidate (MG-363) with a region instruction (MG-453) aimed at
// the candidate's music. The request is recorded first (candidate.correction event, subject = the candidate's task,
// naming the parent record and the instruction record). A correction - from the offline native operations here or from
// any engine as an exact note patch against the parent's music - becomes a NEW child candidate of the same task and the
// same base version: it must stay inside the instruction (checkInstructionPatch on the parent's music), the combined
// change against the base must pass the task's own scope and every lock (checkNotePatch on the base), and it must
// differ from the parent. The child is stored through storeIngestedCandidate (its own candidate draft branch; never
// main), with one candidate.lineage event {parent, child, request} in the same commit as its record (MG-5278, contract:
// specs/5278-mg-5278-correction-and-link-together/contracts/correction-storing.md). The parent record, patch and version are
// never rewritten: they stay loadable and approvable byte for byte. Only the person requests corrections. Nothing
// here contacts a provider. Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCorrectionEventSchema = "mg.candidate.correction/1";
inline constexpr const char* kCorrectionEvent = "candidate.correction";
inline constexpr const char* kLineageEventSchema = "mg.candidate.lineage/1";
inline constexpr const char* kLineageEvent = "candidate.lineage";

struct CorrectionRequest {
    std::string id;      // event id of the request
    std::string parent;  // parent candidate record hash
    ws::TaskId task;
    RegionInstruction instruction;
    std::string instructionHash;  // brief blob of the instruction
    ws::UtcTime at;
};
// Person only (orch.correction.not_permitted). The instruction is resolved against the parent candidate's music
// (orch.correction.instruction with the first problem). Errors: cand.*, ws.service.read_only, ws.store.*.
// MG-5278: an open request of the same original and instruction (no link names it, no saved revision owns it) is returned
// with its own id and time instead of storing a second one.
Result<CorrectionRequest> requestCorrection(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view parentRecordHash,
                                            const RegionInstruction& instruction, const TaskActor& actor, ws::UtcTime at);
// Every correction request of a task, oldest first.
Result<std::vector<CorrectionRequest>> correctionRequests(ws::WorkspaceService& song, const ws::TaskId& task);

// Offline native corrections applied to the chosen notes (or every in-scope note) of the instruction on the parent's
// music. Locked notes are never touched (they are skipped and named in `skipped`).
enum class NativeCorrectionKind { Transpose, Velocity, Remove, Lengthen };
std::string_view nativeCorrectionName(NativeCorrectionKind k);  // transpose | velocity | remove | lengthen
struct NativeCorrection {
    NativeCorrectionKind kind = NativeCorrectionKind::Transpose;
    int amount = 0;  // semitones, velocity steps, or percent of the note length (lengthen)
};
struct NativeCorrectionResult {
    NotePatch patch;                // relative to the parent's music
    std::vector<StableId> skipped;  // locked notes left unchanged
};
// Errors: orch.correction.instruction, orch.correction.amount (0 or out of range).
Result<NativeCorrectionResult> nativeCorrectionPatch(const Composition& parentMusic, const RegionInstruction& instruction,
                                                     const NativeCorrection& correction);

struct ChildCandidate {
    StoredCandidate stored;  // the child (created = false when the same child already existed)
    std::string parent;
    std::string request;
};
// Errors: orch.correction.unknown_request, orch.correction.scope (outside the instruction; issue codes in the message),
// orch.correction.locked / orch.correction.task_scope (combined change refused on the base), orch.correction.noop,
// cand.*, ws.service.read_only, ws.store.*. MG-5278: a correction that lies in the song without its link (stored before
// MG-5278) gets the link and is returned (created = false); orch.correction.noop is only for other candidates.
Result<ChildCandidate> storeCorrectionCandidate(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                                const NotePatch& correction, const CandidateProvenance& provenance, ws::UtcTime at);

struct LineageLink {
    std::string parent, child, request;
    ws::UtcTime at;
};
Result<std::vector<LineageLink>> candidateLineage(ws::WorkspaceService& song, const ws::TaskId& task);
// Record hashes from the original candidate to `recordHash` (inclusive). Errors: orch.correction.lineage (cycle).
Result<std::vector<std::string>> lineageChain(ws::WorkspaceService& song, const ws::TaskId& task, std::string_view recordHash);

}  // namespace mg::orch
