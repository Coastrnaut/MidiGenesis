// MG-1093b shared file-name rule. See include/midigenesis/core/file_names.h.
#include "midigenesis/core/file_names.h"

#include <array>

namespace mg {

bool isReservedDeviceName(std::string_view component) {
    std::string base;
    for (const char c : component.substr(0, component.find('.')))
        base += (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    while (!base.empty() && base.back() == ' ') base.pop_back();
    static constexpr std::array<std::string_view, 6> fixed = {"con", "prn", "aux", "nul", "conin$", "conout$"};
    for (const auto f : fixed)
        if (base == f) return true;
    const bool comLpt = base.size() >= 4 && (base.compare(0, 3, "com") == 0 || base.compare(0, 3, "lpt") == 0);
    if (!comLpt) return false;
    if (base.size() == 4 && base[3] >= '0' && base[3] <= '9') return true;
    if (base.size() == 5 && static_cast<unsigned char>(base[3]) == 0xc2) {
        const auto d = static_cast<unsigned char>(base[4]);
        return d == 0xb9 || d == 0xb2 || d == 0xb3;
    }
    return false;
}

std::string cutUtf8(std::string_view text, std::size_t maxBytes) {
    if (text.size() <= maxBytes) return std::string(text);
    std::size_t cut = maxBytes;
    // Step back over continuation bytes (10xxxxxx) to the lead byte of the character that crosses the limit.
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0u) == 0x80u) --cut;
    return std::string(text.substr(0, cut));
}

}  // namespace mg
