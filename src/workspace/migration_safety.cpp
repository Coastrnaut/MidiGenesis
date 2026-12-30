// Migration safety (MG-352): schema classification, the mg.migration-backup/1 manifest, the safety copy folder name
// and its verification. See include/midigenesis/workspace/migration_safety.h and
// specs/352-mg-352-migration-safety/contracts/migration-safety.md.
#include "midigenesis/workspace/migration_safety.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/schema.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

using RM = Result<MigrationBackupManifest>;

bool lowerHex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// Folder names are plain: letters, digits and '-' only (no separators, no dots).
bool plainName(const std::string& s) {
    return !s.empty() && s.size() <= 96 && std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-';
    });
}

}  // namespace

Result<SchemaState> classifySchema(long long tableCount, int userVersion) {
    using R = Result<SchemaState>;
    if (tableCount < 0) return R::fail("ws.schema.version", "the table count cannot be negative");
    if (tableCount == 0) return SchemaState::Fresh;
    if (userVersion <= 0) return R::fail("ws.schema.version", "the workspace has tables but no schema version");
    if (userVersion > kSchemaVersion) return SchemaState::Newer;
    if (userVersion == kSchemaVersion) return SchemaState::Current;
    return SchemaState::Upgrade;
}

std::string olderFormatText(int schema) {
    return "older format (" + std::to_string(schema) + "; this program uses " + std::to_string(kSchemaVersion) +
           "); it is upgraded when you open it in the studio or change it, and a safety copy is made first";
}

std::string olderFormatChecked() { return "No damage found. Not checked yet: the history and the AI exchange log. Run validate after the upgrade."; }

Json olderFormatJson(int schema) {
    Json j = Json::object();
    j["schema"] = Json(schema);
    j["current"] = Json(kSchemaVersion);
    j["message"] = olderFormatText(schema) + ". " + olderFormatChecked();
    return j;
}

std::string migrationManifestToJson(const MigrationBackupManifest& m) {
    Json j = Json::object();
    j["schema"] = Json(kMigrationBackupSchema);
    j["id"] = Json(m.id);
    j["createdAt"] = Json(formatUtc(m.createdAt));
    j["fromVersion"] = Json(m.fromVersion);
    j["toVersion"] = Json(m.toVersion);
    j["file"] = Json(m.file);
    j["fileSha256"] = Json(m.fileSha256);
    j["fileBytes"] = Json(m.fileBytes);
    return j.dump(2) + "\n";
}

Result<MigrationBackupManifest> migrationManifestFromJson(std::string_view text) {
    if (text.size() > kMaxMigrationManifestBytes) return RM::fail("ws.migration.manifest", "the safety copy manifest is too large");
    auto j = Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return RM::fail("ws.migration.manifest", "the safety copy manifest is not a JSON object");
    const Json& o = j.value();
    if (!o["schema"].isString() || o["schema"].asString() != kMigrationBackupSchema)
        return RM::fail("ws.migration.manifest", "unknown safety copy manifest schema");
    if (!o["id"].isString() || !o["createdAt"].isString() || !o["fromVersion"].isInt() || !o["toVersion"].isInt() ||
        !o["file"].isString() || !o["fileSha256"].isString() || !o["fileBytes"].isInt())
        return RM::fail("ws.migration.manifest", "the safety copy manifest is incomplete");
    auto created = parseUtc(o["createdAt"].asString());
    if (!created.ok()) return RM::fail("ws.migration.manifest", "the safety copy manifest has an invalid time");
    MigrationBackupManifest m;
    m.id = o["id"].asString();
    m.createdAt = created.value();
    const auto from = o["fromVersion"].asInt();
    const auto to = o["toVersion"].asInt();
    const auto bytes = o["fileBytes"].asInt();
    m.file = o["file"].asString();
    m.fileSha256 = o["fileSha256"].asString();
    if (!plainName(m.id)) return RM::fail("ws.migration.manifest", "the safety copy id is not a plain folder name");
    if (from < 1 || to <= from || to > 1000000) return RM::fail("ws.migration.manifest", "the safety copy versions are out of range");
    if (m.file != kMigrationBackupDatabaseFile) return RM::fail("ws.migration.manifest", "the safety copy names an unexpected file");
    if (!lowerHex64(m.fileSha256)) return RM::fail("ws.migration.manifest", "the safety copy hash is not 64 lowercase hex digits");
    if (bytes <= 0) return RM::fail("ws.migration.manifest", "the safety copy size must be positive");
    m.fromVersion = static_cast<int>(from);
    m.toVersion = static_cast<int>(to);
    m.fileBytes = static_cast<std::uint64_t>(bytes);
    return m;
}

std::string migrationBackupFolderName(int fromVersion, int toVersion, UtcTime t, std::uint32_t random) {
    std::string stamp;
    for (char c : formatUtc(t))  // 2026-12-01T12:34:56.789Z -> 20261201T123456789Z
        if (c != '-' && c != ':' && c != '.') stamp.push_back(c);
    char suffix[16];
    std::snprintf(suffix, sizeof(suffix), "-%08x", static_cast<unsigned>(random));
    return "pre-v" + std::to_string(fromVersion) + "-to-v" + std::to_string(toVersion) + "-" + stamp + suffix;
}

namespace {

// The manifest of a published copy whose folder holds exactly the two parts and carries the manifest's id.
Result<MigrationBackupManifest> readPublishedCopy(const fs::path& dir) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec) || fs::is_symlink(dir, ec)) return RM::fail("ws.migration.missing", "the safety copy folder is missing");
    std::set<std::string> names;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->is_symlink(ec)) return RM::fail("ws.migration.missing", "the safety copy folder holds an entry that is not a plain file");
        names.insert(pathToUtf8(it->path().filename()));
    }
    if (ec) return RM::fail("ws.migration.missing", "the safety copy folder cannot be listed");
    const std::set<std::string> expected = {kMigrationBackupDatabaseFile, kMigrationBackupManifestFile};
    if (names != expected) return RM::fail("ws.migration.missing", "the safety copy folder must hold exactly the copy and its manifest");
    const fs::path manifestPath = dir / kMigrationBackupManifestFile;
    const auto size = fs::file_size(manifestPath, ec);
    if (ec) return RM::fail("ws.migration.missing", "the safety copy manifest is unreadable");
    if (size > kMaxMigrationManifestBytes) return RM::fail("ws.migration.manifest", "the safety copy manifest is too large");
    const auto text = platform::readLimited(manifestPath, kMaxMigrationManifestBytes);  // MG-5245: waits for a short hold
    if (!text.ok()) return RM::fail("ws.migration.missing", "the safety copy manifest is unreadable");
    auto m = migrationManifestFromJson(text.value());
    if (!m.ok()) return m.error();
    if (m.value().id != pathToUtf8(dir.filename())) return RM::fail("ws.migration.manifest", "the safety copy id does not match its folder");
    return m;
}

}  // namespace

Result<MigrationBackupManifest> verifyMigrationBackupFolder(const std::string& directory) {
    const fs::path dir = pathFromUtf8(directory);
    auto m = readPublishedCopy(dir);
    if (!m.ok()) return m;
    auto hashed = sha256File(pathToUtf8(dir / kMigrationBackupDatabaseFile));
    if (!hashed.ok()) return RM::fail("ws.migration.missing", "the safety copy file is unreadable");
    if (hashed.value().second != m.value().fileBytes || hashed.value().first != m.value().fileSha256)
        return RM::fail("ws.migration.hash", "the safety copy file does not match the size or hash in its manifest");
    return m;
}

Result<std::vector<MigrationCopyListing>> listMigrationCopies(const std::string& songFolder) {
    using R = Result<std::vector<MigrationCopyListing>>;
    std::vector<MigrationCopyListing> out;
    const fs::path root = pathFromUtf8(songFolder) / kMigrationBackupDirectoryName;
    std::error_code ec;
    if (!fs::exists(root, ec)) return out;
    fs::directory_iterator it(root, ec);
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        std::error_code entry;
        if (name.empty() || name.front() == '.' || !it->is_directory(entry)) continue;
        MigrationCopyListing l;
        l.directory = pathToUtf8(it->path());
        auto m = readPublishedCopy(it->path());
        if (!m.ok()) {
            l.problem = m.error();
        } else if (fs::file_size(it->path() / kMigrationBackupDatabaseFile, entry) != m->fileBytes || entry) {
            l.problem = Error{"ws.migration.hash", "the safety copy file does not have the size in its manifest"};
        } else {
            l.manifest = std::move(m).take();
        }
        out.push_back(std::move(l));
    }
    if (ec) return R::fail("ws.migration.missing", "the safety copies cannot be listed");
    // Newest first; copies without a readable date come last.
    std::sort(out.begin(), out.end(), [](const MigrationCopyListing& a, const MigrationCopyListing& b) {
        const auto ta = a.manifest ? a.manifest->createdAt.ms : -1, tb = b.manifest ? b.manifest->createdAt.ms : -1;
        return ta != tb ? ta > tb : a.directory > b.directory;
    });
    return out;
}

std::string describeMigrationCopies(const std::vector<MigrationCopyListing>& copies) {
    if (copies.empty()) return {};
    std::string out = copies.size() == 1 ? "1 copy" : std::to_string(copies.size()) + " copies";
    out += " from before a file upgrade kept";
    if (copies.front().manifest) {
        const std::string t = formatUtc(copies.front().manifest->createdAt);  // 2026-12-01T12:34:56.789Z
        out += " (newest " + t.substr(0, 10) + " " + t.substr(11, 5) + " UTC)";
    }
    return out + "; File > Restore Backup as New Workspace restores one.";
}

std::string songUpgradeLine(const MigrationBackupManifest& copy, const std::string& directory) {
    std::error_code ec;
    fs::path full = fs::absolute(pathFromUtf8(directory), ec);
    if (ec) full = pathFromUtf8(directory);
    return "note: this song's file was upgraded from version " + std::to_string(copy.fromVersion) + " to version " + std::to_string(copy.toVersion) +
           "; older versions of MidiGenesis can't open it any more. A copy from before the upgrade is in " +
           pathToUtf8(full.lexically_normal().make_preferred());
}

}  // namespace mg::ws
