#pragma once

#include <filesystem>
#include <functional>
#include "midigenesis/core/result.h"

namespace mg::platform {
// Recheck the input before replacing it. On Windows, exclude open writers from
// the check. The caller's lock still serializes cooperating writers through rename.
Status checkedReplace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                      const std::function<void()>& check);
}  // namespace mg::platform
