// Single-file archive container (MG-353): a stored-only ZIP subset. See include/midigenesis/workspace/archive_container.h.
#include "midigenesis/workspace/archive_container.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/deflate.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

constexpr std::uint32_t kLocalSig = 0x04034b50u;
constexpr std::uint32_t kCentralSig = 0x02014b50u;
constexpr std::uint32_t kEndSig = 0x06054b50u;
constexpr std::uint32_t kZip64EndSig = 0x06064b50u;      // MG-1616: ZIP64 end of central directory record
constexpr std::uint32_t kZip64LocatorSig = 0x07064b50u;  // MG-1616: its locator
constexpr std::uint16_t kZip64ExtraId = 0x0001u;
constexpr std::uint32_t kFull32 = 0xFFFFFFFFu;
constexpr std::uint16_t kUtf8Flag = 0x0800u;
constexpr std::uint16_t kDosDate = 0x0021u;  // 1980-01-01, fixed for reproducible bytes
constexpr std::size_t kChunk = 1u << 20;
constexpr std::uint64_t kMaxCentralBytes = 4u << 20;

void put16(std::string& out, std::uint16_t v) {
    out.push_back(static_cast<char>(v & 0xff));
    out.push_back(static_cast<char>((v >> 8) & 0xff));
}
void put32(std::string& out, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<char>((v >> (8 * i)) & 0xff));
}
void put64(std::string& out, std::uint64_t v) {
    for (int i = 0; i < 8; ++i) out.push_back(static_cast<char>((v >> (8 * i)) & 0xff));
}
std::uint16_t get16(const unsigned char* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
std::uint32_t get32(const unsigned char* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) | (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}
std::uint64_t get64(const unsigned char* p) { return static_cast<std::uint64_t>(get32(p)) | (static_cast<std::uint64_t>(get32(p + 4)) << 32); }

// MG-1616: the ZIP64 extended information extra field (id 0x0001) holds, in this order, the uncompressed size, the
// compressed size and the local header offset - each only when the matching 32-bit field is 0xFFFFFFFF.
bool zip64Values(const unsigned char* extra, std::size_t len, bool needU, bool needC, bool needO, std::uint64_t& u, std::uint64_t& c,
                 std::uint64_t& o) {
    if (!needU && !needC && !needO) return true;
    std::size_t at = 0;
    while (at + 4 <= len) {
        const std::uint16_t id = get16(extra + at), size = get16(extra + at + 2);
        if (at + 4 + size > len) return false;
        if (id == kZip64ExtraId) {
            const std::size_t want = 8u * ((needU ? 1 : 0) + (needC ? 1 : 0) + (needO ? 1 : 0));
            if (size < want) return false;
            const unsigned char* v = extra + at + 4;
            if (needU) u = get64(v), v += 8;
            if (needC) c = get64(v), v += 8;
            if (needO) o = get64(v);
            return true;
        }
        at += 4 + size;
    }
    return false;
}

// MG-3850: the data length of the ZIP64 extra field, or -1 when the entry has none (or the extra block is malformed,
// which zip64Values reports where a value is needed).
int zip64ExtraLength(const unsigned char* extra, std::size_t len) {
    std::size_t at = 0;
    while (at + 4 <= len) {
        const std::uint16_t id = get16(extra + at), size = get16(extra + at + 2);
        if (at + 4 + size > len) return -1;
        if (id == kZip64ExtraId) return size;
        at += 4 + size;
    }
    return -1;
}

struct Prepared {
    std::string name;
    std::uint32_t crc = 0;
    std::uint64_t size = 0;
    std::uint64_t offset = 0;
    bool zip64 = false;  // MG-1616: written in the ZIP64 form
    // MG-3851: a compressed entry (method 8) keeps its DEFLATE bytes here; csize is the size written.
    bool deflated = false;
    std::string packed;
    std::uint64_t csize = 0;
};

constexpr std::uint64_t kMaxDeflateEntry = 256ull << 20;  // MG-3851: larger entries stay stored (bounded memory)
constexpr std::uint64_t kMaxDeflateRatio = 100;           // the import ratio limit (archive_import.h)

Status failStatus(const char* code, const std::string& message) { return Status::fail(code, message); }

bool readAt(std::ifstream& in, std::uint64_t offset, unsigned char* buf, std::size_t n) {
    in.clear();
    in.seekg(static_cast<std::streamoff>(offset));
    in.read(reinterpret_cast<char*>(buf), static_cast<std::streamsize>(n));
    return static_cast<std::size_t>(in.gcount()) == n;
}

}  // namespace

std::uint32_t crc32Update(std::uint32_t crc, const unsigned char* data, std::size_t size) {
    return mg::crc32Update(crc, data, size);  // MG-1026: shared helper
}

Status writeContainer(const std::string& target, const std::vector<ContainerSource>& entries) {
    return writeContainer(target, entries, ContainerWriteOptions{});
}

Status writeContainer(const std::string& target, const std::vector<ContainerSource>& entries, const ContainerWriteOptions& options) {
    const std::uint64_t threshold = std::min<std::uint64_t>(options.zip64Threshold, kFull32);
    const fs::path out = pathFromUtf8(target);
    std::error_code ec;
    if (fs::exists(out, ec) || fs::is_symlink(out, ec)) return failStatus("ws.archive.exists", "the archive file already exists; nothing is overwritten");
    // Pass 1: sizes and CRC-32 of every entry.
    std::vector<Prepared> prepared;
    std::vector<char> buf(kChunk);
    std::uint64_t total = 22;  // without the ZIP64 records, which only larger archives need
    for (const auto& e : entries) {
        Prepared p;
        p.name = e.name;
        if (e.name.empty() || e.name.size() > 0xFFFF) return failStatus("ws.archive.io", "an entry name is empty or too long");
        if (e.filePath.empty()) {
            p.crc = crc32Update(0, reinterpret_cast<const unsigned char*>(e.bytes.data()), e.bytes.size());
            p.size = e.bytes.size();
        } else {
            std::ifstream in(pathFromUtf8(e.filePath), std::ios::binary);
            if (!in) return failStatus("ws.archive.io", "an archive source file cannot be read");
            while (in) {
                in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
                const auto n = static_cast<std::size_t>(in.gcount());
                p.crc = crc32Update(p.crc, reinterpret_cast<const unsigned char*>(buf.data()), n);
                p.size += n;
            }
            if (in.bad()) return failStatus("ws.archive.io", "an archive source file could not be read completely");
        }
        p.csize = p.size;
        if (options.deflate && p.size > 0 && p.size <= kMaxDeflateEntry) {  // MG-3851
            std::string raw;
            if (e.filePath.empty()) {
                raw = e.bytes;
            } else {
                std::ifstream in(pathFromUtf8(e.filePath), std::ios::binary);
                raw.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            }
            if (raw.size() != p.size || crc32Update(0, reinterpret_cast<const unsigned char*>(raw.data()), raw.size()) != p.crc)
                return failStatus("ws.archive.io", "an archive source file changed while it was written");
            std::string packed = deflateBytes(raw);
            if (!packed.empty() && packed.size() < p.size && p.size / packed.size() < kMaxDeflateRatio) {
                p.deflated = true;
                p.csize = packed.size();
                p.packed = std::move(packed);
            }
        }
        total += 30 + 46 + 2 * static_cast<std::uint64_t>(p.name.size()) + p.csize;
        prepared.push_back(std::move(p));
    }
    if (total > options.maxBytes)
        return failStatus("ws.archive.too_large", options.maxBytes == kPortableArchiveMaxBytes ? "the archive would exceed 64 GiB"
                                                  : options.maxBytes == kFull32                 ? "the archive would exceed 4 GiB"
                                                                                                : "the archive would exceed the size limit");
    std::ofstream o(out, std::ios::binary | std::ios::trunc);
    if (!o) return failStatus("ws.archive.io", "the archive file cannot be created");
    std::uint64_t pos = 0;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        auto& p = prepared[i];
        p.offset = pos;
        p.zip64 = p.size >= threshold || p.offset >= threshold;
        std::string h;
        put32(h, kLocalSig);
        put16(h, p.zip64 ? 45 : p.deflated ? 20 : 10);
        put16(h, kUtf8Flag);
        put16(h, p.deflated ? 8 : 0);
        put16(h, 0);
        put16(h, kDosDate);
        put32(h, p.crc);
        put32(h, p.zip64 ? kFull32 : static_cast<std::uint32_t>(p.csize));
        put32(h, p.zip64 ? kFull32 : static_cast<std::uint32_t>(p.size));
        put16(h, static_cast<std::uint16_t>(p.name.size()));
        put16(h, p.zip64 ? 20 : 0);
        h += p.name;
        if (p.zip64) {
            put16(h, kZip64ExtraId);
            put16(h, 16);
            put64(h, p.size);
            put64(h, p.csize);
        }
        o.write(h.data(), static_cast<std::streamsize>(h.size()));
        pos += h.size();
        // Pass 2: the data, re-checked against pass 1 (a source changing in between is refused).
        std::uint32_t crc = 0;
        std::uint64_t n = 0;
        if (p.deflated) {  // MG-3851: compressed in pass 1 from bytes checked against its CRC-32
            o.write(p.packed.data(), static_cast<std::streamsize>(p.packed.size()));
            crc = p.crc;
            n = p.size;
            std::string().swap(p.packed);
        } else if (entries[i].filePath.empty()) {
            o.write(entries[i].bytes.data(), static_cast<std::streamsize>(entries[i].bytes.size()));
            crc = p.crc;
            n = p.size;
        } else {
            std::ifstream in(pathFromUtf8(entries[i].filePath), std::ios::binary);
            while (in) {
                in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
                const auto got = static_cast<std::size_t>(in.gcount());
                crc = crc32Update(crc, reinterpret_cast<const unsigned char*>(buf.data()), got);
                n += got;
                o.write(buf.data(), static_cast<std::streamsize>(got));
            }
        }
        if (crc != p.crc || n != p.size) {
            o.close();
            fs::remove(out, ec);
            return failStatus("ws.archive.io", "an archive source file changed while it was written");
        }
        pos += p.csize;
    }
    const std::uint64_t cdOffset = pos;
    std::string cd;
    for (const auto& p : prepared) {
        put32(cd, kCentralSig);
        put16(cd, 20);  // made by: MS-DOS host, version 2.0
        put16(cd, p.zip64 ? 45 : p.deflated ? 20 : 10);
        put16(cd, kUtf8Flag);
        put16(cd, p.deflated ? 8 : 0);
        put16(cd, 0);
        put16(cd, kDosDate);
        put32(cd, p.crc);
        put32(cd, p.zip64 ? kFull32 : static_cast<std::uint32_t>(p.csize));
        put32(cd, p.zip64 ? kFull32 : static_cast<std::uint32_t>(p.size));
        put16(cd, static_cast<std::uint16_t>(p.name.size()));
        put16(cd, p.zip64 ? 28 : 0);
        put16(cd, 0);
        put16(cd, 0);
        put16(cd, 0);
        put32(cd, 0);
        put32(cd, p.zip64 ? kFull32 : static_cast<std::uint32_t>(p.offset));
        cd += p.name;
        if (p.zip64) {
            put16(cd, kZip64ExtraId);
            put16(cd, 24);
            put64(cd, p.size);
            put64(cd, p.csize);
            put64(cd, p.offset);
        }
    }
    // Central directory size excludes the end records.
    const std::uint64_t cdSize = cd.size();
    const bool zip64End = cdOffset >= threshold || cdSize >= threshold ||
                          std::any_of(prepared.begin(), prepared.end(), [](const Prepared& p) { return p.zip64; });
    if (zip64End) {  // MG-1616: ZIP64 end record and locator, then the classic end pointing at them
        const std::uint64_t endOffset = cdOffset + cdSize;
        put32(cd, kZip64EndSig);
        put64(cd, 44);
        put16(cd, 45);
        put16(cd, 45);
        put32(cd, 0);
        put32(cd, 0);
        put64(cd, prepared.size());
        put64(cd, prepared.size());
        put64(cd, cdSize);
        put64(cd, cdOffset);
        put32(cd, kZip64LocatorSig);
        put32(cd, 0);
        put64(cd, endOffset);
        put32(cd, 1);
    }
    put32(cd, kEndSig);
    put16(cd, 0);
    put16(cd, 0);
    put16(cd, static_cast<std::uint16_t>(prepared.size()));
    put16(cd, static_cast<std::uint16_t>(prepared.size()));
    put32(cd, zip64End ? kFull32 : static_cast<std::uint32_t>(cdSize));
    put32(cd, zip64End ? kFull32 : static_cast<std::uint32_t>(cdOffset));
    put16(cd, 0);
    o.write(cd.data(), static_cast<std::streamsize>(cd.size()));
    o.flush();
    if (!o) {
        o.close();
        fs::remove(out, ec);
        return failStatus("ws.archive.io", "the archive file could not be written completely");
    }
    return okStatus();
}

Result<std::vector<ContainerEntry>> readContainerDirectory(const std::string& path, const ContainerLimits& limits) {
    using R = Result<std::vector<ContainerEntry>>;
    const auto bad = [](const std::string& m) { return R::fail("ws.archive.format", m); };
    std::error_code ec;
    const fs::path p = pathFromUtf8(path);
    if (fs::is_symlink(p, ec) || !fs::is_regular_file(p, ec)) return bad("the archive is not a regular file");
    const std::uint64_t size = fs::file_size(p, ec);
    if (ec) return bad("the archive cannot be read");
    if (size > limits.maxArchiveBytes) return R::fail("ws.archive.limit", "the archive is larger than the import limit");
    if (size < 22) return bad("the archive is too short");
    std::ifstream in(p, std::ios::binary);
    if (!in) return bad("the archive cannot be opened");
    // End of central directory: at the very end, or followed only by its declared comment.
    const std::uint64_t tailLen = std::min<std::uint64_t>(size, 22 + 0xFFFF);
    std::vector<unsigned char> tail(static_cast<std::size_t>(tailLen));
    if (!readAt(in, size - tailLen, tail.data(), tail.size())) return bad("the archive cannot be read");
    std::size_t eocd = std::string::npos;
    for (std::size_t i = tail.size() - 22 + 1; i-- > 0;) {
        if (get32(&tail[i]) == kEndSig && i + 22 + get16(&tail[i + 20]) == tail.size()) {
            eocd = i;
            break;
        }
    }
    if (eocd == std::string::npos) return bad("the archive has no valid end record");
    const unsigned char* e = &tail[eocd];
    if (get16(e + 4) != 0 || get16(e + 6) != 0 || get16(e + 8) != get16(e + 10)) return bad("multi-part archives are not supported");
    std::uint64_t count = get16(e + 10);
    std::uint64_t cdSize = get32(e + 12), cdOffset = get32(e + 16);
    std::uint64_t cdEnd = size - tailLen + eocd;  // where the directory must end: the classic end, or the ZIP64 end record
    // MG-1616: a ZIP64 locator right before the classic end points at the ZIP64 end record right before it.
    unsigned char loc[20];
    if (cdEnd >= 20 + 56 && readAt(in, cdEnd - 20, loc, 20) && get32(loc) == kZip64LocatorSig) {
        if (get32(loc + 4) != 0 || get32(loc + 16) != 1) return bad("multi-part archives are not supported");
        const std::uint64_t z64 = get64(loc + 8);
        unsigned char rec[56];
        if (z64 + 56 != cdEnd - 20 || !readAt(in, z64, rec, 56) || get32(rec) != kZip64EndSig || get64(rec + 4) != 44)
            return bad("the archive's ZIP64 end record is missing or misplaced");
        if (get32(rec + 16) != 0 || get32(rec + 20) != 0 || get64(rec + 24) != get64(rec + 32)) return bad("multi-part archives are not supported");
        const auto agrees = [](std::uint64_t classic, std::uint64_t wide, std::uint64_t full) { return classic == full || classic == wide; };
        if (!agrees(count, get64(rec + 32), 0xFFFFu) || !agrees(cdSize, get64(rec + 40), kFull32) || !agrees(cdOffset, get64(rec + 48), kFull32))
            return bad("the archive's end records disagree");
        count = get64(rec + 32);
        cdSize = get64(rec + 40);
        cdOffset = get64(rec + 48);
        cdEnd = z64;
    } else if (cdSize == kFull32 || cdOffset == kFull32) {
        return bad("the archive's ZIP64 end record is missing");
    }
    if (count == 0) return bad("the archive is empty");
    if (count > limits.maxEntries) return R::fail("ws.archive.limit", "the archive has too many entries");
    if (cdSize > kMaxCentralBytes || cdOffset + cdSize != cdEnd) return bad("the archive directory is inconsistent");
    std::vector<unsigned char> cd(static_cast<std::size_t>(cdSize));
    if (!readAt(in, cdOffset, cd.data(), cd.size())) return bad("the archive directory cannot be read");
    std::vector<ContainerEntry> out;
    std::size_t at = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (at + 46 > cd.size() || get32(&cd[at]) != kCentralSig) return bad("the archive directory is malformed");
        const unsigned char* c = &cd[at];
        ContainerEntry en;
        en.versionMadeBy = get16(c + 4);
        en.versionNeeded = get16(c + 6);
        en.flags = get16(c + 8);
        en.method = get16(c + 10);
        en.crc32 = get32(c + 16);
        en.compressedSize = get32(c + 20);
        en.uncompressedSize = get32(c + 24);
        const std::size_t nameLen = get16(c + 28), extraLen = get16(c + 30), commentLen = get16(c + 32);
        if (get16(c + 34) != 0) return bad("multi-part archives are not supported");
        en.externalAttributes = get32(c + 38);
        en.localHeaderOffset = get32(c + 42);
        if (at + 46 + nameLen + extraLen + commentLen > cd.size()) return bad("the archive directory is malformed");
        const int marked = (en.uncompressedSize == kFull32 ? 1 : 0) + (en.compressedSize == kFull32 ? 1 : 0) + (en.localHeaderOffset == kFull32 ? 1 : 0);
        if (!zip64Values(c + 46 + nameLen, extraLen, en.uncompressedSize == kFull32, en.compressedSize == kFull32,
                         en.localHeaderOffset == kFull32, en.uncompressedSize, en.compressedSize, en.localHeaderOffset))
            return bad("an entry's ZIP64 sizes are missing");
        // MG-3850: a ZIP64 record holds exactly the fields its 32-bit counterparts mark (APPNOTE 4.5.3).
        if (const int z = zip64ExtraLength(c + 46 + nameLen, extraLen); z >= 0 && z != 8 * marked)
            return bad("an entry's 32-bit fields do not match its ZIP64 record");
        if (nameLen > limits.maxNameBytes) return R::fail("ws.archive.limit", "an entry name is too long");
        en.name.assign(reinterpret_cast<const char*>(c + 46), nameLen);
        at += 46 + nameLen + extraLen + commentLen;
        // Local header: must agree with the central record.
        unsigned char lh[30];
        if (en.localHeaderOffset + 30 > cdOffset || !readAt(in, en.localHeaderOffset, lh, 30) || get32(lh) != kLocalSig)
            return bad("an entry's local header is missing");
        const std::size_t lName = get16(lh + 26), lExtra = get16(lh + 28);
        std::string localName(lName, '\0');
        if (lName && !readAt(in, en.localHeaderOffset + 30, reinterpret_cast<unsigned char*>(localName.data()), lName))
            return bad("an entry's local header is truncated");
        en.dataOffset = en.localHeaderOffset + 30 + lName + lExtra;
        std::uint64_t localComp = get32(lh + 18), localUncomp = get32(lh + 22), unusedOffset = 0;
        if (lExtra || localComp == kFull32 || localUncomp == kFull32) {  // MG-1616: sizes in the local ZIP64 extra field
            std::vector<unsigned char> lx(lExtra);
            const int localMarked = (localComp == kFull32 ? 1 : 0) + (localUncomp == kFull32 ? 1 : 0);
            if (en.dataOffset > cdOffset || (lExtra && !readAt(in, en.localHeaderOffset + 30 + lName, lx.data(), lExtra)) ||
                !zip64Values(lx.data(), lx.size(), localUncomp == kFull32, localComp == kFull32, false, localUncomp, localComp, unusedOffset))
                return bad("an entry's local ZIP64 sizes are missing");
            if (const int z = zip64ExtraLength(lx.data(), lx.size()); z >= 0 && z != 8 * localMarked)  // MG-3850
                return bad("an entry's 32-bit fields do not match its ZIP64 record");
        }
        en.localMatchesCentral = localName == en.name && get16(lh + 6) == en.flags && get16(lh + 8) == en.method &&
                                 get32(lh + 14) == en.crc32 && localComp == en.compressedSize && localUncomp == en.uncompressedSize;
        if (en.dataOffset + en.compressedSize > cdOffset) return bad("an entry's data runs past the archive directory");
        out.push_back(std::move(en));
    }
    if (at != cd.size()) return bad("the archive directory has trailing bytes");
    // Entries must not overlap (overlapping entries let a small file expand into many large ones).
    std::vector<const ContainerEntry*> byOffset;
    for (const auto& x : out) byOffset.push_back(&x);
    std::sort(byOffset.begin(), byOffset.end(), [](auto a, auto b) { return a->localHeaderOffset < b->localHeaderOffset; });
    for (std::size_t i = 1; i < byOffset.size(); ++i)
        if (byOffset[i - 1]->dataOffset + byOffset[i - 1]->compressedSize > byOffset[i]->localHeaderOffset)
            return bad("archive entries overlap");
    return out;
}

namespace {
// MG-3851: one compressed (method 8) entry, inflated in memory: bounded by the declared size and checked against its CRC-32.
Result<std::string> inflateEntry(const std::string& path, const ContainerEntry& entry, std::uint64_t limit) {
    using R = Result<std::string>;
    if (entry.uncompressedSize > std::min(limit, kMaxDeflateEntry) || entry.compressedSize > entry.uncompressedSize + 1024)
        return R::fail("ws.archive.limit", "a compressed archive entry is larger than allowed");
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    std::string packed(static_cast<std::size_t>(entry.compressedSize), '\0');
    if (!in || !readAt(in, entry.dataOffset, reinterpret_cast<unsigned char*>(packed.data()), packed.size()))
        return R::fail("ws.archive.io", "an archive entry is truncated");
    auto data = inflateBytes(packed, entry.uncompressedSize);
    if (!data) return R::fail(data.error().code, "entry " + entry.name + ": " + data.error().message);
    if (crc32Update(0, reinterpret_cast<const unsigned char*>(data.value().data()), data.value().size()) != entry.crc32)
        return R::fail("ws.archive.crc", "an archive entry does not match its checksum");
    return std::move(data).take();
}
}  // namespace

Status extractContainerEntry(const std::string& path, const ContainerEntry& entry, const std::string& target,
                             const std::function<Status(std::uint64_t)>& onBytes) {
    if (entry.method == 8) {  // MG-3851
        const fs::path t = pathFromUtf8(target);
        std::error_code ec;
        if (fs::exists(t, ec) || fs::is_symlink(t, ec)) return failStatus("ws.archive.exists", "an extracted file already exists; nothing is overwritten");
        auto data = inflateEntry(path, entry, kMaxDeflateEntry);
        if (!data) return Status::fail(data.error().code, data.error().message);
        std::ofstream o(t, std::ios::binary | std::ios::trunc);
        if (!o) return failStatus("ws.archive.io", "an extracted file cannot be created");
        o.write(data.value().data(), static_cast<std::streamsize>(data.value().size()));
        o.flush();
        const bool written = static_cast<bool>(o);
        o.close();
        if (!written) {
            fs::remove(t, ec);
            return failStatus("ws.archive.io", "an extracted file could not be written");
        }
        if (onBytes) {
            if (auto s = onBytes(entry.uncompressedSize); !s.ok()) {
                fs::remove(t, ec);
                return s;
            }
        }
        return okStatus();
    }
    if (entry.method != 0 || entry.compressedSize != entry.uncompressedSize)
        return failStatus("ws.archive.method", "only stored and DEFLATE archive entries are supported");
    const fs::path t = pathFromUtf8(target);
    std::error_code ec;
    if (fs::exists(t, ec) || fs::is_symlink(t, ec)) return failStatus("ws.archive.exists", "an extracted file already exists; nothing is overwritten");
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    if (!in) return failStatus("ws.archive.io", "the archive cannot be opened");
    in.seekg(static_cast<std::streamoff>(entry.dataOffset));
    std::ofstream o(t, std::ios::binary | std::ios::trunc);
    if (!o) return failStatus("ws.archive.io", "an extracted file cannot be created");
    std::vector<char> buf(kChunk);
    std::uint64_t left = entry.uncompressedSize;
    std::uint32_t crc = 0;
    while (left > 0) {
        const auto want = static_cast<std::size_t>(std::min<std::uint64_t>(left, buf.size()));
        in.read(buf.data(), static_cast<std::streamsize>(want));
        const auto got = static_cast<std::size_t>(in.gcount());
        if (got != want) {
            o.close();
            fs::remove(t, ec);
            return failStatus("ws.archive.io", "an archive entry is truncated");
        }
        crc = crc32Update(crc, reinterpret_cast<const unsigned char*>(buf.data()), got);
        o.write(buf.data(), static_cast<std::streamsize>(got));
        left -= got;
        if (!onBytes) continue;
        if (auto s = onBytes(entry.uncompressedSize - left); !s.ok()) {
            o.close();
            fs::remove(t, ec);
            return s;
        }
    }
    o.flush();
    const bool written = static_cast<bool>(o);
    o.close();
    if (!written || crc != entry.crc32) {
        fs::remove(t, ec);
        return failStatus(written ? "ws.archive.crc" : "ws.archive.io",
                          written ? "an archive entry does not match its checksum" : "an extracted file could not be written");
    }
    return okStatus();
}

Result<std::string> readContainerEntry(const std::string& path, const ContainerEntry& entry, std::size_t limit) {
    using R = Result<std::string>;
    if (entry.method == 8) return inflateEntry(path, entry, limit);  // MG-3851
    if (entry.method != 0 || entry.compressedSize != entry.uncompressedSize) return R::fail("ws.archive.method", "only stored and DEFLATE archive entries are supported");
    if (entry.uncompressedSize > limit) return R::fail("ws.archive.limit", "an archive entry is larger than allowed");
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    std::string data(static_cast<std::size_t>(entry.uncompressedSize), '\0');
    if (!in || !readAt(in, entry.dataOffset, reinterpret_cast<unsigned char*>(data.data()), data.size()))
        return R::fail("ws.archive.io", "an archive entry cannot be read");
    if (crc32Update(0, reinterpret_cast<const unsigned char*>(data.data()), data.size()) != entry.crc32)
        return R::fail("ws.archive.crc", "an archive entry does not match its checksum");
    return data;
}

const std::string* ArchiveRenders::find(const std::string& name) const {
    for (const auto& [n, bytes] : files)
        if (n == name) return &bytes;
    return nullptr;
}

// MG-676: database-free read of the data-only renders.
Result<ArchiveRenders> readArchiveRenders(const std::string& archive) {
    using R = Result<ArchiveRenders>;
    auto dir = readContainerDirectory(archive);
    if (!dir.ok()) return dir.error();
    const auto& entries = dir.value();
    if (entries.empty() || entries.front().name != kArchiveManifestEntry)
        return R::fail("ws.archive.entries", "the archive does not start with its manifest");
    auto text = readContainerEntry(archive, entries.front(), kMaxArchiveManifestBytes);
    if (!text.ok()) return text.error();
    auto manifest = archiveManifestFromJson(text.value());
    if (!manifest.ok()) return manifest.error();
    std::map<std::string, const ArchiveEntryRecord*> listed;
    for (const auto& r : manifest->entries) listed[r.name] = &r;
    const std::string prefix = kArchiveRendersPrefix;
    ArchiveRenders out;
    for (std::size_t i = 1; i < entries.size(); ++i) {
        const auto& e = entries[i];
        if (e.name.rfind(prefix, 0) != 0) continue;
        if (!validArchiveRenderName(e.name)) return R::fail("ws.archive.entries", "the archive holds a render entry with an invalid name");
        const auto it = listed.find(e.name);
        if (it == listed.end()) return R::fail("ws.archive.entries", "the archive holds a render entry its manifest does not list");
        if (!e.localMatchesCentral) return R::fail("ws.archive.format", "an entry's local header disagrees with the archive directory");
        auto bytes = readContainerEntry(archive, e, kMaxRenderEntryBytes);
        if (!bytes.ok()) return bytes.error();
        if (bytes.value().size() != it->second->bytes || sha256Hex(bytes.value()) != it->second->sha256)
            return R::fail("ws.archive.hash", "a render entry does not match the size or hash in its manifest");
        if (e.name == kArchiveRenderIndexEntry) out.index = bytes.value();
        out.files.emplace_back(e.name, std::move(bytes).take());
    }
    // Every listed render must be present (the manifest and the container agree).
    for (const auto& r : manifest->entries)
        if (r.name.rfind(prefix, 0) == 0 && !out.find(r.name))
            return R::fail("ws.archive.entries", "the manifest lists a render entry the archive does not hold");
    std::sort(out.files.begin(), out.files.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    if (!out.files.empty() && out.index.empty()) return R::fail("ws.archive.entries", "the archive holds renders without their index");
    return out;
}

}  // namespace mg::ws
