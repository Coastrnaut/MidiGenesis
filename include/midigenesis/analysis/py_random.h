#pragma once
// Compatibility alias: the CPython random.Random port (MG-929) now lives in Qt-free core,
// include/midigenesis/core/py_random.h, as mg::pyrandom. Existing analysis users keep the old name.
#include "midigenesis/core/py_random.h"

namespace mg::analysis {
namespace pyrandom = ::mg::pyrandom;
}  // namespace mg::analysis
