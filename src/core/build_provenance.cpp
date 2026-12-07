// Build provenance of this program (MG-645, R6-003). The configure-time values come from the generated header
// (cmake/MidiGenesisBuildProvenance.cmake); the build type from the per-configuration definition MG_BUILD_TYPE set on
// this source in src/CMakeLists.txt; the /fp mode from the compiler's own predefined macros, so the mode this file (and
// mg_core) was really compiled with is reported even when a tree adds /fp through a target option.
#include "midigenesis/core/build_provenance.h"

#include <string_view>

#include "midigenesis/build_provenance_config.h"

#ifndef MG_BUILD_TYPE
#define MG_BUILD_TYPE ""
#endif

namespace mg {
namespace {

std::string fpMode() {
#if defined(_MSC_VER) && defined(_M_FP_STRICT)
    return "strict";
#elif defined(_MSC_VER) && defined(_M_FP_FAST)
    return "fast";
#elif defined(_MSC_VER) && defined(_M_FP_PRECISE)
    return "precise";
#elif defined(__GNUC__) && defined(__FAST_MATH__)
    return "fast";
#elif defined(__GNUC__) && defined(MG_FP_CONTRACT_OFF)
    return "precise";  // C46a-2: -ffp-contract=off (mg_apply_flags), the meaning of MSVC /fp:precise (MG-983)
#else
    const std::string_view configured = MG_BUILD_FP_FLAG;
    if (configured == "precise" || configured == "fast" || configured == "strict") return std::string(configured);
#if defined(_MSC_VER)
    return "precise";  // no /fp option and no _M_FP_* macro: MSVC compiles with its documented default, /fp:precise
#else
    return "unknown";
#endif
#endif
}

std::string buildType() {
    const std::string_view t = MG_BUILD_TYPE;
    if (t == "Debug" || t == "Release" || t == "RelWithDebInfo" || t == "MinSizeRel") return std::string(t);
    return "unknown";
}

std::string compiler() {
    std::string id = MG_BUILD_COMPILER_ID;
    std::string version = MG_BUILD_COMPILER_VERSION;
    std::string s = id + " " + version;
    if (s.size() > 64) s.resize(64);  // bounded like every stored provenance value
    return s;
}

}  // namespace

Json BuildProvenance::toJson() const {
    Json j = Json::object();
    j["compiler"] = compiler;
    j["fpMode"] = fpMode;
    j["buildType"] = buildType;
    j["engineVersion"] = engineVersion;
    j["sourceCommit"] = sourceCommit;
    j["qt"] = qt;
    return j;
}

std::string BuildProvenance::versionJsonLine() const { return toJson().dump(); }

const BuildProvenance& thisBuild() {
    static const BuildProvenance b = [] {
        BuildProvenance p;
        p.compiler = compiler();
        p.fpMode = fpMode();
        p.buildType = buildType();
        p.engineVersion = std::string("midigenesis ") + MIDIGENESIS_VERSION;
        p.sourceCommit = MG_BUILD_SOURCE_COMMIT;
        p.qt = MG_BUILD_QT != 0;
        return p;
    }();
    return b;
}

}  // namespace mg
