// The names of the DLLs that a Windows program or DLL needs (moved out of lab_bin.cpp by MG-3785; used by lab-bin and check-package).
// Reads bytes only; no platform call.
#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace mg::repo_check::pe {

inline std::uint32_t u32(const std::string& d, std::size_t o) {
    if (o + 4 > d.size()) throw std::out_of_range("pe");
    return static_cast<std::uint32_t>(static_cast<unsigned char>(d[o])) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d[o + 1])) << 8 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d[o + 2])) << 16 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d[o + 3])) << 24;
}
inline std::uint16_t u16(const std::string& d, std::size_t o) {
    if (o + 2 > d.size()) throw std::out_of_range("pe");
    return static_cast<std::uint16_t>(static_cast<unsigned char>(d[o]) | static_cast<unsigned char>(d[o + 1]) << 8);
}

// The DLLs in the bytes of a program file, or nullopt when it isn't one. Windows loads the first list before the program starts;
// `later` adds the second one, which the program loads when it first calls them (delay-load).
inline std::optional<std::vector<std::string>> imports(const std::string& d, bool later) {
    try {
        if (d.size() < 2 || d.compare(0, 2, "MZ") != 0) return std::nullopt;
        const std::size_t pe = u32(d, 0x3C);
        if (pe + 4 > d.size() || d.compare(pe, 4, std::string("PE\0\0", 4)) != 0) return std::nullopt;
        const std::size_t coff = pe + 4;
        const std::size_t nsec = u16(d, coff + 2), optSize = u16(d, coff + 16), opt = coff + 20;
        const std::size_t dd = opt + (u16(d, opt) == 0x20B ? 112 : 96);
        struct Section {
            std::uint64_t va, size, raw;
        };
        std::vector<Section> sections;
        for (std::size_t i = 0; i < nsec; ++i) {
            const std::size_t s = opt + optSize + 40 * i;
            const std::uint32_t vsize = u32(d, s + 8), va = u32(d, s + 12), rawsize = u32(d, s + 16), rawptr = u32(d, s + 20);
            sections.push_back({va, std::max(vsize, rawsize), rawptr});
        }
        const auto off = [&](std::uint64_t rva) -> std::optional<std::size_t> {
            for (const auto& s : sections)
                if (s.va <= rva && rva < s.va + s.size) return static_cast<std::size_t>(rva - s.va + s.raw);
            return std::nullopt;
        };
        const auto cstr = [&](std::uint64_t rva) -> std::optional<std::string> {
            const auto o = off(rva);
            if (!o) return std::nullopt;
            const auto end = d.find('\0', *o);
            if (end == std::string::npos) throw std::out_of_range("pe");
            std::string s = d.substr(*o, end - *o);
            for (auto& c : s)
                if (static_cast<unsigned char>(c) > 0x7F) c = '?';
            return s;
        };
        std::vector<std::string> names;
        const std::uint32_t impRva = u32(d, dd + 8 * 1);
        auto o = impRva ? off(impRva) : std::nullopt;
        while (o && *o + 20 <= d.size()) {
            if (d.compare(*o, 20, std::string(20, '\0')) == 0) break;
            if (auto n = cstr(u32(d, *o + 12)); n && !n->empty()) names.push_back(*n);
            *o += 20;
        }
        if (!later) return names;
        const std::uint32_t dlRva = u32(d, dd + 8 * 13);
        o = dlRva ? off(dlRva) : std::nullopt;
        while (o && *o + 32 <= d.size()) {
            const std::uint32_t attrs = u32(d, *o), nameRva = u32(d, *o + 4);
            if (d.compare(*o, 32, std::string(32, '\0')) == 0) break;
            if (attrs & 1)  // RVA-based descriptor (all modern linkers)
                if (auto n = cstr(nameRva); n && !n->empty()) names.push_back(*n);
            *o += 32;
        }
        return names;
    } catch (const std::out_of_range&) {
        return std::nullopt;
    }
}

}  // namespace mg::repo_check::pe
