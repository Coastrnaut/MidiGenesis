#pragma once

#include <filesystem>
#include <functional>
#include "midigenesis/core/result.h"

namespace mg::platform {
// Recheck the input before replacing it. On Windows, exclude open writers from
// the check. The caller's lock still serializes cooperating writers through rename.
Status checkedReplace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                      const std::function<void()>& check);
// MG-4880: puts `tmp` in place of `target` after `check` has passed on the old file, which is first moved aside under a
// name of its own (`<target>.<pid>-<n>.old`, held without writers on Windows); `check` receives that path, or an empty
// path when `target` did not exist. The new file is given the name without replacing anything, so a file another
// program put there after the check is never replaced; the set-aside file is then removed. When `check` throws, the
// old file is put back and the exception goes on. Errors: io.changed (a file took the name during the save: kept; the
// set-aside file is named), io.rename (try again: the old file is back), io.flush, io.folder_flush (in place).
// Between the move aside and the placement the name is empty for a moment: a reader that takes no lock can find no
// file there, and a crash in that moment leaves the old file only under the set-aside name.
Status checkedPlace(const std::filesystem::path& tmp, const std::filesystem::path& target,
                    const std::function<void(const std::filesystem::path&)>& check);
}  // namespace mg::platform
