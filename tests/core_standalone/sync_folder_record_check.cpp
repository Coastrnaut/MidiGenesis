// MG-1309 backlog.cap_0023.ac01_warn_project_synced_cloud_folder, Qt-free: the durability report of a song in a synced cloud
// folder lists sync_folder after network_location, on every class, and changes nothing else; its payload holds no path and no
// folder name; the payload of a local song is the one written before MG-1309. The names are the shared rule's (MG-1315).
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/song_location.h"
#include "midigenesis/workspace/durability.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

EffectiveModes modes(const char* journal) { return EffectiveModes{"3.53.0", journal, 2, true, false}; }

DurabilityReport report(const char* journal, bool readOnly, bool network, bool sync) {
    DurabilityRequest q;
    q.readOnly = readOnly;
    q.networkPath = network;
    q.syncFolder = sync;
    return assessDurability(modes(journal), q);
}
using Warnings = std::vector<std::string>;

bool synced(const char* path) {
    const auto risk = mg::locationRisk(path);
    return risk && risk->kind == mg::LocationRiskKind::SyncFolder;
}
}  // namespace

MG_TEST_MAIN(sync_folder_record_check) {
    for (const bool readOnly : {false, true})
        for (const char* journal : {"wal", "off"}) {  // "off" is refused for a writable open
            const auto plain = report(journal, readOnly, false, false);
            CHECK(plain.warnings.empty());
            CHECK((report(journal, readOnly, false, true).warnings == Warnings{"sync_folder"}));
            CHECK((report(journal, readOnly, true, false).warnings == Warnings{"network_location"}));
            const auto both = report(journal, readOnly, true, true);
            CHECK((both.warnings == Warnings{"network_location", "sync_folder"}));
            CHECK(both.cls == plain.cls && both.refusal.has_value() == plain.refusal.has_value());  // FR-005
        }
    const std::string local = "{\"actor\":\"system\",\"class\":\"durable\",\"engine\":\"3.53.0\",\"foreign_keys\":true,\"journal_mode\":\"wal\","
                              "\"synchronous\":2,\"warnings\":[";
    CHECK(durabilityEventPayload(report("wal", false, false, false)) == local + "]}");  // SC-003
    CHECK(durabilityEventPayload(report("wal", false, false, true)) == local + "\"sync_folder\"]}");

    // SC-001: 8 of 8 names, 0 of 4 look-alikes.
    for (const char* p : {"C:\\" "Users\\me\\OneDrive\\Songs\\a\\workspace.sqlite", "C:/" "Users/me/OneDrive - Contoso/a/workspace.sqlite", "/home/" "me/Dropbox/a/workspace.sqlite",
                          "C:\\Google Drive\\a\\workspace.sqlite", "C:\\iCloud Drive\\a\\workspace.sqlite", "C:\\iCloudDrive\\a\\workspace.sqlite",
                          "\\\\server\\Box\\a\\workspace.sqlite", "C:\\" "users\\me\\onedrive\\a\\workspace.sqlite"})
        CHECK(synced(p));
    for (const char* p : {"C:\\My Dropbox notes\\a\\workspace.sqlite", "C:\\Boxes\\a\\workspace.sqlite", "C:\\OneDriveX\\a\\workspace.sqlite", "C:\\Music\\a\\workspace.sqlite"})
        CHECK(!synced(p));
    std::printf("sync_folder_record_check: OK\n");
    return 0;
}
