#pragma once
// Build provenance of this program (MG-645, R6-003; RP-169): the one Qt-free helper behind `--version --json` of
// midigenesis, midigenesis_ws and midigenesis_ws_mcp (and midigenesis_studio_core in R6-061), the per-revision
// provenance of the workspace and the `build` object of the reproducibility manifest. Values name the build only
// (compiler id and full version, /fp mode, build type, engine version, source commit, Qt flag): never paths, user names
// or credentials. Part of mg_core: no Qt, no network, no filesystem.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg {

struct BuildProvenance {
    std::string compiler;       // "<compiler id> <full version>", e.g. "MSVC 19.50.35717.0"
    std::string fpMode;         // precise | fast | strict | unknown (the mode mg_core was compiled with)
    std::string buildType;      // Debug | Release | RelWithDebInfo | MinSizeRel | unknown
    std::string engineVersion;  // "midigenesis <version>" (the workspace's kEngineVersion)
    std::string sourceCommit;   // 40 hex characters, optional "-dirty", or "unknown" (taken at every build, MG-4111)
    bool qt = false;            // the tree was configured with MIDIGENESIS_BUILD_QT
    bool operator==(const BuildProvenance&) const = default;

    // {"buildType","compiler","engineVersion","fpMode","qt","sourceCommit"}
    Json toJson() const;
    // Canonical one-line JSON object printed by `--version --json` (sorted keys, no whitespace).
    std::string versionJsonLine() const;
    // MG-4111: the commit for the text form of --version: "commit <first 10 characters>", followed by " with changes"
    // for a "-dirty" commit, or "commit unknown" (anything that is not 40 hex characters with an optional "-dirty").
    std::string commitText() const;
};

// The provenance of the running build (computed once).
const BuildProvenance& thisBuild();

// MG-2609: every tool behind a build, by exact version. Each value is text of 1 to 64 bytes without a path: a version,
// "unknown" (not recorded) or "not_used" (qt and platformSdk only). `--version --json` keeps its six fields; this is what
// versions, audit records, export settings and experiment runs keep.
struct Toolchain {
    std::string compiler = "unknown", fpMode = "unknown", buildType = "unknown", engineVersion = "unknown", sourceCommit = "unknown";
    std::string qt = "unknown", python = "unknown", cmake = "unknown", platformSdk = "unknown";
    bool operator==(const Toolchain&) const = default;

    Json toJson() const;                       // the nine values
    std::vector<std::string> missing() const;  // names of the values that are "unknown", sorted
    std::vector<std::string> differsFrom(const Toolchain& other) const;  // names of the values that are not equal, sorted
    bool valid() const;                        // every value within the bounds above
};

// The toolchain of the running build (computed once).
const Toolchain& thisToolchain();
// toJson() with "missing": the names of the unknown values.
Json toolchainReport(const Toolchain& t);
// Reads exactly the nine keys; false (and `out` unchanged) for another key, a missing one or a value out of bounds.
bool toolchainFromJson(const Json& j, Toolchain& out);

// MG-4748: whether a recorded version and the running program come from the same source. `state`: "same" (equal and clean),
// "different" (two other commits, dirty or not) or "unknown" (a side names none, or the commit is equal and a build had changes
// that the commit does not hold). `reason`: one sentence for a report.
struct SourceCommitMatch {
    std::string state, reason;
};
SourceCommitMatch compareSourceCommit(std::string_view recorded, std::string_view running);

}  // namespace mg
