// Qt-free portable archive check (MG-353): links only mg_core and runs in every preset including core-only.
// Covers the container (CRC-32 known vector; round trip with an empty, small and 3 MiB entry; existing target refused;
// truncated file and missing end record refused; a local header that disagrees with its central record reported;
// overlapping entries and too many entries refused; a flipped data byte detected while extracting with no file left),
// the mg.archive/1 manifest (canonical round trip and refusals) and exportArchive on a store without a snapshot format
// (refused, nothing left). Real SQLite exports are tested by tests/workspace_qt/test_workspace_archive.cpp.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

static_assert(std::string_view(kArchiveManifestSchema) == "mg.archive/1");
static_assert(std::string_view(kArchiveExtension) == ".mgarchive");
static_assert(kMaxArchiveAssets == 64 && kMaxAssetNameBytes == 100 && kMaxLicenceBytes == 300);

fs::path g_dir;
std::string u8(const fs::path& p) { return mg::pathToUtf8(p); }

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
void writeAll(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(s.data(), static_cast<std::streamsize>(s.size()));
}
std::uint32_t le32(const std::string& s, std::size_t at) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(s[at])) | (static_cast<std::uint32_t>(static_cast<unsigned char>(s[at + 1])) << 8) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(s[at + 2])) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(s[at + 3])) << 24);
}
void put32(std::string& s, std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) s[at + static_cast<std::size_t>(i)] = static_cast<char>((v >> (8 * i)) & 0xff);
}

int checkCrc() {
    const std::string v = "123456789";
    CHECK(crc32Update(0, reinterpret_cast<const unsigned char*>(v.data()), v.size()) == 0xcbf43926u);
    // Incremental equals one-shot.
    const auto a = crc32Update(0, reinterpret_cast<const unsigned char*>(v.data()), 4);
    CHECK(crc32Update(a, reinterpret_cast<const unsigned char*>(v.data()) + 4, 5) == 0xcbf43926u);
    CHECK(crc32Update(0, nullptr, 0) == 0);
    return 0;
}

int checkContainer() {
    std::string big(3u << 20, '\0');
    for (std::size_t i = 0; i < big.size(); ++i) big[i] = static_cast<char>((i * 131u + 7u) & 0xff);
    const fs::path bigFile = g_dir / "big.bin";
    writeAll(bigFile, big);
    const fs::path zip = g_dir / "round.mgarchive";
    CHECK(writeContainer(u8(zip), {{"empty.txt", "", ""}, {"dir/small.json", "", "{\"a\":1}"}, {"dir/big.bin", u8(bigFile), ""}}).ok());
    // Never overwrite.
    const auto again = writeContainer(u8(zip), {{"x", "", "y"}});
    CHECK(!again.ok() && again.error().code == "ws.archive.exists");
    auto dir = readContainerDirectory(u8(zip));
    CHECK(dir.ok());
    const auto entries = dir.value();
    CHECK(entries.size() == 3);
    CHECK(entries[0].name == "empty.txt" && entries[0].uncompressedSize == 0);
    CHECK(entries[1].name == "dir/small.json" && entries[2].name == "dir/big.bin");
    for (const auto& e : entries) {
        CHECK(e.method == 0 && e.flags == 0x0800 && e.localMatchesCentral);
        CHECK(e.compressedSize == e.uncompressedSize && e.externalAttributes == 0);
    }
    auto small = readContainerEntry(u8(zip), entries[1], 1024);
    CHECK(small.ok() && small.value() == "{\"a\":1}");
    auto tooSmall = readContainerEntry(u8(zip), entries[2], 1024);
    CHECK(!tooSmall.ok() && tooSmall.error().code == "ws.archive.limit");
    const fs::path out = g_dir / "big.out";
    CHECK(extractContainerEntry(u8(zip), entries[2], u8(out)).ok());
    CHECK(readAll(out) == big);
    const auto exists = extractContainerEntry(u8(zip), entries[2], u8(out));
    CHECK(!exists.ok() && exists.error().code == "ws.archive.exists");
    // Deterministic bytes: the same input gives the same file.
    const fs::path zip2 = g_dir / "round2.mgarchive";
    CHECK(writeContainer(u8(zip2), {{"empty.txt", "", ""}, {"dir/small.json", "", "{\"a\":1}"}, {"dir/big.bin", u8(bigFile), ""}}).ok());
    CHECK(readAll(zip) == readAll(zip2));

    const std::string bytes = readAll(zip);
    // A flipped data byte: detected while extracting; nothing left behind.
    {
        std::string bad = bytes;
        bad[static_cast<std::size_t>(entries[2].dataOffset) + 1000] ^= 0x01;
        const fs::path p = g_dir / "flip.mgarchive";
        writeAll(p, bad);
        auto d = readContainerDirectory(u8(p));
        CHECK(d.ok());
        const fs::path t = g_dir / "flip.out";
        const auto r = extractContainerEntry(u8(p), d.value()[2], u8(t));
        CHECK(!r.ok() && r.error().code == "ws.archive.crc");
        CHECK(!fs::exists(t));
    }
    // Truncated and missing end record.
    {
        const fs::path p = g_dir / "trunc.mgarchive";
        writeAll(p, bytes.substr(0, bytes.size() - 10));
        auto d = readContainerDirectory(u8(p));
        CHECK(!d.ok() && d.error().code == "ws.archive.format");
        writeAll(p, "not an archive at all, just some text that is long enough");
        auto d2 = readContainerDirectory(u8(p));
        CHECK(!d2.ok() && d2.error().code == "ws.archive.format");
    }
    // Local header disagreeing with the central record (CRC field of the first local header).
    {
        std::string bad = bytes;
        put32(bad, 14, le32(bad, 14) ^ 0x1u);
        const fs::path p = g_dir / "local.mgarchive";
        writeAll(p, bad);
        auto d = readContainerDirectory(u8(p));
        CHECK(d.ok());
        CHECK(!d.value()[0].localMatchesCentral && d.value()[1].localMatchesCentral);
    }
    // Overlapping entries: the second central record points at the first entry's local header.
    {
        std::string bad = bytes;
        const std::size_t eocd = bad.size() - 22;
        const std::size_t cd = le32(bad, eocd + 16);
        const std::size_t second = cd + 46 + entries[0].name.size();
        put32(bad, second + 42, 0);
        const fs::path p = g_dir / "overlap.mgarchive";
        writeAll(p, bad);
        auto d = readContainerDirectory(u8(p));
        CHECK(!d.ok() && d.error().code == "ws.archive.format");
    }
    // Too many entries.
    {
        ContainerLimits limits;
        limits.maxEntries = 2;
        auto d = readContainerDirectory(u8(zip), limits);
        CHECK(!d.ok() && d.error().code == "ws.archive.limit");
    }
    return 0;
}

ArchiveManifest sampleManifest() {
    ArchiveManifest m;
    m.archiveId = "20261201T120000123Z-0a0b0c0d";
    m.createdAt = UtcTime{1764590400123};
    m.workspaceId = "wsp_0123456789abcdef0123456789abcdef0123";
    m.schemaVersion = 6;
    m.entries = {{"assets/a.wav", std::string(64, 'c'), 10}, {"backup/backup.sqlite", std::string(64, 'a'), 4096},
                 {"backup/manifest.json", std::string(64, 'b'), 900}};
    m.assets = {{"a.wav", "Recorded by me; all rights held by the musician."}};
    return m;
}

bool manifestRefused(const std::string& text) {
    auto r = archiveManifestFromJson(text);
    return !r.ok() && r.error().code == "ws.archive.manifest";
}

std::string replaced(std::string s, const std::string& from, const std::string& to) {
    const auto at = s.find(from);
    if (at != std::string::npos) s.replace(at, from.size(), to);
    return s;
}

int checkManifest() {
    const auto m = sampleManifest();
    const std::string json = archiveManifestToJson(m);
    auto back = archiveManifestFromJson(json);
    CHECK(back.ok());
    CHECK(back.value() == m);
    CHECK(archiveManifestToJson(back.value()) == json);
    CHECK(json.find("\"transcripts\": \"excluded\"") != std::string::npos);
    CHECK(manifestRefused("{"));
    const auto later = archiveManifestFromJson(replaced(json, "mg.archive/1", "mg.archive/9"));
    CHECK(!later.ok() && later.error().code == "ws.archive.version");  // too new is not damage (MG-2645)
    CHECK(manifestRefused(replaced(json, "mg.archive/1", "other/9")));
    CHECK(manifestRefused(replaced(json, std::string(64, 'a'), std::string(64, 'A'))));
    CHECK(manifestRefused(replaced(json, "\"transcripts\": \"excluded\"", "\"transcripts\": \"plaintext\"")));
    CHECK(manifestRefused(replaced(json, "Recorded by me; all rights held by the musician.", "")));
    CHECK(manifestRefused(replaced(json, "Recorded by me; all rights held by the musician.", std::string(301, 'x'))));
    CHECK(manifestRefused(replaced(json, "\"name\": \"assets/a.wav\"", "\"name\": \"assets/b.wav\"")));  // asset without entry
    CHECK(manifestRefused(std::string(kMaxArchiveManifestBytes + 1, ' ')));
    return 0;
}

int checkExportUnsupportedStore() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    CHECK(svc.ok());
    const fs::path target = g_dir / "memory.mgarchive";
    ArchiveRequest req;
    req.target = u8(target);
    const StoreOpener opener = [](const std::string&, bool) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
        return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("test.opener", "no file stores in this check");
    };
    auto r = exportArchive(store, req, opener);
    if (r.ok() || r.error().code != "ws.store.not_supported") std::fprintf(stderr, "export: %s\n", r.ok() ? "ok" : r.error().code.c_str());
    CHECK(!r.ok() && r.error().code == "ws.store.not_supported");
    CHECK(r.error().message.find(u8(g_dir)) == std::string::npos);
    // Nothing left in the folder except the files of the other checks.
    for (const auto& e : fs::directory_iterator(g_dir)) {
        const std::string n = u8(e.path().filename());
        CHECK(n.rfind(".mgarchive-staging-", 0) != 0 && n.find(".partial-") == std::string::npos && n != "memory.mgarchive");
    }
    // Target rules come first.
    ArchiveRequest bad = req;
    bad.target = u8(g_dir / "song.zip");
    auto ext = exportArchive(store, bad, opener);
    CHECK(!ext.ok() && ext.error().code == "ws.archive.target");
    bad.target = u8(g_dir / "missing-folder" / "x.mgarchive");
    auto folder = exportArchive(store, bad, opener);
    CHECK(!folder.ok() && folder.error().code == "ws.archive.target");
    bad.target = u8(g_dir / "round.mgarchive");
    auto exists = exportArchive(store, bad, opener);
    CHECK(!exists.ok() && exists.error().code == "ws.archive.exists");
    // MG-1282: with `replace` an export that fails after the target rules leaves the existing archive as it was; a
    // folder of that name is never replaced.
    const auto before = mg::sha256File(u8(g_dir / "round.mgarchive"));
    CHECK(before.ok());
    ArchiveRequest over = bad;
    over.replace = true;
    auto failed = exportArchive(store, over, opener);
    CHECK(!failed.ok() && failed.error().code == "ws.store.not_supported");
    const auto after = mg::sha256File(u8(g_dir / "round.mgarchive"));
    CHECK(after.ok() && after.value() == before.value());
    fs::create_directories(g_dir / "folder.mgarchive");
    over.target = u8(g_dir / "folder.mgarchive");
    auto taken = exportArchive(store, over, opener);
    CHECK(!taken.ok() && taken.error().code == "ws.archive.exists" && fs::is_directory(g_dir / "folder.mgarchive"));
    ArchiveRequest prot = req;
    prot.transcripts = ArchiveTranscripts::KeepProtected;
    // MG-355: "keep protected" is accepted as a policy; on this store it fails later, at the snapshot.
    auto p = exportArchive(store, prot, opener);
    CHECK(!p.ok() && p.error().code == "ws.store.not_supported");
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_archive_core_check) {
    std::mt19937 rng(std::random_device{}());
    g_dir = fs::temp_directory_path() / ("mg_archive_check_" + std::to_string(rng()));
    const mgtest::TempGuard tempGuard(g_dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(g_dir);
    int rc = checkCrc();
    if (!rc) rc = checkContainer();
    if (!rc) rc = checkManifest();
    if (!rc) rc = checkExportUnsupportedStore();
    std::error_code ec;
    fs::remove_all(g_dir, ec);
    if (rc) return rc;
    std::puts("workspace_archive_check: OK");
    return 0;
}
