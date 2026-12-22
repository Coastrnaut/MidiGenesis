// Qt-free check of the archive container's ZIP64 form (MG-1616, first slice of AC-2). Mode `planted`: the test-only
// threshold is lowered so small entries take the ZIP64 form: they round-trip (sizes, positions, CRC-32, extracted
// bytes), the ZIP64 records are present, an entry exactly at the threshold takes the large form, the default threshold
// gives the same bytes as the plain writer with no ZIP64 record, and damaged ZIP64 records (locator pointer, end-record
// signature, missing extra field, local/central size disagreement; MG-3850: a 32-bit size or position field given a real
// value while the ZIP64 record still holds it) are refused as ws.archive.format. Mode `large`: a real archive over 4 GiB
// (two 2.1 GiB entries of one source file and a small one past 4 GiB) is written with the default settings and read back
// with the default limits (MG-3850: 64 GiB), the CRC-32 of both entries recomputed from the archive bytes; a cap of
// 4 GiB - 1 still refuses it in the writer and the reader. It prints "skipped" when under 8 GiB is free in the temporary
// folder.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/archive_container.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

fs::path g_dir;
constexpr std::uint64_t kNoCap = ~0ull;
std::string u8(const fs::path& p) { return mg::pathToUtf8(p); }
std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
void writeAll(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(s.data(), static_cast<std::streamsize>(s.size()));
}
std::string sig(std::uint32_t v) {
    std::string s(4, '\0');
    for (int i = 0; i < 4; ++i) s[static_cast<std::size_t>(i)] = static_cast<char>((v >> (8 * i)) & 0xff);
    return s;
}
std::uint32_t crcOf(const std::string& s) { return crc32Update(0, reinterpret_cast<const unsigned char*>(s.data()), s.size()); }

std::vector<ContainerSource> sources() {
    std::string big(5000, '\0');
    for (std::size_t i = 0; i < big.size(); ++i) big[i] = static_cast<char>((i * 31) & 0xff);
    return {{"manifest.json", "", "{\"schema\":\"mg.archive/1\"}"}, {"workspace.sqlite", "", big}, {"assets/a.txt", "", "hello"}};
}

bool refusedAsFormat(const fs::path& p) {
    auto d = readContainerDirectory(u8(p));
    return !d.ok() && d.error().code == "ws.archive.format";
}

int planted() {
    const auto src = sources();
    // Default threshold: the plain writer's bytes, no ZIP64 record.
    const fs::path plain = g_dir / "plain.zip", dflt = g_dir / "default.zip";
    CHECK(writeContainer(u8(plain), src).ok());
    CHECK(writeContainer(u8(dflt), src, ContainerWriteOptions{}).ok());
    const std::string plainBytes = readAll(plain);
    CHECK(plainBytes == readAll(dflt));
    CHECK(plainBytes.find(sig(0x06064b50u)) == std::string::npos && plainBytes.find(sig(0x07064b50u)) == std::string::npos);

    // Threshold 64: every entry after the first is past it by position, the 5000-byte entry by size as well.
    const fs::path z = g_dir / "zip64.zip";
    CHECK(writeContainer(u8(z), src, ContainerWriteOptions{kNoCap, 64}).ok());
    const std::string zb = readAll(z);
    CHECK(zb.find(sig(0x06064b50u)) != std::string::npos && zb.find(sig(0x07064b50u)) != std::string::npos);
    auto dir = readContainerDirectory(u8(z));
    if (!dir.ok()) std::fprintf(stderr, "%s: %s\n", dir.error().code.c_str(), dir.error().message.c_str());
    CHECK(dir.ok() && dir->size() == src.size());
    auto plainDir = readContainerDirectory(u8(plain));
    CHECK(plainDir.ok());
    for (std::size_t i = 0; i < src.size(); ++i) {
        const auto& e = dir.value()[i];
        CHECK(e.name == src[i].name);
        CHECK(e.uncompressedSize == src[i].bytes.size() && e.compressedSize == e.uncompressedSize);
        CHECK(e.crc32 == crcOf(src[i].bytes));
        CHECK(e.localMatchesCentral);
        CHECK(e.versionNeeded == ((src[i].bytes.size() >= 64 || plainDir.value()[i].localHeaderOffset >= 64) ? 45 : 10));
        auto bytes = readContainerEntry(u8(z), e, 1u << 20);
        CHECK(bytes.ok() && bytes.value() == src[i].bytes);
        const fs::path out = g_dir / ("x" + std::to_string(i));
        CHECK(extractContainerEntry(u8(z), e, u8(out)).ok());
        CHECK(readAll(out) == src[i].bytes);
    }

    // The size cap refuses before anything is written, and exactly the cap is accepted.
    CHECK(writeContainer(u8(g_dir / "fits.zip"), src, ContainerWriteOptions{plainBytes.size()}).ok());
    const auto over = writeContainer(u8(g_dir / "over.zip"), src, ContainerWriteOptions{plainBytes.size() - 1});
    CHECK(!over.ok() && over.error().code == "ws.archive.too_large" && !fs::exists(g_dir / "over.zip"));

    // Exactly at the threshold: the first entry (position 0) of size 25 with threshold 25 takes the large form.
    const fs::path at = g_dir / "at.zip";
    CHECK(writeContainer(u8(at), {src[0]}, ContainerWriteOptions{kNoCap, src[0].bytes.size()}).ok());
    auto atDir = readContainerDirectory(u8(at));
    CHECK(atDir.ok() && atDir->front().versionNeeded == 45 && atDir->front().uncompressedSize == src[0].bytes.size());

    // Damaged records are refused.
    const std::size_t loc = zb.rfind(sig(0x07064b50u)), rec = zb.rfind(sig(0x06064b50u));
    CHECK(loc != std::string::npos && rec != std::string::npos);
    {
        std::string b = zb;
        b[loc + 8] = static_cast<char>(b[loc + 8] + 1);  // the locator points one byte off
        writeAll(g_dir / "bad_locator.zip", b);
        CHECK(refusedAsFormat(g_dir / "bad_locator.zip"));
    }
    {
        std::string b = zb;
        b[rec] = 'X';  // end record signature
        writeAll(g_dir / "bad_record.zip", b);
        CHECK(refusedAsFormat(g_dir / "bad_record.zip"));
    }
    {
        std::string b = zb;
        // Rename the extra id 0x0001 of the last central record (its extra follows the name "assets/a.txt").
        const std::size_t name = b.rfind("assets/a.txt");
        CHECK(name != std::string::npos && name > rec - 400);
        CHECK(b[name + 12] == 0x01 && b[name + 13] == 0x00);
        b[name + 12] = 0x09;
        writeAll(g_dir / "no_extra.zip", b);
        CHECK(refusedAsFormat(g_dir / "no_extra.zip"));
    }
    {
        std::string b = zb;
        // Local header of the second entry: its ZIP64 extra holds the sizes; change the uncompressed one.
        const std::size_t name = b.find("workspace.sqlite");
        CHECK(name != std::string::npos);
        b[name + 16 + 4] = static_cast<char>(b[name + 16 + 4] + 1);
        writeAll(g_dir / "local_mismatch.zip", b);
        auto d = readContainerDirectory(u8(g_dir / "local_mismatch.zip"));
        CHECK(d.ok() && !d.value()[1].localMatchesCentral);
    }
    // MG-3850: a 32-bit field given its real value while the ZIP64 record still holds it (the record is longer than the
    // marked fields): the size of the last entry, then its position.
    for (const std::size_t field : {std::size_t{24}, std::size_t{42}}) {
        std::string b = zb;
        const std::size_t name = b.rfind("assets/a.txt");
        CHECK(name != std::string::npos && name > 46);
        const std::size_t central = name - 46;
        CHECK(b.compare(central, 4, sig(0x02014b50u)) == 0);
        const std::uint64_t real = field == 24 ? 5 : dir.value()[2].localHeaderOffset;
        for (int i = 0; i < 4; ++i) b[central + field + static_cast<std::size_t>(i)] = static_cast<char>((real >> (8 * i)) & 0xff);
        const fs::path bad = g_dir / ("real_field_" + std::to_string(field) + ".zip");
        writeAll(bad, b);
        auto d = readContainerDirectory(u8(bad));
        CHECK(!d.ok() && d.error().code == "ws.archive.format" && d.error().message.find("do not match its ZIP64 record") != std::string::npos);
    }
    {
        // The classic end says "see the ZIP64 record" but there is none: cut the record and locator out.
        std::string b = zb.substr(0, rec) + zb.substr(loc + 20);
        writeAll(g_dir / "no_record.zip", b);
        CHECK(refusedAsFormat(g_dir / "no_record.zip"));
    }
    return 0;
}

int large() {
    std::error_code ec;
    const auto space = fs::space(g_dir, ec);
    if (ec || space.available < (8ull << 30)) {
        std::puts("archive_zip64_check: large skipped (under 8 GiB free)");
        return 0;
    }
    constexpr std::uint64_t kSource = (2ull << 30) + (100ull << 20);  // 2.1 GiB
    const fs::path source = g_dir / "source.bin";
    std::uint32_t crc = 0;
    {
        std::ofstream o(source, std::ios::binary | std::ios::trunc);
        std::vector<char> chunk(1u << 20);
        for (std::uint64_t written = 0, k = 0; written < kSource; written += chunk.size(), ++k) {
            for (std::size_t i = 0; i < chunk.size(); i += 4096) chunk[i] = static_cast<char>(k + i);
            crc = crc32Update(crc, reinterpret_cast<const unsigned char*>(chunk.data()), chunk.size());
            o.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        }
        CHECK(static_cast<bool>(o));
    }
    const fs::path archive = g_dir / "large.zip";
    // MG-3850: the default settings write it (the ZIP64 form past 4 GiB).
    CHECK(writeContainer(u8(archive), {{"manifest.json", "", "{}"}, {"a.bin", u8(source), ""}, {"b.bin", u8(source), ""}, {"tail.txt", "", "after 4 GiB"}})
              .ok());
    // A cap of 4 GiB - 1 still refuses it, before writing a byte.
    const auto capped = writeContainer(u8(g_dir / "capped.zip"), {{"a.bin", u8(source), ""}, {"b.bin", u8(source), ""}}, ContainerWriteOptions{0xFFFFFFFFull});
    CHECK(!capped.ok() && capped.error().code == "ws.archive.too_large" && capped.error().message == "the archive would exceed 4 GiB" &&
          !fs::exists(g_dir / "capped.zip"));
    fs::remove(source, ec);
    CHECK(fs::file_size(archive) > (4ull << 30));
    auto dir = readContainerDirectory(u8(archive));  // MG-3850: default limits
    if (!dir.ok()) std::fprintf(stderr, "%s: %s\n", dir.error().code.c_str(), dir.error().message.c_str());
    CHECK(dir.ok() && dir->size() == 4);
    // The small last entry starts past 4 GiB: its position needs the ZIP64 record and it reads back from there.
    const auto& tail = dir.value()[3];
    CHECK(tail.localHeaderOffset > 0xFFFFFFFFull && tail.localMatchesCentral);
    const auto tailBytes = readContainerEntry(u8(archive), tail, 1024);
    CHECK(tailBytes.ok() && tailBytes.value() == "after 4 GiB");
    std::ifstream in(archive, std::ios::binary);
    std::vector<char> buf(1u << 20);
    for (std::size_t i = 1; i < 3; ++i) {
        const auto& e = dir.value()[i];
        CHECK(e.uncompressedSize == kSource && e.crc32 == crc && e.localMatchesCentral);
        in.clear();
        in.seekg(static_cast<std::streamoff>(e.dataOffset));
        std::uint32_t got = 0;
        for (std::uint64_t left = kSource; left > 0;) {
            const auto want = static_cast<std::size_t>(std::min<std::uint64_t>(left, buf.size()));
            in.read(buf.data(), static_cast<std::streamsize>(want));
            CHECK(static_cast<std::size_t>(in.gcount()) == want);
            got = crc32Update(got, reinterpret_cast<const unsigned char*>(buf.data()), want);
            left -= want;
        }
        CHECK(got == crc);
    }
    // A lowered limit (4 GiB - 1, the slice-1 default) still refuses it.
    ContainerLimits limits;
    limits.maxArchiveBytes = 0xFFFFFFFFull;
    auto refused = readContainerDirectory(u8(archive), limits);
    CHECK(!refused.ok() && refused.error().code == "ws.archive.limit");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(archive_zip64_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "planted";
    std::mt19937 rng(std::random_device{}());
    g_dir = fs::temp_directory_path() / ("mg_zip64_check_" + std::to_string(rng()));
    const mgtest::TempGuard tempGuard(g_dir);
    fs::create_directories(g_dir);
    int rc = mode == "planted" ? planted() : mode == "large" ? large() : 2;
    std::error_code ec;
    fs::remove_all(g_dir, ec);
    if (rc) return rc;
    std::printf("archive_zip64_check: OK (%s)\n", mode.c_str());
    return 0;
}
