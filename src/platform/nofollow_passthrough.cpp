// Platform seam noFollowOpenPath on Windows, Linux and other non-Apple targets (docs/lab/macos.md MAC-RUN-010): the
// path is handed to the no-follow open unchanged, so these platforms behave exactly as before the seam. Compiled for
// every target but Apple (src/CMakeLists.txt); macOS has nofollow_macos.cpp.
#include "midigenesis/core/platform.h"

namespace mg::platform {

std::filesystem::path noFollowOpenPath(const std::filesystem::path& path, std::string& refusedLink) {
    refusedLink.clear();
    return path;
}

}  // namespace mg::platform
