// The list of outputs of a release manifest (release.cpp), for `release assemble` and its test.
#pragma once

#include "files.h"

#include "midigenesis/core/json.h"

namespace mgevidence {

// MG-5003: {path below `out`: sha256} of every file, without README.md and release-manifest.json. Refuses with
// `evidence.io.list` or `evidence.io.read` when the list or a hash would not be whole.
mg::Json releaseOutputs(const fs::path& out);

}  // namespace mgevidence
