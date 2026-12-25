// MG-1311a: marks of kept and new parts after "Continue offline" (include/midigenesis/orchestration/continuation_marks.h).
#include "midigenesis/orchestration/continuation_marks.h"

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/task_assignment.h"

namespace mg::orch {

std::string_view partOriginName(PartOrigin o) {
    switch (o) {
        case PartOrigin::Kept: return "kept";
        case PartOrigin::New: return "new";
        case PartOrigin::Unknown: break;
    }
    return "unknown";
}

Result<std::vector<ContinuationMark>> continuationMarks(ws::WorkspaceService& service, const ws::TaskId& task,
                                                        const ai::ProviderProfileRegistry* profiles) {
    AssignmentService assignments(service.store());
    auto history = assignments.history(task);
    if (!history.ok()) return history.error();
    bool continued = false;
    for (const auto& v : history.value()) continued = continued || v.reason == "resume: continue offline";
    std::vector<ContinuationMark> out;
    if (!continued) return out;
    auto list = listCandidates(service, task);
    if (!list.ok()) return list.error();
    for (const auto& c : list.value()) {
        ContinuationMark m;
        m.candidate = c.recordHash;
        const auto& p = c.record.provenance;
        if (p.providerProfile.empty()) {
            m.origin = PartOrigin::Unknown;
        } else if (p.providerProfile == kOfflineProfile) {
            m.origin = PartOrigin::New;
            m.label = "offline";
        } else {
            m.origin = PartOrigin::Kept;
            const ai::ProviderProfile* known = profiles ? profiles->find(p.providerProfile) : nullptr;
            m.label = known && !known->label.empty() ? known->label : p.providerProfile;
            if (p.mock) m.label += " (mock)";
            if (!p.model.empty()) m.label += " - " + p.model;
        }
        out.push_back(std::move(m));
    }
    return out;
}

}  // namespace mg::orch
