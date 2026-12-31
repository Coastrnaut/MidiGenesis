// Qt-free migration safety check (MG-352): links only mg_core and runs in every preset including core-only.
// Covers the schema classification table, the mg.migration-backup/1 manifest (canonical round trip, every refusal), the
// folder name format, and the folder verification on real files (exact file set, size, SHA-256, bad manifest). The
// engine part (the safety copy written before a migration, failures and process kill inside the migration) is tested
// on real SQLite files by tests/workspace_qt/test_workspace_migration.cpp.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/schema.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

static_assert(std::string_view(kMigrationBackupDirectoryName) == "migration-backups");
static_assert(std::string_view(kMigrationBackupSchema) == "mg.migration-backup/1");
static_assert(kMaxMigrationManifestBytes == 65536);

int checkClassify() {
    CHECK(classifySchema(0, 0).value() == SchemaState::Fresh);
    CHECK(classifySchema(0, 3).value() == SchemaState::Fresh);
    CHECK(classifySchema(12, kSchemaVersion).value() == SchemaState::Current);
    CHECK(classifySchema(12, 1).value() == SchemaState::Upgrade);
    CHECK(classifySchema(12, kSchemaVersion - 1).value() == SchemaState::Upgrade);
    CHECK(classifySchema(12, kSchemaVersion + 1).value() == SchemaState::Newer);
    const auto zero = classifySchema(12, 0);
    CHECK(!zero.ok() && zero.error().code == "ws.schema.version");
    const auto neg = classifySchema(12, -4);
    CHECK(!neg.ok() && neg.error().code == "ws.schema.version");
    const auto badCount = classifySchema(-1, 1);
    CHECK(!badCount.ok() && badCount.error().code == "ws.schema.version");
    return 0;
}

MigrationBackupManifest sample() {
    MigrationBackupManifest m;
    m.id = migrationBackupFolderName(5, 6, UtcTime{1764590400123}, 0xabcdef01u);
    m.createdAt = UtcTime{1764590400123};
    m.fromVersion = 5;
    m.toVersion = 6;
    m.fileSha256 = std::string(64, 'a');
    m.fileBytes = 4096;
    return m;
}

bool refused(const std::string& text) {
    auto r = migrationManifestFromJson(text);
    return !r.ok() && r.error().code == "ws.migration.manifest";
}

std::string replaced(std::string s, const std::string& from, const std::string& to) {
    const auto at = s.find(from);
    if (at != std::string::npos) s.replace(at, from.size(), to);
    return s;
}

int checkManifest() {
    const auto m = sample();
    CHECK(m.id == "pre-v5-to-v6-20251201T120000123Z-abcdef01");
    const std::string json = migrationManifestToJson(m);
    auto back = migrationManifestFromJson(json);
    CHECK(back.ok());
    CHECK(back.value() == m);
    CHECK(migrationManifestToJson(back.value()) == json);  // canonical bytes
    CHECK(json.find("\"schema\": \"mg.migration-backup/1\"") != std::string::npos);
    // Refusals.
    CHECK(refused("not json"));
    CHECK(refused("[]"));
    CHECK(refused(replaced(json, "mg.migration-backup/1", "mg.migration-backup/2")));
    CHECK(refused(replaced(json, "\"fromVersion\": 5", "\"fromVersion\": 6")));   // not below toVersion
    CHECK(refused(replaced(json, "\"fromVersion\": 5", "\"fromVersion\": 0")));
    CHECK(refused(replaced(json, "\"fileBytes\": 4096", "\"fileBytes\": 0")));
    CHECK(refused(replaced(json, std::string(64, 'a'), std::string(64, 'A'))));  // uppercase hex
    CHECK(refused(replaced(json, std::string(64, 'a'), std::string(63, 'a'))));
    CHECK(refused(replaced(json, "\"file\": \"backup.sqlite\"", "\"file\": \"../x.sqlite\"")));
    CHECK(refused(replaced(json, "\"createdAt\": \"2025-12-01T12:00:00.123Z\"", "\"createdAt\": \"yesterday\"")));
    CHECK(refused(replaced(json, "\"id\": \"pre-v5", "\"id\": \"../pre-v5")));
    CHECK(refused(std::string(kMaxMigrationManifestBytes + 1, ' ')));
    return 0;
}

bool writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

int checkFolder() {
    std::mt19937 rng(std::random_device{}());
    const fs::path root = fs::temp_directory_path() / ("mg_migration_check_" + std::to_string(rng()));
    const mgtest::TempGuard tempGuard(root);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::error_code ec;
    fs::create_directories(root, ec);
    CHECK(!ec);
    const std::string data(5000, 'x');
    MigrationBackupManifest m = sample();
    m.fileSha256 = mg::sha256Hex(data);
    m.fileBytes = data.size();
    const fs::path dir = root / m.id;
    fs::create_directories(dir, ec);
    CHECK(writeFile(dir / kMigrationBackupDatabaseFile, data));
    CHECK(writeFile(dir / kMigrationBackupManifestFile, migrationManifestToJson(m)));
    const std::string d = mg::pathToUtf8(dir);
    auto ok = verifyMigrationBackupFolder(d);
    CHECK(ok.ok());
    CHECK(ok.value() == m);
    // An extra file.
    CHECK(writeFile(dir / "extra.txt", "x"));
    auto extra = verifyMigrationBackupFolder(d);
    CHECK(!extra.ok() && extra.error().code == "ws.migration.missing");
    fs::remove(dir / "extra.txt", ec);
    // Hash mismatch with the same size.
    std::string flipped = data;
    flipped[100] = 'y';
    CHECK(writeFile(dir / kMigrationBackupDatabaseFile, flipped));
    auto hash = verifyMigrationBackupFolder(d);
    CHECK(!hash.ok() && hash.error().code == "ws.migration.hash");
    // Size mismatch.
    CHECK(writeFile(dir / kMigrationBackupDatabaseFile, data + "z"));
    auto size = verifyMigrationBackupFolder(d);
    CHECK(!size.ok() && size.error().code == "ws.migration.hash");
    // Missing database file.
    fs::remove(dir / kMigrationBackupDatabaseFile, ec);
    auto missing = verifyMigrationBackupFolder(d);
    CHECK(!missing.ok() && missing.error().code == "ws.migration.missing");
    // Bad manifest.
    CHECK(writeFile(dir / kMigrationBackupDatabaseFile, data));
    CHECK(writeFile(dir / kMigrationBackupManifestFile, "{"));
    auto bad = verifyMigrationBackupFolder(d);
    CHECK(!bad.ok() && bad.error().code == "ws.migration.manifest");
    // No absolute path in any message.
    CHECK(bad.error().message.find(mg::pathToUtf8(root)) == std::string::npos);
    CHECK(hash.error().message.find(mg::pathToUtf8(root)) == std::string::npos);
    // Missing folder.
    auto none = verifyMigrationBackupFolder(mg::pathToUtf8(root / "absent"));
    CHECK(!none.ok() && none.error().code == "ws.migration.missing");
    fs::remove_all(root, ec);
    return 0;
}

// MG-5235: the line of a command that upgraded a song, with the full path of the copy.
int checkUpgradeLine() {
    MigrationBackupManifest m;
    m.fromVersion = 11;
    m.toVersion = 12;
    const fs::path copy = fs::current_path() / "song" / "migration-backups" / "pre-v11-to-v12-x";
    const std::string expected = "note: this song's file was upgraded from version 11 to version 12; older versions of MidiGenesis can't open it any "
                                 "more. A copy from before the upgrade is in " + mg::pathToUtf8(copy);
    CHECK(songUpgradeLine(m, mg::pathToUtf8(copy)) == expected);
    CHECK(songUpgradeLine(m, "song/migration-backups/pre-v11-to-v12-x") == expected);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_migration_safety_core_check) {
    if (checkClassify()) return 1;
    if (checkManifest()) return 1;
    if (checkFolder()) return 1;
    if (checkUpgradeLine()) return 1;
    std::puts("workspace_migration_safety_check: OK");
    return 0;
}
