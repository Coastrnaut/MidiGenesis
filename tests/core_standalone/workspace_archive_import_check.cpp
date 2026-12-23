// Qt-free archive import check (MG-354): links only mg_core and runs in every preset including core-only.
// Hostile archives are made by a test-only raw writer below (explicit names, data, method, flags, host and attributes,
// declared sizes); no hostile file is committed. Covers the entry-name rule table and one refusal per hostile case
// (traversal in several spellings, absolute and drive paths, backslashes, device names, trailing dots and spaces, empty
// and dot components, folder entries, symbolic links and other special files, exact and case duplicates, encryption,
// data descriptors, compression, bombs by declared ratio, stored size mismatch, oversize asset and too many entries under
// tight limits, unknown entries, manifest not first, manifest not JSON, manifest listing differing from the archive,
// overlapping entries, local header mismatch, truncation). After every refusal: no target folder, no staging folder and
// no file named evil or x anywhere in the test folder or its parent. Real exports and imports are tested by
// tests/workspace_qt/test_workspace_archive_import.cpp.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/archive_import.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

static_assert(std::string_view(kArchiveImportedEventKind) == "archive.imported");

fs::path g_root;  // <temp>/mg_import_check_N/inner (the parent is scanned too)
std::string u8(const fs::path& p) { return mg::pathToUtf8(p); }

struct Raw {
    std::string name, data;
    std::uint16_t method = 0, flags = 0x0800, madeBy = 20;
    std::uint32_t external = 0;
    std::int64_t declaredUncompressed = -1;  // -1: data size
    std::int64_t localNameOverride = -1;     // >=0: local header gets a different name length (mismatch)
    bool badLocalCrc = false;
};

void p16(std::string& o, std::uint32_t v) {
    o.push_back(static_cast<char>(v & 0xff));
    o.push_back(static_cast<char>((v >> 8) & 0xff));
}
void p32(std::string& o, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) o.push_back(static_cast<char>((v >> (8 * i)) & 0xff));
}

std::string craft(const std::vector<Raw>& entries, std::int64_t overlapSecondAt = -1) {
    std::string out, cd;
    std::vector<std::uint32_t> offsets;
    for (const auto& e : entries) {
        offsets.push_back(static_cast<std::uint32_t>(out.size()));
        const auto crc = crc32Update(0, reinterpret_cast<const unsigned char*>(e.data.data()), e.data.size());
        const auto usize = e.declaredUncompressed < 0 ? e.data.size() : static_cast<std::size_t>(e.declaredUncompressed);
        p32(out, 0x04034b50u);
        p16(out, 20);
        p16(out, e.flags);
        p16(out, e.method);
        p16(out, 0);
        p16(out, 0x21);
        p32(out, e.badLocalCrc ? crc ^ 1u : crc);
        p32(out, static_cast<std::uint32_t>(e.data.size()));
        p32(out, static_cast<std::uint32_t>(usize));
        p16(out, static_cast<std::uint32_t>(e.name.size()));
        p16(out, 0);
        out += e.name;
        out += e.data;
    }
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        const auto crc = crc32Update(0, reinterpret_cast<const unsigned char*>(e.data.data()), e.data.size());
        const auto usize = e.declaredUncompressed < 0 ? e.data.size() : static_cast<std::size_t>(e.declaredUncompressed);
        p32(cd, 0x02014b50u);
        p16(cd, e.madeBy);
        p16(cd, 20);
        p16(cd, e.flags);
        p16(cd, e.method);
        p16(cd, 0);
        p16(cd, 0x21);
        p32(cd, crc);
        p32(cd, static_cast<std::uint32_t>(e.data.size()));
        p32(cd, static_cast<std::uint32_t>(usize));
        p16(cd, static_cast<std::uint32_t>(e.name.size()));
        p16(cd, 0);
        p16(cd, 0);
        p16(cd, 0);
        p16(cd, 0);
        p32(cd, e.external);
        p32(cd, (overlapSecondAt >= 0 && i == 1) ? static_cast<std::uint32_t>(overlapSecondAt) : offsets[i]);
        cd += e.name;
    }
    const auto cdOffset = static_cast<std::uint32_t>(out.size());
    out += cd;
    p32(out, 0x06054b50u);
    p16(out, 0);
    p16(out, 0);
    p16(out, static_cast<std::uint32_t>(entries.size()));
    p16(out, static_cast<std::uint32_t>(entries.size()));
    p32(out, static_cast<std::uint32_t>(cd.size()));
    p32(out, cdOffset);
    p16(out, 0);
    return out;
}

std::string sha(const std::string& s) { return mg::sha256Hex(s); }

// A manifest that lists `listed` (name, data) exactly, transcripts excluded.
std::string manifestFor(const std::vector<std::pair<std::string, std::string>>& listed,
                        const std::vector<std::pair<std::string, std::string>>& assets = {}) {
    ArchiveManifest m;
    m.archiveId = "20261201T120000000Z-00000001";
    m.createdAt = UtcTime{1764590400000};
    m.workspaceId = "wsp_0123456789abcdef0123456789abcdef0123";
    m.schemaVersion = 1;
    for (const auto& [n, d] : listed) m.entries.push_back({n, sha(d), d.size()});
    std::sort(m.entries.begin(), m.entries.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    m.assets = assets;
    return archiveManifestToJson(m);
}

const std::string kBm = "{\"backup\":1}";
const std::string kDb = std::string(4096, 'd');

// A structurally valid archive plus `extra` entries listed in the manifest.
std::vector<Raw> validWith(const std::vector<Raw>& extra, bool listExtra = true) {
    std::vector<std::pair<std::string, std::string>> listed = {{"backup/manifest.json", kBm}, {"backup/backup.sqlite", kDb}};
    std::vector<std::pair<std::string, std::string>> assets;
    if (listExtra)
        for (const auto& e : extra) {
            listed.emplace_back(e.name, e.data);
            if (e.name.rfind("assets/", 0) == 0) assets.emplace_back(e.name.substr(7), "mine");
        }
    std::vector<Raw> out = {{"mgarchive.json", manifestFor(listed, assets)}, {"backup/manifest.json", kBm}, {"backup/backup.sqlite", kDb}};
    out.insert(out.end(), extra.begin(), extra.end());
    return out;
}

bool leftovers() {
    std::error_code ec;
    for (const fs::path& dir : {g_root, g_root.parent_path()}) {
        for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = u8(it->path().filename());
            if (n == "evil" || n == "x" || n == "target" || n.rfind(".importing-", 0) == 0) {
                std::fprintf(stderr, "leftover: %s\n", n.c_str());
                return true;
            }
        }
    }
    return false;
}

int expectRefused(const std::string& label, const std::string& bytes, const char* code, const ImportLimits& limits = {}, const char* says = "") {
    const fs::path file = g_root / "case.mgarchive";
    {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    const StoreOpener opener = [](const std::string&, bool) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
        return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("test.opener", "never reached for hostile archives");
    };
    auto r = importArchiveAsNewWorkspace(u8(file), u8(g_root / "target"), "song.db", opener, limits);
    if (r.ok() || r.error().code != code) {
        std::fprintf(stderr, "case %s: expected %s, got %s (%s)\n", label.c_str(), code, r.ok() ? "ok" : r.error().code.c_str(),
                     r.ok() ? "" : r.error().message.c_str());
        return 1;
    }
    if (r.error().message.find(says) == std::string::npos) {
        std::fprintf(stderr, "case %s: the message lacks '%s': %s\n", label.c_str(), says, r.error().message.c_str());
        return 1;
    }
    if (r.error().message.find(u8(g_root)) != std::string::npos) {
        std::fprintf(stderr, "case %s: path in message\n", label.c_str());
        return 1;
    }
    if (leftovers()) {
        std::fprintf(stderr, "case %s: something was written\n", label.c_str());
        return 1;
    }
    std::error_code ec;
    fs::remove(file, ec);
    return 0;
}

int checkNames() {
    for (const char* ok : {"mgarchive.json", "backup/backup.sqlite", "assets/a.wav", "assets/.x", "assets/a b.txt", "assets/\xc3\xa9t\xc3\xa9.wav",
                           "assets/console.txt", "assets/com10.txt"})
        CHECK(validateArchiveEntryName(ok).ok());
    for (const char* bad : {"", "../evil", "assets/../../evil", "/abs", "C:/x", "c:x", "assets\\..\\x", "assets/CON", "assets/nul.txt",
                            "assets/Lpt1", "assets/a.", "assets/a ", "assets//x", "./x", "assets/", "a\x01" "b", "assets/a|b", "assets/a*",
                            "assets/\xff\xfe", "assets/\xc3"}) {
        auto s = validateArchiveEntryName(bad);
        if (s.ok() || s.error().code != "ws.archive.path") {
            std::fprintf(stderr, "name accepted: %s\n", bad);
            return 1;
        }
    }
    CHECK(!validateArchiveEntryName(std::string(241, 'a')).ok());
    CHECK(!validateArchiveEntryName("assets/COM\xc2\xb9").ok());
    return 0;
}

int checkHostile() {
    int rc = 0;
    const auto run = [&](const std::string& label, const std::vector<Raw>& e, const char* code, const ImportLimits& l = {}) {
        if (!rc) rc = expectRefused(label, craft(e), code, l);
    };
    for (const char* name : {"../evil", "assets/../../evil", "/evil", "C:/evil", "assets\\..\\evil", "assets/CON", "assets/nul.txt",
                             "assets/evil.", "assets/evil ", "assets//evil", "./evil"})
        run(std::string("path ") + name, validWith({{name, "boom"}}), "ws.archive.path");
    {
        Raw folder{"assets/x/", ""};
        run("folder entry", validWith({folder}), "ws.archive.path");
        Raw dosDir{"assets/x", ""};
        dosDir.external = 0x10;
        run("dos directory attribute", validWith({dosDir}), "ws.archive.path");
        Raw link{"assets/x", "../../evil"};
        link.madeBy = (3 << 8) | 20;
        link.external = 0xA1FFu << 16;
        run("unix symlink", validWith({link}), "ws.archive.link");
        Raw fifo{"assets/x", ""};
        fifo.madeBy = (3 << 8) | 20;
        fifo.external = 0x11A4u << 16;
        run("unix fifo", validWith({fifo}), "ws.archive.link");
        Raw unixDir{"assets/x", ""};
        unixDir.madeBy = (3 << 8) | 20;
        unixDir.external = 0x41EDu << 16;
        run("unix directory", validWith({unixDir}), "ws.archive.path");
    }
    run("duplicate", validWith({{"assets/a.wav", "1"}, {"assets/a.wav", "2"}}, false), "ws.archive.duplicate");
    run("duplicate by case", validWith({{"assets/a.wav", "1"}, {"ASSETS/A.WAV", "2"}}, false), "ws.archive.duplicate");
    {
        Raw enc{"assets/x", "secret"};
        enc.flags = 0x0801;
        run("encrypted", validWith({enc}), "ws.archive.method");
        Raw dd{"assets/x", "data"};
        dd.flags = 0x0808;
        run("data descriptor", validWith({dd}), "ws.archive.method");
        // MG-3851: DEFLATE (method 8) is imported now (its streams are checked in core.archive_deflate_planted and
        // test_workspace_archive_compact); every other method is still refused, for example bzip2 (method 12).
        Raw bzip2{"assets/x", std::string(100, 'z')};
        bzip2.method = 12;
        bzip2.declaredUncompressed = 300;
        run("bzip2", validWith({bzip2}, false), "ws.archive.method");
        // MG-4283: the message names both kinds of entries that are imported.
        if (!rc) rc = expectRefused("bzip2 message", craft(validWith({bzip2}, false)), "ws.archive.method", {}, "only stored and DEFLATE entries are imported");
        Raw bomb{"assets/x", std::string(1024, 'z')};
        bomb.method = 8;
        bomb.declaredUncompressed = 1024ll * 1024 * 1024;
        run("bomb ratio", validWith({bomb}, false), "ws.archive.ratio");
        Raw zero{"assets/x", ""};
        zero.declaredUncompressed = 5000;
        run("compressed 0 with data", validWith({zero}, false), "ws.archive.ratio");
        Raw mismatch{"assets/x", std::string(100, 'z')};
        mismatch.declaredUncompressed = 150;
        run("stored size mismatch", validWith({mismatch}, false), "ws.archive.ratio");
    }
    {
        ImportLimits tight;
        tight.maxAssetBytes = 10;
        run("oversize asset", validWith({{"assets/big.bin", std::string(11, 'b')}}), "ws.archive.limit", tight);
        ImportLimits few;
        few.maxEntries = 3;
        run("too many entries", validWith({{"assets/a.bin", "a"}}), "ws.archive.limit", few);
    }
    run("unknown entry", validWith({{"notes/readme.txt", "hi"}}), "ws.archive.entries");
    run("asset without plain name", validWith({{"assets/sub/x.bin", "hi"}}), "ws.archive.entries");
    {
        auto e = validWith({});
        std::swap(e[0], e[1]);
        run("manifest not first", e, "ws.archive.entries");
        auto j = validWith({});
        j[0].data = "{ not json";
        run("manifest not json", j, "ws.archive.manifest");
        auto h = validWith({{"assets/a.bin", "aaa"}});
        h.back().data = "bbb";  // same size, listed hash of "aaa": passes gates 1-2, refused while extracting
        if (!rc) rc = expectRefused("asset hash differs", craft(h), "ws.archive.hash");  // refused while extracting into staging
        auto missing = validWith({{"assets/a.bin", "aaa"}}, false);
        run("entry not listed", missing, "ws.archive.entries");
        auto size = validWith({{"assets/a.bin", "aaa"}});
        size.back().data = "aaaa";
        run("size differs from manifest", size, "ws.archive.manifest");
    }
    {
        auto e = validWith({});
        if (!rc) rc = expectRefused("overlapping entries", craft(e, 0), "ws.archive.format");
        auto l = validWith({});
        l[2].badLocalCrc = true;
        run("local header mismatch", l, "ws.archive.format");
        const std::string whole = craft(validWith({}));
        if (!rc) rc = expectRefused("truncated", whole.substr(0, whole.size() - 30), "ws.archive.format");
    }
    // Target rules.
    {
        fs::create_directories(g_root / "target");
        const std::string ok = craft(validWith({}));
        if (!rc) {
            const fs::path file = g_root / "t.mgarchive";
            std::ofstream(file, std::ios::binary).write(ok.data(), static_cast<std::streamsize>(ok.size()));
            auto r = importArchiveAsNewWorkspace(u8(file), u8(g_root / "target"), "song.db", StoreOpener());
            if (r.ok() || r.error().code != "ws.import.exists") rc = 1;
            auto r2 = importArchiveAsNewWorkspace(u8(file), u8(g_root / "missing" / "target"), "song.db", StoreOpener());
            if (r2.ok() || r2.error().code != "ws.import.target") rc = 1;
            std::error_code ec;
            fs::remove(file, ec);
        }
        std::error_code ec;
        fs::remove(g_root / "target", ec);
    }
    return rc;
}

// MG-4283: the two functions that read one entry name both kinds of entries they can read, and write nothing.
int checkReaders() {
    ContainerEntry entry;
    entry.name = "assets/x";
    entry.method = 12;  // bzip2
    entry.compressedSize = entry.uncompressedSize = 4;
    const fs::path target = g_root / "extracted";
    const auto extracted = extractContainerEntry(u8(g_root / "archive"), entry, u8(target));
    const auto read = readContainerEntry(u8(g_root / "archive"), entry, 1024);
    int rc = 0;
    const auto refused = [&](const char* who, bool ok, const mg::Error& e) {
        if (!ok && e.code == "ws.archive.method" && e.message == "only stored and DEFLATE archive entries are supported") return;
        std::fprintf(stderr, "FAIL %s of a bzip2 entry: %s %s\n", who, e.code.c_str(), e.message.c_str());
        rc = 1;
    };
    refused("extractContainerEntry", extracted.ok(), extracted.ok() ? mg::Error{} : extracted.error());
    refused("readContainerEntry", read.ok(), read.ok() ? mg::Error{} : read.error());
    if (fs::exists(target)) rc = 1;
    return rc;
}

}  // namespace

MG_TEST_MAIN(workspace_archive_import_core_check) {
    std::mt19937 rng(std::random_device{}());
    const fs::path outer = fs::temp_directory_path() / ("mg_import_check_" + std::to_string(rng()));
    const mgtest::TempGuard tempGuard(outer);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    g_root = outer / "inner";
    fs::create_directories(g_root);
    int rc = checkNames();
    if (!rc) rc = checkHostile();
    if (!rc) rc = checkReaders();
    std::error_code ec;
    fs::remove_all(outer, ec);
    if (rc) return rc;
    std::puts("workspace_archive_import_check: OK");
    return 0;
}
