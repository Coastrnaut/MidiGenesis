// Qt-free check of the in-house DEFLATE writer and reader (MG-3851, MG-1616 part 4; owner decision 321: no library, no
// download). Every vector is written by hand below from the rules of RFC 1951 (DEFLATE Compressed Data Format
// Specification version 1.3), with a small bit writer: bits are packed from the least significant bit of each byte, and
// Huffman codes start with their most significant bit (RFC 1951 3.1.1).
// Mode `vectors`: a stored block, fixed-Huffman blocks (literals, a back reference, an overlapping copy), a
// dynamic-Huffman block with its code lengths written out, and a mixed three-block stream with a reference across
// blocks all inflate to their known bytes; the writer's output inflates back to its input and is deterministic.
// Mode `planted`: damaged streams (reserved block type, stored length check, distance too far back, over-subscribed
// code lengths, stream cut short, more and less data than declared, trailing bytes) are refused with
// ws.archive.deflate; compressed container entries read back, a damaged one is refused, and the default container
// bytes are unchanged.
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/deflate.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

struct Bits {
    std::string out;
    std::uint32_t buf = 0;
    int count = 0;
    Bits& v(std::uint32_t value, int n) {  // a value, least significant bit first (header fields, extra bits)
        for (int i = 0; i < n; ++i) bit((value >> i) & 1u);
        return *this;
    }
    Bits& h(std::uint32_t code, int n) {  // a Huffman code, most significant bit first
        for (int i = n - 1; i >= 0; --i) bit((code >> i) & 1u);
        return *this;
    }
    Bits& align() {
        while (count != 0) bit(0);
        return *this;
    }
    Bits& byte(unsigned char b) {
        out.push_back(static_cast<char>(b));
        return *this;
    }
    std::string done() {
        align();
        return out;
    }
    void bit(std::uint32_t b) {
        buf |= b << count;
        if (++count == 8) {
            out.push_back(static_cast<char>(buf));
            buf = 0;
            count = 0;
        }
    }
};

// Fixed Huffman literal/length codes (RFC 1951 3.2.6).
Bits& fixedLit(Bits& b, int s) {
    if (s < 144) return b.h(0x30u + static_cast<std::uint32_t>(s), 8);
    if (s < 256) return b.h(0x190u + static_cast<std::uint32_t>(s - 144), 9);
    if (s < 280) return b.h(static_cast<std::uint32_t>(s - 256), 7);
    return b.h(0xC0u + static_cast<std::uint32_t>(s - 280), 8);
}

std::string bytes(std::initializer_list<int> list) {
    std::string s;
    for (int c : list) s.push_back(static_cast<char>(c));
    return s;
}

bool inflatesTo(const std::string& stream, const std::string& expected) {
    auto r = inflateBytes(stream, expected.size());
    if (!r) std::fprintf(stderr, "inflate failed: %s\n", r.error().message.c_str());
    return r && r.value() == expected;
}

bool refused(const std::string& stream, std::uint64_t declared, const std::string& reason) {
    auto r = inflateBytes(stream, declared);
    if (r) {
        std::fprintf(stderr, "a damaged stream was accepted (expected: %s)\n", reason.c_str());
        return false;
    }
    if (r.error().code != kDeflateError || r.error().message.find(reason) == std::string::npos) {
        std::fprintf(stderr, "refused as %s: %s (expected: %s)\n", r.error().code.c_str(), r.error().message.c_str(), reason.c_str());
        return false;
    }
    std::printf("refused (%s): %s\n", reason.c_str(), r.error().message.c_str());
    return true;
}

// The dynamic block of the vectors: literal/length code lengths 'a'=2, 'b'=2, 256=2, 257=2 (codes 00, 01, 10, 11),
// distance code lengths 0=1, 1=1 (codes 0, 1). The 260 lengths are sent with the code-length code 18=1 (code 0), 1=2
// (code 10), 2=2 (code 11). Data: 'a', 'b', length 3 (symbol 257) at distance 2 (symbol 1), 'b', end: "ababab".
Bits& dynamicBlock(Bits& b, bool final) {
    b.v(final ? 1 : 0, 1).v(2, 2);
    b.v(1, 5).v(1, 5).v(14, 4);  // HLIT 258-257, HDIST 2-1, HCLEN 18-4
    // Code-length code lengths in the order 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1.
    for (int len : {0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2}) b.v(static_cast<std::uint32_t>(len), 3);
    b.h(0, 1).v(97 - 11, 7);             // 97 zeros (symbols 0..96)
    b.h(3, 2).h(3, 2);                   // 'a' = 2, 'b' = 2
    b.h(0, 1).v(138 - 11, 7);            // 138 zeros (99..236)
    b.h(0, 1).v(19 - 11, 7);             // 19 zeros (237..255)
    b.h(3, 2).h(3, 2);                   // 256 = 2, 257 = 2
    b.h(2, 2).h(2, 2);                   // distance 0 = 1, distance 1 = 1
    b.h(0, 2).h(1, 2);                   // 'a', 'b'
    b.h(3, 2).h(1, 1);                   // length 3, distance 2
    b.h(1, 2).h(2, 2);                   // 'b', end of block
    return b;
}

int vectors() {
    // Stored block: BFINAL 1, BTYPE 00, padding, LEN 3, NLEN ~3, "abc".
    CHECK(inflatesTo(bytes({0x01, 0x03, 0x00, 0xFC, 0xFF, 'a', 'b', 'c'}), "abc"));
    CHECK(inflatesTo(bytes({0x01, 0x00, 0x00, 0xFF, 0xFF}), ""));
    // Fixed block "abc": the bytes worked out by hand (BFINAL 1, BTYPE 01, three 8-bit literals, the 7-bit end code).
    CHECK(inflatesTo(bytes({0x4B, 0x4C, 0x4A, 0x06, 0x00}), "abc"));
    {
        Bits b;
        b.v(1, 1).v(1, 2);
        fixedLit(b, 'a');
        fixedLit(b, 'b');
        fixedLit(b, 'c');
        fixedLit(b, 256);
        CHECK(b.done() == bytes({0x4B, 0x4C, 0x4A, 0x06, 0x00}));
    }
    {   // Back reference: "abc", then length 6 (symbol 260) at distance 3 (symbol 2): "abcabcabc".
        Bits b;
        b.v(1, 1).v(1, 2);
        for (int c : {'a', 'b', 'c'}) fixedLit(b, c);
        fixedLit(b, 260);
        b.h(2, 5);
        fixedLit(b, 256);
        CHECK(inflatesTo(b.done(), "abcabcabc"));
    }
    {   // Overlapping copy with extra bits: 'x', then length 12 (symbol 265, extra 1 bit = 1) at distance 1: 13 x.
        Bits b;
        b.v(1, 1).v(1, 2);
        fixedLit(b, 'x');
        fixedLit(b, 265);
        b.v(1, 1);
        b.h(0, 5);
        fixedLit(b, 256);
        CHECK(inflatesTo(b.done(), std::string(13, 'x')));
    }
    {   // Longest match: length 258 (symbol 285) at distance 1.
        Bits b;
        b.v(1, 1).v(1, 2);
        fixedLit(b, 'z');
        fixedLit(b, 285);
        b.h(0, 5);
        fixedLit(b, 256);
        CHECK(inflatesTo(b.done(), std::string(259, 'z')));
    }
    {   // Dynamic block.
        Bits b;
        dynamicBlock(b, true);
        CHECK(inflatesTo(b.done(), "ababab"));
    }
    {   // Mixed stream: stored "xyz" (not final), fixed block copying it (length 3, distance 3), dynamic final block.
        Bits b;
        b.v(0, 1).v(0, 2).align();
        b.byte(0x03).byte(0x00).byte(0xFC).byte(0xFF).byte('x').byte('y').byte('z');
        b.v(0, 1).v(1, 2);
        fixedLit(b, 257);
        b.h(2, 5);
        fixedLit(b, 256);
        dynamicBlock(b, true);
        CHECK(inflatesTo(b.done(), "xyzxyzababab"));
    }
    std::printf("vectors: stored, fixed, dynamic and mixed streams decoded\n");

    // Writer round trips.
    std::mt19937 rng(3851);
    std::string random(200000, '\0');
    for (auto& c : random) c = static_cast<char>(rng() & 0xFF);
    std::string text;
    while (text.size() < (3u << 20)) text += "{\"revision\":\"r" + std::to_string(text.size() % 977) + "\",\"notes\":[60,62,64,65,67]}\n";
    const std::vector<std::string> inputs = {"", "a", std::string(100000, 'a'), random, text, std::string("abc") + std::string(40000, '\0') + "abc"};
    for (const auto& in : inputs) {
        const std::string packed = deflateBytes(in);
        CHECK(packed == deflateBytes(in));  // deterministic
        CHECK(inflatesTo(packed, in));
    }
    const std::string textPacked = deflateBytes(text);
    CHECK(textPacked.size() * 4 < text.size());
    std::printf("writer: round trips of %zu inputs; %zu text bytes became %zu\n", inputs.size(), text.size(), textPacked.size());
    return 0;
}

int planted(const fs::path& dir) {
    CHECK(refused(bytes({0x07}), 0, "reserved block type"));
    CHECK(refused(bytes({0x01, 0x03, 0x00, 0x00, 0x00, 'a', 'b', 'c'}), 3, "stored length check"));
    {
        Bits b;
        b.v(1, 1).v(1, 2);
        fixedLit(b, 'a');
        fixedLit(b, 257);
        b.h(4, 5);  // distance 5, one byte written
        fixedLit(b, 256);
        CHECK(refused(b.done(), 4, "distance too far back"));
    }
    {   // Code-length code with three codes of length 1: over-subscribed.
        Bits b;
        b.v(1, 1).v(2, 2).v(0, 5).v(0, 5).v(0, 4);
        for (int len : {1, 1, 1, 0}) b.v(static_cast<std::uint32_t>(len), 3);
        CHECK(refused(b.done(), 1, "bad code lengths"));
    }
    CHECK(refused(bytes({0x4B, 0x4C, 0x4A}), 3, "stream ends early"));
    CHECK(refused(bytes({0x4B, 0x4C, 0x4A, 0x06, 0x00}), 2, "more data than declared"));
    CHECK(refused(bytes({0x4B, 0x4C, 0x4A, 0x06, 0x00}), 4, "less data than declared"));
    CHECK(refused(bytes({0x4B, 0x4C, 0x4A, 0x06, 0x00, 0x00}), 3, "trailing bytes"));

    // Compressed container entries.
    std::string text;
    while (text.size() < 300000) text += "{\"version\":" + std::to_string(text.size() % 1013) + ",\"score\":\"C E G\"}\n";
    std::mt19937 rng(1616);
    std::string random(70000, '\0');
    for (auto& c : random) c = static_cast<char>(rng() & 0xFF);
    const std::vector<ContainerSource> sources = {{"manifest.json", {}, text}, {"assets/noise.bin", {}, random}, {"empty.txt", {}, ""}};
    const std::string compact = mg::pathToUtf8(dir / "compact.mgarchive");
    ContainerWriteOptions options;
    options.deflate = true;
    CHECK(writeContainer(compact, sources, options).ok());
    auto entries = readContainerDirectory(compact);
    CHECK(entries.ok() && entries->size() == 3);
    CHECK(entries.value()[0].method == 8 && entries.value()[0].compressedSize < text.size() && entries.value()[0].versionNeeded == 20);
    CHECK(entries.value()[1].method == 0 && entries.value()[1].compressedSize == random.size());  // incompressible: stored
    CHECK(entries.value()[2].method == 0);
    auto back = readContainerEntry(compact, entries.value()[0], 1u << 20);
    CHECK(back.ok() && back.value() == text);
    const fs::path out = dir / "manifest.out";
    CHECK(extractContainerEntry(compact, entries.value()[0], mg::pathToUtf8(out)).ok());
    {
        std::ifstream in(out, std::ios::binary);
        const std::string got((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        CHECK(got == text);
    }
    std::printf("container: %zu manifest bytes stored as %llu\n", text.size(), static_cast<unsigned long long>(entries.value()[0].compressedSize));

    // The default (and deflate = false) writes the same bytes as before: no entry compressed.
    const std::string plain = mg::pathToUtf8(dir / "plain.mgarchive"), plainOff = mg::pathToUtf8(dir / "plain_off.mgarchive");
    CHECK(writeContainer(plain, sources).ok());
    CHECK(writeContainer(plainOff, sources, ContainerWriteOptions{}).ok());
    {
        std::ifstream a(plain, std::ios::binary), b(plainOff, std::ios::binary);
        const std::string x((std::istreambuf_iterator<char>(a)), std::istreambuf_iterator<char>());
        const std::string y((std::istreambuf_iterator<char>(b)), std::istreambuf_iterator<char>());
        CHECK(x == y);
        auto pe = readContainerDirectory(plain);
        CHECK(pe.ok());
        for (const auto& e : pe.value()) CHECK(e.method == 0);
    }

    // A damaged compressed entry: flip one byte in the middle of its data.
    {
        std::fstream f(compact, std::ios::binary | std::ios::in | std::ios::out);
        const auto at = static_cast<std::streamoff>(entries.value()[0].dataOffset + entries.value()[0].compressedSize / 2);
        f.seekg(at);
        char c = 0;
        f.read(&c, 1);
        c = static_cast<char>(c ^ 0x5A);
        f.seekp(at);
        f.write(&c, 1);
    }
    auto damaged = readContainerEntry(compact, entries.value()[0], 1u << 20);
    CHECK(!damaged.ok() && (damaged.error().code == kDeflateError || damaged.error().code == "ws.archive.crc"));
    const fs::path out2 = dir / "manifest2.out";
    auto ex = extractContainerEntry(compact, entries.value()[0], mg::pathToUtf8(out2));
    CHECK(!ex.ok() && !fs::exists(out2));
    std::printf("container: a damaged compressed entry refused (%s)\n", damaged.error().code.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(archive_deflate_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "vectors";
    const mgtest::ScopedTempDir tmp("mg_deflate_check_");
    int rc = mode == "vectors" ? vectors() : mode == "planted" ? planted(tmp.path()) : 2;
    if (rc) return rc;
    std::printf("archive_deflate_check: OK (%s)\n", mode.c_str());
    return 0;
}
