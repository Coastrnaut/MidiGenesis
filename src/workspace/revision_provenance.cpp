// Per-revision build provenance (MG-645, R6-003). See revision_provenance.h.
#include "midigenesis/workspace/revision_provenance.h"

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/project.h"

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

namespace {
std::string checkOf(const Toolchain& t, std::string_view subject) {
    return sha256Hex("mg.build/1\n" + std::string(subject) + "\n" + t.toJson().dump()).substr(0, 16);
}
}  // namespace

Json recordedBuildJson(const Toolchain& t, std::string_view subject) {
    Json j = Json::object();
    j["tools"] = t.toJson();
    j["check"] = checkOf(t, subject);
    return j;
}

std::optional<Toolchain> recordedBuildFromJson(const Json& j, std::string_view subject) {
    Toolchain t;
    if (!j.isObject() || j.asObject().size() != 2 || !toolchainFromJson(j["tools"], t) || j["check"].asString() != checkOf(t, subject))
        return std::nullopt;
    return t;
}

Toolchain toolchainOf(const RevisionRecord& r) {
    const RevisionProvenance p = revisionProvenance(r);
    Toolchain t;
    t.compiler = p.compiler;
    t.fpMode = p.fpMode;
    t.buildType = p.buildType;
    t.engineVersion = p.engineVersion;
    return t;
}

}  // namespace mg::ws
