// MG-970 (the platform plan HB): test-only stored-zip reader and writer (see hb_zip.h). Format: PKWARE APPNOTE 6.3, sections
// 4.3.7 (local file header), 4.3.12 (central directory header) and 4.3.16 (end of central directory record).
#include "hb_zip.h"

#include <array>
#include <fstream>
#include <iterator>

namespace hb::zip {

namespace {

std::uint32_t le(const std::string& b, std::size_t at, int n) {
    std::uint32_t v = 0;
    for (int i = n - 1; i >= 0; --i) v = (v << 8) | static_cast<unsigned char>(b[at + static_cast<std::size_t>(i)]);
    return v;
}

void put(std::string& o, std::uint32_t v, int n) {
    for (int i = 0; i < n; ++i) o += static_cast<char>((v >> (8 * i)) & 0xFF);
}

}  // namespace

std::uint32_t crc32(const std::string& bytes) {
    static const std::array<std::uint32_t, 256> table = [] {
        std::array<std::uint32_t, 256> t{};
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    std::uint32_t c = 0xFFFFFFFFu;
    for (unsigned char ch : bytes) c = table[(c ^ ch) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

const Entry* Archive::find(const std::string& name) const {
    for (const auto& e : entries)
        if (e.name == name) return &e;
    return nullptr;
}

std::vector<std::string> Archive::names() const {
    std::vector<std::string> v;
    for (const auto& e : entries) v.push_back(e.name);
    return v;
}

Archive parse(const std::string& b) {
    Archive a;
    if (b.size() < 22) {
        a.error = "shorter than an end of central directory record";
        return a;
    }
    std::size_t eocd = std::string::npos;
    for (std::size_t i = b.size() - 22 + 1; i-- > 0;) {
        if (le(b, i, 4) == 0x06054b50u) {
            eocd = i;
            break;
        }
        if (b.size() - i > 22 + 65535) break;
    }
    if (eocd == std::string::npos) {
        a.error = "no end of central directory record";
        return a;
    }
    const std::uint32_t count = le(b, eocd + 10, 2);
    std::size_t at = le(b, eocd + 16, 4);
    for (std::uint32_t n = 0; n < count; ++n) {
        if (at + 46 > b.size() || le(b, at, 4) != 0x02014b50u) {
            a.error = "bad central directory header " + std::to_string(n);
            return a;
        }
        Entry e;
        e.versionMadeBy = static_cast<std::uint16_t>(le(b, at + 4, 2));
        e.versionNeeded = static_cast<std::uint16_t>(le(b, at + 6, 2));
        e.flags = static_cast<std::uint16_t>(le(b, at + 8, 2));
        e.method = static_cast<std::uint16_t>(le(b, at + 10, 2));
        e.dosTime = static_cast<std::uint16_t>(le(b, at + 12, 2));
        e.dosDate = static_cast<std::uint16_t>(le(b, at + 14, 2));
        e.crc = le(b, at + 16, 4);
        const std::uint32_t csize = le(b, at + 20, 4);
        const std::size_t nlen = le(b, at + 28, 2), elen = le(b, at + 30, 2), clen = le(b, at + 32, 2);
        e.externalAttr = le(b, at + 38, 4);
        const std::size_t local = le(b, at + 42, 4);
        if (at + 46 + nlen > b.size()) {
            a.error = "truncated central directory name";
            return a;
        }
        e.name = b.substr(at + 46, nlen);
        at += 46 + nlen + elen + clen;
        if (local + 30 > b.size() || le(b, local, 4) != 0x04034b50u) {
            a.error = "bad local header of " + e.name;
            return a;
        }
        const std::size_t start = local + 30 + le(b, local + 26, 2) + le(b, local + 28, 2);
        if (start + csize > b.size()) {
            a.error = "truncated data of " + e.name;
            return a;
        }
        if (e.method == 0) e.data = b.substr(start, csize);
        else e.readable = false;
        a.entries.push_back(std::move(e));
    }
    a.ok = true;
    return a;
}

Archive read(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        Archive a;
        a.error = "cannot open " + file.generic_string();
        return a;
    }
    return parse(std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()));
}

std::string write(const std::vector<Entry>& entries) {
    std::string out, cd;
    for (const auto& e : entries) {
        const std::uint32_t offset = static_cast<std::uint32_t>(out.size());
        const std::uint32_t crc = crc32(e.data);
        const std::uint32_t size = static_cast<std::uint32_t>(e.data.size());
        put(out, 0x04034b50u, 4);
        put(out, e.versionNeeded, 2);
        put(out, e.flags, 2);
        put(out, 0, 2);
        put(out, e.dosTime, 2);
        put(out, e.dosDate, 2);
        put(out, crc, 4);
        put(out, size, 4);
        put(out, size, 4);
        put(out, static_cast<std::uint32_t>(e.name.size()), 2);
        put(out, 0, 2);
        out += e.name;
        out += e.data;
        put(cd, 0x02014b50u, 4);
        put(cd, e.versionMadeBy, 2);
        put(cd, e.versionNeeded, 2);
        put(cd, e.flags, 2);
        put(cd, 0, 2);
        put(cd, e.dosTime, 2);
        put(cd, e.dosDate, 2);
        put(cd, crc, 4);
        put(cd, size, 4);
        put(cd, size, 4);
        put(cd, static_cast<std::uint32_t>(e.name.size()), 2);
        put(cd, 0, 2);
        put(cd, 0, 2);
        put(cd, 0, 2);
        put(cd, 0, 2);
        put(cd, e.externalAttr, 4);
        put(cd, offset, 4);
        cd += e.name;
    }
    const std::uint32_t cdOffset = static_cast<std::uint32_t>(out.size());
    out += cd;
    put(out, 0x06054b50u, 4);
    put(out, 0, 2);
    put(out, 0, 2);
    put(out, static_cast<std::uint32_t>(entries.size()), 2);
    put(out, static_cast<std::uint32_t>(entries.size()), 2);
    put(out, static_cast<std::uint32_t>(cd.size()), 4);
    put(out, cdOffset, 4);
    put(out, 0, 2);
    return out;
}

}  // namespace hb::zip
