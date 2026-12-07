// `mg_evidence selfcheck RUN` (MG-908, port of evidence.py preflight, postflight and selfcheck_doc, MG-790 R6-078).
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <optional>
#include <string>

namespace mgevidence {

inline constexpr const char* kSelfcheckSchema = "midigenesis.r6.selfcheck.v1";

struct SelfcheckOptions {
    std::string phase = "all";
    std::optional<fs::path> devBin, binRoot;
    std::optional<std::string> probeCmd;  // JSON list (test only, as evidence.py --test-probe-cmd)
    std::optional<fs::path> observer;     // mg_repo_check (default: beside mg_evidence)
};

mg::Json selfcheck(const fs::path& root, const mg::Json& reg, const fs::path& run, const SelfcheckOptions& o);

}  // namespace mgevidence
