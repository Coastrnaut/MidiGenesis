#pragma once
// MG-4218: a song file's identity and a path's comparable text, for tying a consent to the place of a song. Platform
// seam (one implementation file per platform, chosen in src/CMakeLists.txt: file_identity_windows.cpp, else
// file_identity_posix.cpp); kept out of platform.h so that only its few users include it. Qt-free.
#include <filesystem>
#include <optional>
#include <string>

namespace mg::platform {

// The identity of an existing file, stable while the file is written in place and new for a copy, a restore or a file
// made again under the same name: Windows "<volume serial>:<file id>" (the 128-bit id where the file system gives one,
// else the 64-bit index), opened for no access with every sharing mode so no reader or writer is blocked; Linux
// "<device>:<inode>:<creation time>" from statx, macOS the same from st_birthtimespec, so a number the file system gives
// again to a new file is not taken for the old one. Where no creation time is known (another POSIX system, or a Linux
// file system or kernel that reports none) it is "<device>:<inode>" and `complete` (if given) is set false; Windows and
// a known creation time set it true. Nothing when the file cannot be opened or is not a regular file.
std::optional<std::string> fileIdentity(const std::filesystem::path& path, bool* complete = nullptr);
// A path's comparable text: absolute and lexically normal, '/' separators; on Windows (case-insensitive names) in lower
// case, with short names (C:/Users/RUNNER~1) written in full as far as the path exists. Never resolves links; empty for an
// empty path.
std::string comparablePath(const std::filesystem::path& path);

}  // namespace mg::platform
