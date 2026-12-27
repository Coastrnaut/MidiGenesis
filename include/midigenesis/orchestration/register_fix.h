#pragma once
// MG-1456 (CAP-0135) staged register fix. Contract: specs/1456-mg-1456-candidate-chooser-musician-interact/contracts/
// interactions.md. For the first lint.band.sustained_overlap finding of the plan attached to a branch head, moves one of
// the two parts' REGISTER to a band where that finding is gone and stores the compiled plan as a pending proposal on a
// new draft branch "fix/register-<track>". The head of `branch` is never changed; approval is the existing branch
// promotion. Tries, in order: the MG-638 planner's suggested band for each part, then the second part moved +12, -12,
// +24, -24 semitones, then the first part the same way. Part of mg_core: no Qt, no network, mgl used read-only.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/theory/register_window.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRegisterFixBranchStem = "fix/register-";

struct StagedRegisterFix {
    std::string track;  // the part whose REGISTER moved
    std::optional<theory::RegisterBand> oldBand;  // as written (nullopt: none written)
    theory::RegisterBand newBand;
    std::string finding;  // the lint message that was fixed
    std::string how;      // "planner suggestion" | "octave +12" | ...
    std::string branch;   // the proposal's draft branch
    ws::RevisionId revision;      // the compiled proposal
    ws::RevisionId baseRevision;  // the head it was staged from (unchanged)
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in the proposal
    std::string text() const;
};

// Errors: orch.fix.not_permitted (not the person), orch.fix.no_plan (no attached plan, or it does not parse),
// orch.fix.no_finding, orch.fix.no_band, ws.plan.*, ws.bridge.*, ws.service.*, ws.store.*.
Result<StagedRegisterFix> stageRegisterFix(ws::WorkspaceService& service, std::string_view branch, const ws::Actor& actor);

}  // namespace mg::orch
