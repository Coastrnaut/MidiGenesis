// MG-1315 the risk of the place a song folder is kept. See include/midigenesis/core/song_location.h.
#include "midigenesis/core/song_location.h"

#include <cctype>

namespace mg {

std::vector<std::string> pathComponents(std::string_view path) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : path) {
        if (c == '\\' || c == '/') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool isSyncFolderName(std::string_view component) {
    std::string l(component);
    for (char& c : l) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return l == "onedrive" || l.rfind("onedrive - ", 0) == 0 || l == "dropbox" || l == "google drive" || l == "icloud drive" ||
           l == "iclouddrive" || l == "box";
}

std::optional<LocationRisk> locationRisk(std::string_view path) {
    for (const auto& comp : pathComponents(path))
        if (isSyncFolderName(comp)) return LocationRisk{LocationRiskKind::SyncFolder, comp, "composer.location.sync_folder"};
    const bool unc = path.size() >= 2 && (path[0] == '\\' || path[0] == '/') && (path[1] == '\\' || path[1] == '/');
    if (unc) return LocationRisk{LocationRiskKind::NetworkShare, {}, "composer.location.network_share"};
    return std::nullopt;
}

}  // namespace mg
