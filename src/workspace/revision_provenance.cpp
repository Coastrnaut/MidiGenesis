// Per-revision build provenance (MG-645, R6-003). See revision_provenance.h.
#include "midigenesis/workspace/revision_provenance.h"

#include "midigenesis/core/build_provenance.h"

namespace mg::ws {

void stampBuildProvenance(RevisionRecord& r) {
    const auto& b = mg::thisBuild();
    r.buildCompiler = b.compiler;
    r.buildFpMode = b.fpMode;
    r.buildType = b.buildType;
    r.engineVersion = std::string(kEngineVersion);
}

RevisionProvenance revisionProvenance(const RevisionRecord& r) {
    return {r.buildCompiler, r.buildFpMode, r.buildType, r.engineVersion.value_or(std::string(kUnknownProvenance))};
}

bool validRevisionProvenance(const RevisionRecord& r) {
    for (const auto* v : {&r.buildCompiler, &r.buildFpMode, &r.buildType})
        if (v->empty() || v->size() > kMaxProvenanceBytes) return false;
    return true;
}

}  // namespace mg::ws
