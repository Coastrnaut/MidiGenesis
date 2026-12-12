// MG-1225: AI provenance mark of an exported version, derived from stored version records only.
#include "midigenesis/workspace/ai_provenance.h"

#include <set>
#include <string>
#include <vector>

namespace mg::ws {

std::optional<exporter::AiProvenanceMark> aiProvenanceMark(WorkspaceService& service, const Snapshot& snap) {
    std::set<std::string> visited, models, roles;
    std::vector<std::string> todo{snap.revision.id.str()};
    bool modelWritten = false;
    while (!todo.empty()) {
        const std::string id = todo.back();
        todo.pop_back();
        if (!visited.insert(id).second) continue;
        auto md = service.revisionMetadata(id);
        if (!md.ok()) continue;  // an unreadable record adds nothing (never guessed)
        const RevisionMetadata& m = md.value();
        const bool agent = m.authorType == ActorKind::Agent;
        if (agent || m.provider) {
            modelWritten = true;
            models.insert(m.provider && !m.provider->model.empty() ? m.provider->model : "unknown model");
            if (agent && !m.role.empty()) roles.insert(m.role);
        }
        if (m.baseRevision) todo.push_back(m.baseRevision->str());
        for (const auto& p : m.mergeParents) todo.push_back(p.str());
    }
    if (!modelWritten) return std::nullopt;
    exporter::AiProvenanceMark mark;
    mark.models.assign(models.begin(), models.end());
    mark.roles.assign(roles.begin(), roles.end());
    mark.appVersion = MIDIGENESIS_VERSION;
    mark.revisionToken = snap.token.str();
    return mark;
}

}  // namespace mg::ws
