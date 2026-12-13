// MG-1506 `kit verify --bundle DIR`: a result bundle that lies whole or in parts in a folder, checked where it lies.
// Nothing is written: the parts are joined in memory only. Contract:
// specs/1506-mg-1506-evidence-checks-mg-evidence-musician-guard/contracts/kit-verify.md.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence::kit::rec {

// One finding of `kit verify`: a path, a short code and a detail.
mg::Json finding(const std::string& path, const std::string& code, const std::string& detail);

struct BundleCheck {
    mg::Json findings = mg::Json::array();
    int partsChecked = 0;
    int filesInside = 0;
    int skipped = 0;  // entries with a sealed name; they are counted, never named or opened
};
BundleCheck checkBundleFolder(const fs::path& dir);

}  // namespace mgevidence::kit::rec
