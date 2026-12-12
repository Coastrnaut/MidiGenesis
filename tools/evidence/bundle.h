// Deterministic run bundles (MG-910, Round 7 G2): evidence.py bundle / verify (MG-791) and the bundle comparison of
// the clean-room report in compare mode (MG-795) in C++. A bundle is a stored zip of a run folder: a content part (the
// canonical form of every file: volatile keys, times and absolute paths removed) and an environment part (raw copies,
// the environment files and every file under a `recorded/` folder as a whole, environment.json), plus
// bundle-manifest.json with a sha256 root per part.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"
#include "zipstore.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

inline constexpr const char* kBundleSchema = "midigenesis.r6.bundle_manifest.v1";
inline constexpr const char* kVerifySchema = "midigenesis.r6.bundle_verify.v1";
inline constexpr const char* kCleanroomSchema = "midigenesis.r6.cleanroom_report.v1";

std::string canonicalFile(const std::string& rel, const std::string& raw);  // evidence.canonical
bool volatileString(const std::string& s);                                  // evidence.volatile_str
mg::Json stripVolatile(const mg::Json& v);                                  // evidence.strip_volatile

mg::Json bundleWrite(const fs::path& run, const fs::path& out);  // writes out and bundle-manifest.json beside it
mg::Json bundleVerify(const fs::path& zip);
// MG-1506: the same check on the bytes of a bundle, for a bundle that lies in parts. Faults come back as data, a damaged
// file inside included. Entries with a sealed name are counted in `skipped` and left out of everything else.
struct BundleContent {
    std::string error;     // why the bytes are not a bundle; empty when they are
    std::string manifest;  // the bundle's own list, as it stands inside
    int files = 0;
    int skipped = 0;
    std::vector<std::pair<std::string, std::string>> mismatches;  // path or root name, reason
};
BundleContent bundleVerifyBytes(const std::string& bytes);
// The bundle's environment.runtime record (crt_mode, ucrtbase, math_runtime, job_desktop from the run logs, note)
mg::Json runtimeRecord(const std::vector<std::string>& texts);
// The bundle's archive (exit 3 "cannot read bundle <name>: ..." when missing or not a zip) as lineage reads it:
// every entry by name (the last of a repeated name), a bad CRC is the same exit 3.
std::map<std::string, std::string> openBundle(const fs::path& zip);
// The comparison report of two bundles (cleanroom compare mode): the document and its Markdown.
mg::Json compareReport(const fs::path& reference, const fs::path& candidate);
std::string cleanroomMd(const mg::Json& doc);

}  // namespace mgevidence
