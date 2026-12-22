#pragma once
// Single-file container for portable archives (MG-353; import validation MG-354). Contract: specs/353-mg-353-portable-archive/contracts/archive.md. The container is the ZIP format
// (PKWARE APPNOTE) restricted to what MidiGenesis writes: stored entries only (method 0, no compression), no
// encryption, no data descriptors, UTF-8 names (general purpose flag bit 11). MG-1616: entries and archives past
// 4 GiB - 1 use the ZIP64 records (APPNOTE 4.3.14-4.3.15, 4.5.3) - only where a size or position needs them, so smaller
// archives keep their bytes; no other extra fields are written. Any ZIP tool can list and extract it. The reader parses the end of central directory, the
// central directory and every local header and reports their raw fields so the importer (MG-354) can refuse anything
// outside the subset before writing a byte. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ws {

std::uint32_t crc32Update(std::uint32_t crc, const unsigned char* data, std::size_t size);  // crc starts at 0

struct ContainerSource {
    std::string name;      // entry name (forward slashes)
    std::string filePath;  // UTF-8 path of a regular file, or empty to use `bytes`
    std::string bytes;
};
// Writes a new container file `target` (refused when it exists: ws.archive.exists). Streams file sources in 1 MiB
// chunks. Errors: ws.archive.exists, ws.archive.io, ws.archive.too_large.
Status writeContainer(const std::string& target, const std::vector<ContainerSource>& entries);
// MG-3850: the largest portable archive written or read by default (64 GiB). It replaces the 4 GiB - 1 default of
// MG-1616 slice 1 (FR-005 there), so archives over 4 GiB use the ZIP64 form by default; writer and reader share it, so
// the product never writes an archive it would refuse to import.
inline constexpr std::uint64_t kPortableArchiveMaxBytes = 64ull << 30;
// MG-1616: `maxBytes` is the largest archive written (ws.archive.too_large before anything is written). `zip64Threshold` is for tests: an entry or directory whose size or position reaches it gets that form.
struct ContainerWriteOptions {
    std::uint64_t maxBytes = kPortableArchiveMaxBytes;
    std::uint64_t zip64Threshold = 0xFFFFFFFFull;
    // MG-3851: compress each entry with the in-house DEFLATE writer (method 8) when the result is smaller, the entry is
    // at most 256 MiB and uncompressed / compressed stays within 100 (the import ratio limit); any other entry is stored.
    // Off by default, so archives written without it keep their bytes.
    bool deflate = false;
};
Status writeContainer(const std::string& target, const std::vector<ContainerSource>& entries, const ContainerWriteOptions& options);

struct ContainerEntry {
    std::string name;
    std::uint16_t versionMadeBy = 0, versionNeeded = 0, flags = 0, method = 0;
    std::uint32_t crc32 = 0;
    std::uint64_t compressedSize = 0, uncompressedSize = 0;
    std::uint32_t externalAttributes = 0;
    std::uint64_t localHeaderOffset = 0;
    std::uint64_t dataOffset = 0;  // first byte of the entry data (after the local header)
    bool localMatchesCentral = false;  // local header name, sizes, crc, method and flags equal the central record
};
struct ContainerLimits {
    std::uint64_t maxArchiveBytes = kPortableArchiveMaxBytes;  // MG-3850
    std::size_t maxEntries = 256;
    std::size_t maxNameBytes = 240;
};
// Parses the directory without extracting. Errors: ws.archive.format (not a container / truncated / inconsistent
// offsets), ws.archive.limit.
Result<std::vector<ContainerEntry>> readContainerDirectory(const std::string& path, const ContainerLimits& limits = {});
// MG-3851: a compressed (method 8) entry of at most 256 MiB is inflated in memory (ws.archive.deflate on a damaged
// stream, ws.archive.limit when larger). Copies one stored entry to the new file `target` (refused when it exists), checking CRC-32 and size while copying.
// `onBytes` (MG-3814, optional) hears the bytes of this entry written so far after each block of at most 1 MiB; an error
// it returns stops the copy, removes the unfinished file and is returned.
// Errors: ws.archive.exists, ws.archive.io, ws.archive.crc, ws.archive.method.
Status extractContainerEntry(const std::string& path, const ContainerEntry& entry, const std::string& target,
                             const std::function<Status(std::uint64_t)>& onBytes = {});
// Reads one small stored or compressed entry into memory (at most `limit` bytes), checking CRC-32.
Result<std::string> readContainerEntry(const std::string& path, const ContainerEntry& entry, std::size_t limit);

// MG-676: the data-only renders of a portable archive (archive_renders.h), read from the archive file alone: no
// project database is opened. The archive must start with its manifest (mg.archive/1); every renders/ entry must have a
// valid render name, be listed in the manifest and match its size and SHA-256. An archive without renders gives an
// empty result. Errors: ws.archive.format, ws.archive.entries, ws.archive.manifest, ws.archive.crc, ws.archive.hash,
// ws.archive.limit (an entry over 16 MiB).
struct ArchiveRenders {
    std::string index;                                    // renders/index.json (empty when there are no renders)
    std::vector<std::pair<std::string, std::string>> files;  // (entry name, bytes) of every renders/ entry, by name
    bool empty() const { return files.empty(); }
    const std::string* find(const std::string& name) const;
};
Result<ArchiveRenders> readArchiveRenders(const std::string& archive);

}  // namespace mg::ws
