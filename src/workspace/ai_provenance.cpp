// MG-1225: AI provenance mark of an exported version, derived from stored version records only.
#include "midigenesis/workspace/ai_provenance.h"

#include <set>
#include <string>
#include <vector>

namespace mg::ws {

std::string modelLabel(std::string_view raw) {  // MG-4146
    std::string out;
    for (const char c : raw.substr(0, 128)) {
        const auto u = static_cast<unsigned char>(c);
        out.push_back(u <= 0x20 || u >= 0x7f || c == '@' || c == '\\' ? '-' : c);
    }
    if (out.empty() || !validateProviderRef(ProviderRef{"label", out}).ok()) return kUnknownModel;
    return out;
}

namespace {
std::string shownModel(const std::string& model) { return model.empty() || model == kUnknownModel ? "unknown model" : model; }
}  // namespace

std::optional<exporter::AiProvenanceMark> aiProvenanceMark(WorkspaceService& service, const Snapshot& snap, const ApprovalAuthorLookup& lookup) {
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
            models.insert(shownModel(m.provider ? m.provider->model : std::string()));
            if (agent && !m.role.empty()) roles.insert(m.role);
        } else if (lookup && m.authorType == ActorKind::User) {  // MG-4146 (AC-5): an approval stored before, read only
            if (const auto a = lookup(m); a && a->author == StoredAuthor::Model) {
                modelWritten = true;
                models.insert(shownModel(a->model));
            }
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
