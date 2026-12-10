#pragma once
// midigenesis_ws studio host (MG-662, R6-061): injects the persistent SQLite store and project lock into the Qt-free
// studio command family (src/cli/studio/studio_core.h). See studio_host.cpp.
#include "studio_core.h"

namespace mg::wscli {

const studio::Host& studioHost();

}  // namespace mg::wscli
