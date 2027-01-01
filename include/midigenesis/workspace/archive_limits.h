// MG-4921: the limits of a portable archive, one definition for the export, the import and the check.
#pragma once

#include <cstddef>
#include <cstdint>

#include "midigenesis/workspace/archive_container.h"

namespace mg::ws {

inline constexpr std::size_t kMaxRenderedHeads = 64;                        // versions with readable copies (MG-676)
inline constexpr std::size_t kMaxRenderEntryBytes = 16u * 1024u * 1024u;  // largest readable copy that the check reads

struct ImportLimits {
    std::uint64_t maxArchiveBytes = kPortableArchiveMaxBytes;  // MG-3850: 64 GiB (was 4 GiB - 1)
    std::size_t maxEntries = 256;
    std::size_t maxNameBytes = 240;
    std::uint64_t maxManifestBytes = 1024u * 1024u;
    std::uint64_t maxSnapshotBytes = 0xFFFFFFFFull;
    std::uint64_t maxAssetBytes = 1024ull * 1024u * 1024u;
    std::uint64_t maxTotalBytes = kPortableArchiveMaxBytes;  // MG-3850: 64 GiB (was 8 GiB)
    std::uint64_t maxRatio = 100;  // declared uncompressed / stored bytes (stored entries must be exactly 1)
    std::uint64_t maxRenderBytes = kMaxRenderEntryBytes;  // the export leaves out a larger readable copy; the import takes it
};

}  // namespace mg::ws
