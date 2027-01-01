#pragma once
// MG-277 mutation catalog: named, versioned musical mutation operators (motif, rhythm, harmony, arrangement,
// expression) with exact postconditions. Separate from the frozen round-1 MG-089 operators (`Mutation`,
// `mutate`), which stay unchanged. Every operator is deterministic per random stream state, changes only
// editable material (track, note, chord and section locks honoured), is applied transactionally (on error the
// composition is unchanged) and leaves a composition without validation errors. Pure C++20, no Qt, no network.
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::evo {

// Names the whole set of operators. MG-1507: the first set is gone. Work recorded with it (a kept refinement, a staged
// campaign) is refused when it is repeated or continued, because the operators would now write other notes.
inline constexpr const char* kMutationCatalogVersion = "mg.mutations.v2";
inline constexpr std::size_t kRound1MutationCount = 6;            // MG-089 enum, not part of the catalog
inline constexpr std::size_t kMaxMutationTrackNotes = 20000;      // size bound after a mutation

enum class MutationFamily { Motif, Rhythm, Harmony, Arrangement, Expression };
std::string mutationFamilyName(MutationFamily f);

// What an operator may change (generic postcondition: everything else is identical).
enum MutationTouch : unsigned {
    TouchPitch = 1u << 0,
    TouchOnset = 1u << 1,
    TouchDuration = 1u << 2,
    TouchVelocity = 1u << 3,
    TouchArticulation = 1u << 4,
    TouchAddNotes = 1u << 5,
    TouchRemoveNotes = 1u << 6,
    TouchChords = 1u << 7,
    TouchProgram = 1u << 8,
    TouchControls = 1u << 9,
};

struct MutationOpInfo {
    std::string id;            // "family.name", unique
    MutationFamily family = MutationFamily::Motif;
    int version = 1;
    std::string description;
    std::string changes;       // exact postcondition: what changes
    std::string preserves;     // exact postcondition: what must stay identical
    unsigned touches = 0;      // MutationTouch mask
    bool pitched = false;      // requires a pitched (non drum / percussion) track
};

const std::vector<MutationOpInfo>& mutationCatalog();   // family order, then listing order
std::size_t mutationCatalogSize();
const MutationOpInfo* findMutationOp(const std::string& id);

struct MutationTarget {
    int track = -1;    // index into Composition::tracks; -1 = automatic (seeded choice among eligible tracks)
    int startBar = 0;  // >= 0
    int bars = 0;      // >= 0; 0 = whole piece
    // MG-5404 (owned_bars.h): 1 = an early first note goes with its own bar; it keeps its lead when an operator leaves it at the
    // front of the region. 0 = by its start tick, as in work stored before.
    int earlyNotes = kEarlyNotesRule;
};

struct MutationReport {
    std::string opId;
    int track = -1;                       // -1 for harmony operators
    Tick regionStart = 0, regionEnd = 0;  // [start, end)
    int parameter = 0;                    // drawn amount (semitones, steps, ...), 0 when none
    std::vector<StableId> changedNotes;   // kept notes whose fields changed, ascending
    std::vector<StableId> addedNotes;     // ascending
    std::vector<StableId> removedNotes;   // ascending
    std::vector<std::size_t> changedChords;  // chord indices, ascending
    std::string description;
};

// Region of a target: bars == 0 -> [0, start of bar P) with P = max(1, composition bar count); otherwise
// [start of startBar, start of startBar + bars). Error mutation.bad_target for negative values or a region
// past bar P.
Result<std::pair<Tick, Tick>> resolveMutationRegion(const Composition& c, const MutationTarget& t);

// True when the note's onset lies inside a locked section.
bool inLockedSection(const Composition& c, Tick onset);
// The same for a note. Under rule 1 an early first note is locked too when its own bar is (MG-5404).
bool noteInLockedSection(const Composition& c, const Note& n, int earlyNotes);

// Applies one catalog operator. Errors (composition unchanged): mutation.unknown_op, mutation.bad_target,
// mutation.no_material, mutation.locked, mutation.not_applicable, mutation.out_of_range, mutation.size_limit,
// mutation.invalid_result (defensive).
Result<MutationReport> applyMutation(Composition& c, const std::string& opId, const MutationTarget& target, RandomStream& rng);

}  // namespace mg::evo
