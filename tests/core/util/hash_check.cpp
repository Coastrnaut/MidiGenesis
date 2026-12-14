// MG-1026 (the refactor plan F08-4): published SHA-256 vectors (in memory and streamed from a file), read failures, the 300 MiB
// streamed golden, CRC-32 and FNV-1a check values. Expected values are typed here by hand.
//   util_hash_check vectors <work> | large <work> | errors <work> | crc_fnv
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/core/hash.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "mg_test_main.h"

namespace {

namespace fs = std::filesystem;
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

fs::path workDir(int argc, char** argv) {
    fs::path d = argc > 2 ? fs::path(argv[2]) : fs::temp_directory_path() / "mg_util_hash";
    std::error_code ec;
    fs::create_directories(d, ec);
    return d;
}

bool writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(o);
}

void vectorsCase(const fs::path& dir) {
    // FIPS 180-4 / NIST CSRC example values.
    const std::vector<std::pair<std::string, std::string>> v = {
        {"", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
         "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
        {"abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrst"
         "nopqrstu",
         "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1"},
        {std::string(1000000, 'a'), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"}};
    int i = 0;
    for (const auto& [msg, hex] : v) {
        expect(mg::sha256Hex(msg) == hex, "in memory vector " + std::to_string(i));
        const fs::path f = dir / ("vector" + std::to_string(i) + ".bin");
        expect(writeFile(f, msg), "write vector file");
        auto r = mg::sha256File(f.string());
        expect(r.ok() && r.value().first == hex && r.value().second == msg.size(), "streamed vector " + std::to_string(i));
        std::error_code ec;
        fs::remove(f, ec);
        ++i;
    }
    expect(mg::sha256HexLf("a\r\nb\rc") == mg::sha256Hex(std::string("a\nb\rc")), "sha256HexLf drops CR before LF only");
}

void largeCase(const fs::path& dir) {
    // Golden: 314572800 zero bytes, computed once with an independent implementation (CPython hashlib, 2026-12-09:
    // python -c "import hashlib; print(hashlib.sha256(b'\0'*314572800).hexdigest())").
    // Confirmed with the independent oracle (MG-1026 T024, 2026-12-09): a one-off build of
    // tests/oracles/fileformat/sha256.cpp outside every product target, oracle::sha256Hex on 314572800 zero bytes.
    const std::string golden = "17a88af83717f68b8bd97873ffcf022c8aed703416fe9b08e0fa9e3287692bf0";
    const std::uint64_t size = 314572800ull;
    const fs::path f = dir / "zeros_300mib.bin";
    {
        std::ofstream o(f, std::ios::binary | std::ios::trunc);
        const std::string chunk(std::size_t(1) << 20, '\0');
        for (std::uint64_t w = 0; w < size && o; w += chunk.size()) o.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        expect(static_cast<bool>(o), "write 300 MiB file");
    }
    auto r = mg::sha256File(f.string());
    std::error_code ec;
    fs::remove(f, ec);
    expect(r.ok() && r.value().first == golden && r.value().second == size, "300 MiB streamed golden");
}

void errorsCase(const fs::path& dir) {
    auto missing = mg::sha256File((dir / "does_not_exist.bin").string());
    expect(!missing.ok() && missing.error().code == "io.read", "missing path io.read");
    const fs::path folder = dir / "a_folder";
    std::error_code ec;
    fs::create_directories(folder, ec);
    auto onDir = mg::sha256File(folder.string());
    expect(!onDir.ok() && onDir.error().code == "io.read", "folder io.read");
#ifndef _WIN32
    const fs::path locked = dir / "no_read.bin";
    writeFile(locked, "x");
    fs::permissions(locked, fs::perms::none, ec);
    auto noRead = mg::sha256File(locked.string());
    fs::permissions(locked, fs::perms::owner_all, ec);
    fs::remove(locked, ec);
    // root can read anything; only check the refusal when the open really fails.
    if (!noRead.ok()) expect(noRead.error().code == "io.read", "no read permission io.read");
#endif
    fs::remove(folder, ec);
}

void crcFnvCase() {
    const std::string s = "123456789";
    expect(mg::crc32(s) == 0xcbf43926u, "crc32 check value");
    const auto* p = reinterpret_cast<const unsigned char*>(s.data());
    const std::uint32_t part = mg::crc32Update(0, p, 4);
    expect(mg::crc32Update(part, p + 4, s.size() - 4) == 0xcbf43926u, "crc32 in two chunks");
    expect(mg::crc32Update(0, p, s.size()) == 0xcbf43926u, "crc32Update from 0");
    expect(mg::fnv1a64("", mg::kStdFnvBasis) == 0xcbf29ce484222325ull, "fnv standard empty");
    expect(mg::fnv1a64("a", mg::kStdFnvBasis) == 0xaf63dc4c8601ec8cull, "fnv standard a");
    // Recorded from the pre-MG-1026 mg::fnv1a64("abc") (project basis 1469598103934665603).
    expect(mg::fnv1a64(std::string_view("abc")) == 0xe16801510db89efdull, "project fnv1a64 abc unchanged");
    expect(mg::fnv1a64("abc", mg::kMgFnvBasis) == 0xe16801510db89efdull, "basis overload abc");
    static_assert(mg::fnv1a64("a", mg::kStdFnvBasis) == 0xaf63dc4c8601ec8cull);
}

}  // namespace

MG_TEST_MAIN_ARGS(util_hash_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "vectors")
        vectorsCase(workDir(argc, argv));
    else if (mode == "large")
        largeCase(workDir(argc, argv));
    else if (mode == "errors")
        errorsCase(workDir(argc, argv));
    else if (mode == "crc_fnv")
        crcFnvCase();
    else {
        std::cerr << "usage: util_hash_check vectors|large|errors <work> | crc_fnv\n";
        return 2;
    }
    if (g_failures) return 1;
    std::cout << "hash_check: OK\n";
    return 0;
}
