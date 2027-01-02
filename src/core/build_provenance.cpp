// Build provenance of this program (MG-645, R6-003). The configure-time values come from the generated header
// (cmake/MidiGenesisBuildProvenance.cmake); the build type from the per-configuration definition MG_BUILD_TYPE set on
// this source in src/CMakeLists.txt; the /fp mode from the compiler's own predefined macros, so the mode this file (and
// mg_core) was really compiled with is reported even when a tree adds /fp through a target option.
#include "midigenesis/core/build_provenance.h"

#include <algorithm>
#include <iterator>
#include <string_view>

#include "midigenesis/build_commit.h"  // MG-4111: MG_BUILD_SOURCE_COMMIT, rewritten at every build when it changes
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

std::string BuildProvenance::commitText() const {
    const std::string_view s = sourceCommit;
    const bool dirty = s.size() == 46 && s.substr(40) == "-dirty";
    const std::string_view hex = s.substr(0, 40);
    const bool ok = (s.size() == 40 || dirty) &&
                    std::all_of(hex.begin(), hex.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
    if (!ok) return "commit unknown";
    return "commit " + std::string(s.substr(0, 10)) + (dirty ? " with changes" : "");
}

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

namespace {

struct ToolField {
    const char* name;
    std::string Toolchain::*value;
    bool mayBeUnused;
};
constexpr ToolField kToolFields[] = {  // sorted by name
    {"buildType", &Toolchain::buildType, false}, {"cmake", &Toolchain::cmake, false},
    {"compiler", &Toolchain::compiler, false},   {"engineVersion", &Toolchain::engineVersion, false},
    {"fpMode", &Toolchain::fpMode, false},       {"platformSdk", &Toolchain::platformSdk, true},
    {"python", &Toolchain::python, false},       {"qt", &Toolchain::qt, true},
    {"sourceCommit", &Toolchain::sourceCommit, false}};

bool plainValue(const std::string& v) {  // no separator of a path, an address or a drive
    return !v.empty() && v.size() <= 64 && std::all_of(v.begin(), v.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || std::string_view(" ._+-()").find(c) != std::string_view::npos;
    });
}

}  // namespace

Json Toolchain::toJson() const {
    Json j = Json::object();
    for (const ToolField& f : kToolFields) j[f.name] = this->*f.value;
    return j;
}

std::vector<std::string> Toolchain::missing() const {
    std::vector<std::string> out;
    for (const ToolField& f : kToolFields)
        if (this->*f.value == "unknown") out.push_back(f.name);
    return out;
}

std::vector<std::string> Toolchain::differsFrom(const Toolchain& other) const {
    std::vector<std::string> out;
    for (const ToolField& f : kToolFields)
        if (this->*f.value != other.*f.value) out.push_back(f.name);
    return out;
}

bool Toolchain::valid() const {
    return std::all_of(std::begin(kToolFields), std::end(kToolFields),
                       [&](const ToolField& f) { return plainValue(this->*f.value) && (f.mayBeUnused || this->*f.value != "not_used"); });
}

const Toolchain& thisToolchain() {
    static const Toolchain t = [] {
        const BuildProvenance& b = thisBuild();
        Toolchain x;
        x.compiler = b.compiler;
        x.fpMode = b.fpMode;
        x.buildType = b.buildType;
        x.engineVersion = b.engineVersion;
        x.sourceCommit = b.sourceCommit;
        x.qt = MG_BUILD_QT_VERSION;
        x.python = MG_BUILD_PYTHON_VERSION;
        x.cmake = MG_BUILD_CMAKE_VERSION;
        x.platformSdk = MG_BUILD_PLATFORM_KIT_VERSION;
        return x;
    }();
    return t;
}

Json toolchainReport(const Toolchain& t) {
    Json j = t.toJson();
    Json names = Json::array();
    for (const std::string& n : t.missing()) names.push(Json(n));
    j["missing"] = names;
    return j;
}

bool toolchainFromJson(const Json& j, Toolchain& out) {
    if (!j.isObject() || j.asObject().size() != std::size(kToolFields)) return false;
    Toolchain t;
    for (const ToolField& f : kToolFields) {
        if (!j.contains(f.name) || !j[f.name].isString()) return false;
        t.*f.value = j[f.name].asString();
    }
    if (!t.valid()) return false;
    out = std::move(t);
    return true;
}

SourceCommitMatch compareSourceCommit(std::string_view recorded, std::string_view running) {
    const auto missing = [](std::string_view commit) { return commit.empty() || commit == "unknown"; };
    if (missing(recorded)) return {"unknown", "the version does not name the source commit of its build"};
    if (missing(running)) return {"unknown", "this program does not know its own source commit"};
    constexpr std::string_view kDirty = "-dirty";
    const auto clean = [&](std::string_view commit) { return commit.ends_with(kDirty) ? commit.substr(0, commit.size() - kDirty.size()) : commit; };
    if (clean(recorded) != clean(running))
        return {"different", "the version names the source commit " + std::string(recorded) + ", this program " + std::string(running)};
    const std::string both = "both name the source commit " + std::string(clean(recorded));
    if (recorded.ends_with(kDirty) || running.ends_with(kDirty))
        return {"unknown", both + ", but a build had changes that the commit does not hold"};
    return {"same", both};
}

}  // namespace mg
