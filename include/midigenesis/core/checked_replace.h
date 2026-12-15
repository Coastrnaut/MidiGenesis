#pragma once

#include <filesystem>
#include <functional>
#include "midigenesis/core/result.h"

namespace mg::platform {
// Recheck the input before replacing it. On Windows, exclude open writers from
// the check through the rename. Concurrent renames still need the caller's lock.
Status checkedReplace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                      const std::function<void()>& check);
}  // namespace mg::platform
