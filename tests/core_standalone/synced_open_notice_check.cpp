// MG-1315 backlog.cap_0029.ac01_warn_project_synced_cloud_folder (Qt-free, links only mg_core).
// Opening song workspaces kept in synchronised folders or on a network share gives one Warning notice per song per studio
// session, naming the place and File > Export Portable Archive...; the same song opened again (other separators, a trailing
// separator, other case on Windows) gives none; a local folder, a folder that only contains a sync word, and a classic
// .mgproj file give none; a new session warns again; the place is judged by the new-song location check's own rules.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/shell/synced_open_notice.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

namespace {
// A planted tracker that warns on every open (the defect SC-003 rejects).
struct WarnsEveryOpen {
    std::optional<Notice> onOpened(std::string_view path, bool isWorkspace) {
        if (!isWorkspace) return std::nullopt;
        const auto risk = composer::locationRisk(path);
        if (!risk) return std::nullopt;
        return syncedOpenNotice(*risk, path);
    }
};
// The studio's rule for SC-001: per song key, the notice is posted once (repeat count 1).
template <class Tracker>
int postsFor(Tracker& t, const std::vector<std::pair<std::string, bool>>& opens, std::vector<Notice>& out) {
    int n = 0;
    for (const auto& [p, ws] : opens)
        if (auto notice = t.onOpened(p, ws)) {
            out.push_back(*notice);
            ++n;
        }
    return n;
}
bool namesExportAction(const Notice& n) {
    return n.safe.find("File > Export Portable Archive...") != std::string::npos && n.actions.size() == 1 &&
           n.actions[0].id == "exportArchive" && n.actions[0].label == "Export Portable Archive..." &&
           n.safe.find("local disk") != std::string::npos;
}
}  // namespace

MG_TEST_MAIN(synced_open_notice_check) {
    const std::string tmp = platform::kWindows ? "C:\\planted\\tmp" : "/planted/tmp";
    const char sep = platform::kWindows ? '\\' : '/';
    const std::string a = tmp + sep + "OneDrive" + sep + "Songs" + sep + "A";
    const std::string aSlash = "C:/planted/tmp/OneDrive/Songs/A/";
    const std::string aCase = "c:\\PLANTED\\tmp\\onedrive\\songs\\a\\";
    const std::string b = tmp + sep + "Dropbox" + sep + "B";
    const std::string c = tmp + sep + "Local" + sep + "C";
    const std::string d = "\\\\server\\share\\D";
    const std::string e = tmp + sep + "MyDropboxIdeas" + sep + "E";
    const std::string classic = tmp + sep + "OneDrive" + sep + "old.mgproj";

    SyncedOpenNotices session;
    std::vector<Notice> posted;
    std::vector<std::pair<std::string, bool>> opens = {{a, true}, {a, true}, {b, true}};
    if constexpr (platform::kWindows) {
        opens.push_back({aSlash, true});
        opens.push_back({aCase, true});
    }
    CHECK(postsFor(session, opens, posted) == 2);  // SC-001: A once, B once
    CHECK(posted[0].severity == Severity::Warning && posted[0].source == NoticeSource::Save && posted[0].count == 1);
    CHECK(posted[0].key.rfind("location:", 0) == 0 && posted[0].key != posted[1].key);
    CHECK(posted[0].happened.find("'OneDrive' is a synchronised folder") != std::string::npos);
    CHECK(posted[1].happened.find("'Dropbox' is a synchronised folder") != std::string::npos);
    for (const auto& n : posted) CHECK(namesExportAction(n));  // SC-002
    // SC-004 and FR-006: local folders, a word inside a name, and a classic file give nothing.
    CHECK(!session.onOpened(c, true));
    CHECK(!session.onOpened(e, true));
    CHECK(!session.onOpened(classic, false));
    CHECK(!session.onOpened("", true));
    // A network share names the share.
    const auto share = session.onOpened(d, true);
    CHECK(share && share->title == "Song kept on a network share" && share->happened.find("network share") != std::string::npos);
    CHECK(namesExportAction(*share));
    CHECK(!session.onOpened(d, true));
    CHECK(session.warnedCount() == 3);
    // FR-008: a new session (a new studio) warns again.
    SyncedOpenNotices next;
    CHECK(next.onOpened(a, true).has_value());
    // SC-003: the planted tracker that warns on every open is rejected by the same rule.
    WarnsEveryOpen planted;
    std::vector<Notice> plantedPosts;
    const int plantedCount = postsFor(planted, {{a, true}, {a, true}, {b, true}}, plantedPosts);
    const bool plantedRejected = plantedCount != 2;
    CHECK(plantedRejected);
    // FR-005: the same rules as the new-song location check (its warnings for the same parents).
    auto sameRule = [](const std::string& parent, const char* code) {
        const auto check = composer::checkLocation(parent, "Song", {});
        bool warned = false;
        for (const auto& w : check.warnings) warned = warned || w.code == code;
        const auto risk = composer::locationRisk(parent);
        return warned == (risk && risk->code == code);
    };
    CHECK(sameRule(tmp + sep + "OneDrive", "composer.location.sync_folder"));
    CHECK(sameRule(tmp + sep + "Dropbox", "composer.location.sync_folder"));
    CHECK(sameRule(tmp + sep + "Local", "composer.location.sync_folder"));
    CHECK(sameRule(tmp + sep + "MyDropboxIdeas", "composer.location.sync_folder"));
    if constexpr (platform::kWindows) CHECK(sameRule("\\\\server\\share", "composer.location.network_share"));
    std::printf("synced_open_notice_check: OK (2 synced songs warned once each, 1 share, 0 local or classic, planted every-open tracker rejected)\n");
    return 0;
}
