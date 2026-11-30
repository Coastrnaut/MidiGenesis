// Content hashes for workspace objects (MG-320).
#include "midigenesis/workspace/content_hash.h"

#include <iterator>

#include "midigenesis/core/project.h"

namespace mg::ws {
namespace {
constexpr std::string_view kNames[] = {"score", "plan", "constraints", "locks", "envelope", "patch",
                                       "candidate", "brief", "diagnostic", "response", "draft"};
}  // namespace

std::string_view blobKindName(BlobKind k) { return kNames[static_cast<std::size_t>(k)]; }

std::optional<BlobKind> blobKindFromName(std::string_view name) {
    for (std::size_t i = 0; i < std::size(kNames); ++i)
        if (kNames[i] == name) return static_cast<BlobKind>(i);
    return std::nullopt;
}

std::string contentHash(BlobKind kind, std::string_view bytes) {
    std::string buf = "mgblob1 ";
    buf += blobKindName(kind);
    buf += ' ';
    buf += std::to_string(bytes.size());
    buf.push_back('\0');
    buf.append(bytes.data(), bytes.size());
    return sha256Hex(buf);
}

bool isContentHash(std::string_view text) {
    if (text.size() != 64) return false;
    for (char c : text)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

}  // namespace mg::ws
