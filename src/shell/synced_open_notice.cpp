#include "midigenesis/shell/synced_open_notice.h"

#include "midigenesis/core/platform.h"

namespace mg::shell {

std::string normalisedSongPath(std::string_view path) {
    std::string p(path);
    for (char& c : p)
        if (c == '\\') c = '/';
    while (p.size() > 1 && p.back() == '/') p.pop_back();
    if constexpr (platform::kWindows)
        for (char& c : p)
            if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return p;
}

Notice syncedOpenNotice(const composer::LocationRisk& risk, std::string_view songPath) {
    Notice n;
    n.key = "location:" + normalisedSongPath(songPath);
    n.severity = Severity::Warning;
    n.source = NoticeSource::Save;
    if (risk.kind == composer::LocationRiskKind::SyncFolder) {
        n.title = "Song kept in a synchronised folder";
        // The new-song location check's sentence (src/composer/quickstart.cpp, composer.location.sync_folder).
        n.happened = "'" + risk.name + "' is a synchronised folder: syncing a live song database can damage it; prefer a local folder and archive export.";
    } else {
        n.title = "Song kept on a network share";
        n.happened = "This is a network share: the live song database is safest on a local disk; use archive export to move songs.";
    }
    n.safe = "To move, back up or share this song, use File > " + std::string(kExportArchiveLabel) + "; keep the live song on a local disk.";
    n.actions = {{std::string(kExportArchiveActionId), std::string(kExportArchiveLabel)}};
    n.count = 1;
    return n;
}

std::optional<Notice> SyncedOpenNotices::onOpened(std::string_view path, bool isWorkspace) {
    if (!isWorkspace || path.empty()) return std::nullopt;
    const auto risk = composer::locationRisk(path);
    if (!risk) return std::nullopt;
    const std::string key = normalisedSongPath(path);
    if (!warned_.insert(key).second) return std::nullopt;
    return syncedOpenNotice(*risk, path);
}

}  // namespace mg::shell
