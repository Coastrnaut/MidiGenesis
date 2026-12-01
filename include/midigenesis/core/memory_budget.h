#pragma once
// Memory budgets (MG-548). Contract: specs/548-mg-548-memory-budgets/spec.md. The studio's two configurable caps: the
// legacy (non-workspace) undo history, which keeps a full copy of the song per step, and the playback render cache of
// rendered audio (MG-518). In a song workspace the versions live in the database and undo/redo is durable history
// (MG-379), so no cap applies there. estimateBytes() counts the element storage of a song copy (notes, controls,
// strings, containers); measured process memory adds allocator overhead (MG-548 report). Part of mg_core: no Qt.
#include <cstddef>
#include <cstdint>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg {

inline constexpr std::uint64_t kMiB = 1024ull * 1024ull;
inline constexpr std::uint64_t kDefaultUndoHistoryBytes = 512 * kMiB;
inline constexpr std::uint64_t kDefaultRenderCacheBytes = 256 * kMiB;
inline constexpr std::uint64_t kMinBudgetBytes = 16 * kMiB;
inline constexpr std::uint64_t kMaxBudgetBytes = 64ull * 1024ull * kMiB;  // 64 GiB

struct MemoryBudget {
    std::uint64_t undoHistoryBytes = kDefaultUndoHistoryBytes;
    std::uint64_t renderCacheBytes = kDefaultRenderCacheBytes;
};
// memory.options when a cap is outside kMinBudgetBytes..kMaxBudgetBytes.
Status validateMemoryBudget(const MemoryBudget& b);
// From settings values in megabytes. Errors: memory.options.
Result<MemoryBudget> memoryBudgetFromMegabytes(std::int64_t undoHistoryMb, std::int64_t renderCacheMb);

// Element storage of one song copy in bytes (capacity of every container and string plus the fixed objects).
std::uint64_t estimateBytes(const Composition& c);

// "Undo keeps the last N steps to stay within the 512 MB memory limit (M older steps were dropped)."
std::string describeHistoryLimit(std::size_t keptSteps, std::size_t droppedSteps, std::uint64_t capBytes);

}  // namespace mg
