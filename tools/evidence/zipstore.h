// Stored (uncompressed) zip archives as Python's zipfile writes them for the evidence bundles (MG-910):
// version 20, flag 0x0800 for non-ASCII names, DOS date 1980-01-01 00:00, made-by 0x0314 (Unix, 2.0), external
// attributes 0o100644 << 16, no extra fields, no data descriptor, no comment. Archives that would need zip64 are
// refused. The reader takes stored archives in central-directory order and checks every CRC as zipfile does.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mgevidence {

using ZipEntries = std::vector<std::pair<std::string, std::string>>;  // name -> bytes, archive order

std::uint32_t crc32(std::string_view data);
// The archive bytes; nullopt when an entry or the archive needs zip64 (over 4 GiB or 65535 entries).
std::optional<std::string> zipStore(const ZipEntries& entries);

struct ZipReadError {
    enum Kind { None, NotZip, Unsupported } kind = None;
    std::string message;  // zipfile's wording where it has one ("File is not a zip file")
};
struct ZipArchive {
    ZipEntries entries;           // central-directory order (a repeated name appears twice, as namelist() shows it)
    std::vector<std::pair<std::size_t, std::size_t>> spans;  // MG-1324: (offset, size) of every entry's bytes and both its names
    std::vector<bool> crcOk;      // per entry; zipfile raises "Bad CRC-32 for file 'x'" only when it is read
    const std::string* find(const std::string& name, bool* crc = nullptr) const;  // the last entry of that name
};
std::string badCrcMessage(const std::string& name);
// The entries of a stored archive, or the reason it cannot be read.
std::pair<std::optional<ZipArchive>, ZipReadError> zipRead(const std::string& bytes);

}  // namespace mgevidence
