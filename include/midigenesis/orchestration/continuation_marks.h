#pragma once
// MG-1311a (CAP-0025 AC-1): after "Continue offline", which parts of a task were kept from the provider and which are
// new offline. Contract: specs/1311-mg-1311-privacy-provider-song-workspace-musician-present/contracts/. Read only: no
// provider call, no write. Part of mg_core: no Qt.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ai {
class ProviderProfileRegistry;
}

namespace mg::orch {

enum class PartOrigin { Kept, New, Unknown };
std::string_view partOriginName(PartOrigin o);  // kept | new | unknown

struct ContinuationMark {
    std::string candidate;  // the candidate's record hash
    PartOrigin origin = PartOrigin::Unknown;
    // Kept: the profile's label (registry, else the id), " (mock)" when mocked, then " - <model>" when known.
    // New: "offline". Unknown: "" (the record's origin cannot be read).
    std::string label;
};

// Empty when the task's assignment history holds no "resume: continue offline" version. Otherwise one mark per stored
// candidate of the task, in storage order: an offline candidate is New, any other profile Kept. Errors:
// orch.session.not_found, cand.*, ws.store.*.
Result<std::vector<ContinuationMark>> continuationMarks(ws::WorkspaceService& service, const ws::TaskId& task,
                                                        const ai::ProviderProfileRegistry* profiles = nullptr);

}  // namespace mg::orch
