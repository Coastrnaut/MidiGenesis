#pragma once
// Build provenance of this program (MG-645, R6-003; RP-169): the one Qt-free helper behind `--version --json` of
// midigenesis, midigenesis_ws and midigenesis_ws_mcp (and midigenesis_studio_core in R6-061), the per-revision
// provenance of the workspace and the `build` object of the reproducibility manifest. Values name the build only
// (compiler id and full version, /fp mode, build type, engine version, source commit, Qt flag): never paths, user names
// or credentials. Part of mg_core: no Qt, no network, no filesystem.
#include <string>

#include "midigenesis/core/json.h"

namespace mg {

struct BuildProvenance {
    std::string compiler;       // "<compiler id> <full version>", e.g. "MSVC 19.50.35717.0"
    std::string fpMode;         // precise | fast | strict | unknown (the mode mg_core was compiled with)
    std::string buildType;      // Debug | Release | RelWithDebInfo | MinSizeRel | unknown
    std::string engineVersion;  // "midigenesis <version>" (the workspace's kEngineVersion)
    std::string sourceCommit;   // 40 hex characters, optional "-dirty", or "unknown" (captured at configure time)
    bool qt = false;            // the tree was configured with MIDIGENESIS_BUILD_QT
    bool operator==(const BuildProvenance&) const = default;

    // {"buildType","compiler","engineVersion","fpMode","qt","sourceCommit"}
    Json toJson() const;
    // Canonical one-line JSON object printed by `--version --json` (sorted keys, no whitespace).
    std::string versionJsonLine() const;
};

// The provenance of the running build (computed once).
const BuildProvenance& thisBuild();

}  // namespace mg
