#pragma once
// midigenesis_ws studio host (MG-662, R6-061): injects the persistent SQLite store and project lock into the Qt-free
// studio command family (src/cli/studio/studio_core.h). See studio_host.cpp.
#include <memory>
#include <string>

#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace mg::wscli {

const studio::Host& studioHost();

// MG-4961: a song of an older format, read through an upgraded scratch copy that goes with the returned store. The song's
// own folder is not changed. Also for a damaged song, as far as its damage lets it be read.
Result<std::shared_ptr<ws::WorkspaceStore>> openUpgradedCopy(const std::string& dir);

}  // namespace mg::wscli
