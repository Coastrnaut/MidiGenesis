#include "midigenesis/core/memory_budget.h"

// Memory budgets (MG-548). Contract: specs/548-mg-548-memory-budgets/spec.md.
namespace mg {

static_assert(kMinBudgetBytes < kDefaultRenderCacheBytes && kDefaultRenderCacheBytes < kDefaultUndoHistoryBytes &&
              kDefaultUndoHistoryBytes < kMaxBudgetBytes);

namespace {
bool inRange(std::uint64_t v) { return v >= kMinBudgetBytes && v <= kMaxBudgetBytes; }
std::uint64_t str(const std::string& s) { return s.capacity() > 15 ? s.capacity() + 1 : 0; }  // heap part only (SSO)
}  // namespace

Status validateMemoryBudget(const MemoryBudget& b) {
    if (!inRange(b.undoHistoryBytes))
        return Status::fail("memory.options", "the undo history limit must be between 16 MB and 64 GB");
    if (!inRange(b.renderCacheBytes))
        return Status::fail("memory.options", "the rendered audio limit must be between 16 MB and 64 GB");
    return okStatus();
}

Result<MemoryBudget> memoryBudgetFromMegabytes(std::int64_t undoHistoryMb, std::int64_t renderCacheMb) {
    const std::int64_t maxMb = static_cast<std::int64_t>(kMaxBudgetBytes / kMiB);
    if (undoHistoryMb < 0 || renderCacheMb < 0 || undoHistoryMb > maxMb || renderCacheMb > maxMb)
        return Error{"memory.options", "memory limits must be between 16 MB and 64 GB"};
    MemoryBudget b;
    b.undoHistoryBytes = static_cast<std::uint64_t>(undoHistoryMb) * kMiB;
    b.renderCacheBytes = static_cast<std::uint64_t>(renderCacheMb) * kMiB;
    if (auto st = validateMemoryBudget(b); !st) return st.error();
    return b;
}

std::uint64_t estimateBytes(const Composition& c) {
    std::uint64_t n = sizeof(Composition) + str(c.title);
    n += c.keyChanges.capacity() * sizeof(KeyChange);
    for (const auto& k : c.keyChanges) n += str(k.key.scale);
    n += c.sections.capacity() * sizeof(Section);
    for (const auto& s : c.sections) n += str(s.label) + str(s.type);
    n += c.chords.capacity() * sizeof(ChordEvent);
    for (const auto& ch : c.chords) n += str(ch.symbol) + str(ch.roman) + ch.pitchClasses.capacity() * sizeof(int);
    n += c.motifs.capacity() * sizeof(MotifDef);
    for (const auto& m : c.motifs)
        n += str(m.id) + str(m.provenance) + m.degrees.capacity() * sizeof(int) + m.durations.capacity() * sizeof(Tick);
    n += c.tracks.capacity() * sizeof(Track);
    for (const auto& t : c.tracks) {
        n += str(t.name) + str(t.engine) + str(t.group);
        n += t.notes.capacity() * sizeof(Note) + t.controls.capacity() * sizeof(ControlEvent);
        for (const auto& note : t.notes) n += str(note.motifId);
    }
    // std::map node: key + value + about four pointers/colour per node.
    for (const auto& [k, v] : c.metadata) n += sizeof(std::string) * 2 + 4 * sizeof(void*) + str(k) + str(v);
    return n;
}

std::string describeHistoryLimit(std::size_t keptSteps, std::size_t droppedSteps, std::uint64_t capBytes) {
    std::string s = "Undo keeps the last " + std::to_string(keptSteps) + (keptSteps == 1 ? " step" : " steps") +
                    " to stay within the " + std::to_string(capBytes / kMiB) + " MB memory limit";
    if (droppedSteps > 0) s += " (" + std::to_string(droppedSteps) + (droppedSteps == 1 ? " older step was" : " older steps were") + " dropped)";
    return s + ".";
}

}  // namespace mg
