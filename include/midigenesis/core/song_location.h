#pragma once
// MG-1315: the risk of the place a song folder is kept, judged from the path text alone. The new-song location check
// (composer::checkLocation) and the notice on opening a song (shell::SyncedOpenNotices) both use these rules, so the two
// never disagree. Part of mg_core: no Qt, no file-system or operating-system call.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg {

// The path's parts between separators ('/' and '\\'), empty ones left out.
std::vector<std::string> pathComponents(std::string_view path);
// Whether one path component is the folder of a synchronising service (OneDrive, Dropbox, ...; case-insensitive).
bool isSyncFolderName(std::string_view component);

// The first path component that names a synchronised folder, else a network share (a path that starts with two separators),
// else none. Codes: composer.location.sync_folder, composer.location.network_share.
enum class LocationRiskKind { SyncFolder, NetworkShare };
struct LocationRisk {
    LocationRiskKind kind = LocationRiskKind::SyncFolder;
    std::string name;  // the matching component as written (SyncFolder); empty for NetworkShare
    std::string code;
    bool operator==(const LocationRisk&) const = default;
};
std::optional<LocationRisk> locationRisk(std::string_view path);

}  // namespace mg
