#pragma once
// MG-1315: one warning when the studio opens a song workspace kept in a synchronised folder or on a network share, once per
// song per studio session (specs/1315-mg-1315-privacy-provider-studio-window-musician-guard). The place is judged by
// mg::locationRisk (core/song_location.h), the rules of the new-song location check, so the two never disagree. Qt-free;
// the memory of warned songs lives in this object only and is never stored.
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <string_view>

#include "midigenesis/core/song_location.h"
#include "midigenesis/shell/notifications.h"

namespace mg::shell {

// The File menu action the notice names and runs ("Export Portable Archive...", its label without the '&').
inline constexpr std::string_view kExportArchiveActionId = "exportArchive";
inline constexpr std::string_view kExportArchiveLabel = "Export Portable Archive...";

// Separators to '/', trailing separators removed, ASCII lower case on Windows only. No file-system call.
std::string normalisedSongPath(std::string_view path);
// The notice for one risky place: Warning, source Save, key "location:<normalised path>", one action that runs
// File > Export Portable Archive.... The sentence about the place is the new-song location check's own.
Notice syncedOpenNotice(const LocationRisk& risk, std::string_view songPath);

class SyncedOpenNotices {
public:
    // The notice to post when a song is opened: nothing for a classic .mgproj file (isWorkspace false), for a place without
    // risk, or for a song already warned about in this session (compared by normalised path).
    std::optional<Notice> onOpened(std::string_view path, bool isWorkspace);
    std::size_t warnedCount() const { return warned_.size(); }

private:
    std::set<std::string> warned_;
};

}  // namespace mg::shell
