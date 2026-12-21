#pragma once
// MG-3808: one reference file for the originality screen, read by the same rules for `studio screen` and for the studio's
// page "Originality". Read-only, offline, Qt-free.
#include <string>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/result.h"

namespace mg::ws {

inline constexpr const char* kReferenceFormatError = "ws.screen_reference.format";  // a kind of file that is not read
inline constexpr const char* kReferenceReadError = "ws.screen_reference.read";      // no such file
inline constexpr const char* kReferenceParseError = "ws.screen_reference.parse";    // the file holds no song

// Fills identity {file, sha256}, lines and score of a source from the song in `path` (UTF-8). An MGL plan is realised with
// seed 1. The caller adds label, provenance, version and approver. The identity has the file's name, never its folder.
Result<analysis::ScreenSource> readScreenReference(const std::string& path);

}  // namespace mg::ws
