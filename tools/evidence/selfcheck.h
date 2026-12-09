// `mg_evidence selfcheck RUN` (MG-908, port of evidence.py preflight, postflight and selfcheck_doc, MG-790 R6-078).
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <optional>
#include <vector>
#include <string>

namespace mgevidence {

inline constexpr const char* kSelfcheckSchema = "midigenesis.r6.selfcheck.v1";

struct SelfcheckOptions {
    std::string phase = "all";
    std::optional<fs::path> devBin, binRoot;
    std::optional<fs::path> cleanroomRecord;  // E26 arm B: the parent's evidence-build record comes from it (ruling (b))
    std::optional<std::string> probeCmd;  // JSON list (test only, as evidence.py --test-probe-cmd)
    std::optional<fs::path> observer;     // mg_repo_check (default: beside mg_evidence)
};

mg::Json selfcheck(const fs::path& root, const mg::Json& reg, const fs::path& run, const SelfcheckOptions& o);
// MG-950 run-all: evidence.py preflight(root, reg, a, run) and postflight(root, run, entries) without the file write.
std::vector<mg::Json> selfcheckPreflight(const fs::path& root, const mg::Json& reg, const SelfcheckOptions& o,
                                         const fs::path& run);
std::vector<mg::Json> selfcheckPostflight(const fs::path& root, const fs::path& run, const mg::Json& entries);

}  // namespace mgevidence
