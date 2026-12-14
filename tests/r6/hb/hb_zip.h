// MG-970 (the platform plan HB): a test-only reader and writer of stored zip archives, for the converted bundle tests. Reads the
// central directory (name bytes, flag bits incl. the UTF-8 flag 0x800, method, DOS date and time, external attributes)
// and the bytes of stored entries; writes stored archives from entries (the CRC-32 recomputed). Independent of the
// product's zip code (T1). Product-free: standard library only.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hb::zip {

struct Entry {
    std::string name;            // raw name bytes (UTF-8 when flags & 0x800)
    std::uint16_t versionMadeBy = 20;
    std::uint16_t versionNeeded = 20;
    std::uint16_t flags = 0;
    std::uint16_t method = 0;    // 0 stored, 8 deflated
    std::uint16_t dosTime = 0;
    std::uint16_t dosDate = (0 << 9) | (1 << 5) | 1;  // 1980-01-01
    std::uint32_t crc = 0;
    std::uint32_t externalAttr = 0;
    std::string data;            // the stored bytes (empty for a compressed entry)
    bool readable = true;        // false for a compressed entry (no inflater here)

    int year() const { return 1980 + (dosDate >> 9); }
    int month() const { return (dosDate >> 5) & 0x0F; }
    int day() const { return dosDate & 0x1F; }
    int hour() const { return dosTime >> 11; }
    int minute() const { return (dosTime >> 5) & 0x3F; }
    int second() const { return (dosTime & 0x1F) * 2; }
    unsigned mode() const { return externalAttr >> 16; }  // Unix mode bits
};

struct Archive {
    bool ok = false;
    std::string error;
    std::vector<Entry> entries;  // central-directory order
    const Entry* find(const std::string& name) const;
    std::vector<std::string> names() const;
};

std::uint32_t crc32(const std::string& bytes);
Archive read(const std::filesystem::path& file);
Archive parse(const std::string& bytes);
// A stored archive of the entries in order (method forced to 0, sizes and CRC-32 recomputed).
std::string write(const std::vector<Entry>& entries);

}  // namespace hb::zip
