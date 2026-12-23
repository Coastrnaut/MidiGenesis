// See zipstore.h.
#include "zipstore.h"

#include <array>
#include <cstdint>

namespace mgevidence {

namespace {

void put16(std::string& o, std::uint32_t v) {
    o.push_back(static_cast<char>(v & 0xFF));
    o.push_back(static_cast<char>((v >> 8) & 0xFF));
}
void put32(std::string& o, std::uint32_t v) {
    put16(o, v & 0xFFFF);
    put16(o, v >> 16);
}
std::uint32_t get16(const std::string& b, std::size_t at) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(b[at])) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(b[at + 1])) << 8);
}
std::uint32_t get32(const std::string& b, std::size_t at) { return get16(b, at) | (get16(b, at + 2) << 16); }

bool ascii(const std::string& s) {
    for (char c : s)
        if (static_cast<unsigned char>(c) > 0x7F) return false;
    return true;
}

}  // namespace

std::uint32_t crc32(std::string_view data) {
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
    for (char ch : data) c = table[(c ^ static_cast<unsigned char>(ch)) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

std::optional<std::string> zipStore(const ZipEntries& entries) {
    constexpr std::uint64_t kLimit = 0x7FFFFFFFull;  // zipfile ZIP64_LIMIT ((1 << 31) - 1)
    if (entries.size() > 0xFFFF) return std::nullopt;
    std::string out, central;
    for (const auto& [name, data] : entries) {
        if (data.size() > kLimit || out.size() > kLimit) return std::nullopt;
        const std::uint32_t flags = ascii(name) ? 0 : 0x0800;
        const std::uint32_t crc = crc32(data);
        const auto size = static_cast<std::uint32_t>(data.size());
        const auto offset = static_cast<std::uint32_t>(out.size());
        put32(out, 0x04034b50);
        put16(out, 20);
        put16(out, flags);
        put16(out, 0);       // stored
        put16(out, 0);       // time 00:00:00
        put16(out, 0x0021);  // date 1980-01-01
        put32(out, crc);
        put32(out, size);
        put32(out, size);
        put16(out, static_cast<std::uint32_t>(name.size()));
        put16(out, 0);
        out += name;
        out += data;
        put32(central, 0x02014b50);
        put16(central, 0x0314);
        put16(central, 20);
        put16(central, flags);
        put16(central, 0);
        put16(central, 0);
        put16(central, 0x0021);
        put32(central, crc);
        put32(central, size);
        put32(central, size);
        put16(central, static_cast<std::uint32_t>(name.size()));
        put16(central, 0);  // extra
        put16(central, 0);  // comment
        put16(central, 0);  // disk
        put16(central, 0);  // internal attributes
        put32(central, 0x81A40000u);
        put32(central, offset);
        central += name;
    }
    if (out.size() > kLimit || central.size() > kLimit) return std::nullopt;
    const auto cdOffset = static_cast<std::uint32_t>(out.size());
    out += central;
    put32(out, 0x06054b50);
    put16(out, 0);
    put16(out, 0);
    put16(out, static_cast<std::uint32_t>(entries.size()));
    put16(out, static_cast<std::uint32_t>(entries.size()));
    put32(out, static_cast<std::uint32_t>(central.size()));
    put32(out, cdOffset);
    put16(out, 0);
    return out;
}

const std::string* ZipArchive::find(const std::string& name, bool* crc) const {
    for (std::size_t i = entries.size(); i-- > 0;)
        if (entries[i].first == name) {
            if (crc) *crc = crcOk[i];
            return &entries[i].second;
        }
    return nullptr;
}

std::string badCrcMessage(const std::string& name) { return "Bad CRC-32 for file '" + name + "'"; }

std::pair<std::optional<ZipArchive>, ZipReadError> zipRead(const std::string& b) {
    const ZipReadError notZip{ZipReadError::NotZip, "File is not a zip file"};
    if (b.size() < 22) return {std::nullopt, notZip};
    // zipfile looks for the end record at the very end first, then within the last 64 KiB + 22 bytes (a comment).
    std::size_t eocd = std::string::npos;
    const std::size_t lowest = b.size() > 65535 + 22 ? b.size() - 65535 - 22 : 0;
    for (std::size_t at = b.size() - 22 + 1; at-- > lowest;)
        if (get32(b, at) == 0x06054b50) {
            eocd = at;
            break;
        }
    if (eocd == std::string::npos) return {std::nullopt, notZip};
    if (get16(b, eocd + 4) != 0 || get16(b, eocd + 6) != 0)
        return {std::nullopt, {ZipReadError::Unsupported, "zipfiles that span multiple disks are not supported"}};
    const std::size_t count = get16(b, eocd + 10);
    const std::size_t cdSize = get32(b, eocd + 12);
    const std::size_t cdOffset = get32(b, eocd + 16);
    if (cdOffset + cdSize > eocd) return {std::nullopt, notZip};
    // zipfile tolerates leading bytes (a self-extracting stub): offsets are relative to the start of the archive
    const std::size_t concat = eocd - cdSize - cdOffset;
    ZipArchive out;
    std::size_t at = concat + cdOffset;
    for (std::size_t i = 0; i < count; ++i) {
        if (at + 46 > b.size() || get32(b, at) != 0x02014b50)
            return {std::nullopt, {ZipReadError::NotZip, "Bad magic number for central directory"}};
        const std::uint32_t flags = get16(b, at + 8), method = get16(b, at + 10), crc = get32(b, at + 16);
        const std::size_t csize = get32(b, at + 20), usize = get32(b, at + 24);
        const std::size_t nlen = get16(b, at + 28), xlen = get16(b, at + 30), clen = get16(b, at + 32);
        const std::size_t local = concat + get32(b, at + 42);
        if (at + 46 + nlen > b.size()) return {std::nullopt, notZip};
        const std::string name = b.substr(at + 46, nlen);
        const std::size_t nameAt = at + 46;
        at += 46 + nlen + xlen + clen;
        const std::string place = "entry " + std::to_string(i + 1);  // not its name, which may be one of the sealed set
        if (method != 0)
            return {std::nullopt, {ZipReadError::Unsupported, "compression method " + std::to_string(method) + " of " + place}};
        if (flags & 0x1) return {std::nullopt, {ZipReadError::Unsupported, "encrypted " + place}};
        if (csize != usize || csize == 0xFFFFFFFFu) return {std::nullopt, {ZipReadError::Unsupported, "zip64 " + place}};
        if (local + 30 > b.size() || get32(b, local) != 0x04034b50)
            return {std::nullopt, {ZipReadError::NotZip, "Bad magic number for file header"}};
        const std::size_t lnlen = get16(b, local + 26), lxlen = get16(b, local + 28);
        if (b.compare(local + 30, lnlen, name) != 0 || lnlen != nlen)
            return {std::nullopt, {ZipReadError::NotZip, "File name in directory and header differ"}};
        const std::size_t start = local + 30 + lnlen + lxlen;
        if (start + csize > b.size()) return {std::nullopt, notZip};
        std::string data = b.substr(start, csize);
        out.spans.insert(out.spans.end(), {{nameAt, nlen}, {local + 30, lnlen}, {start, csize}});
        out.crcOk.push_back(crc32(data) == crc);
        out.entries.emplace_back(name, std::move(data));
    }
    return {std::move(out), {}};
}

}  // namespace mgevidence
