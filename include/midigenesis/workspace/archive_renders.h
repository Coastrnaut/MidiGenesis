#pragma once
// Data-only renders of a portable archive (MG-676, R6-023). Contract:
// specs/676-mg-676-archive-data-only-renders-and-cross-version-fixt/contracts/archive-renders.md.
// Next to the project database an archive carries, for the head revision of every branch that has one:
//   renders/<revision-id>.mid         Standard MIDI File, format 1, written by the current song export (SMF V3)
//   renders/<revision-id>.notes.json  mg.archive.notes/1: the notes of that MIDI file as plain JSON
//   renders/index.json                mg.archive.renders/1: branch name, kind, head revision, score hash, entry names
// so a reader without MidiGenesis (a ZIP tool and a JSON parser or MIDI player) gets the notes. The note list is taken
// from the MIDI file as written, so the two can never disagree; notes the export rewrote to resolve a same-key overlap
// are counted in `overlap_rewrites`. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/archive_limits.h"

namespace mg::ws {

class StoreReader;

inline constexpr const char* kArchiveRendersPrefix = "renders/";
inline constexpr const char* kArchiveRenderIndexEntry = "renders/index.json";
inline constexpr const char* kArchiveNotesSchema = "mg.archive.notes/1";
inline constexpr const char* kArchiveRenderIndexSchema = "mg.archive.renders/1";

// renders/index.json | renders/rev_<uuid>.mid | renders/rev_<uuid>.notes.json
bool validArchiveRenderName(const std::string& name);

struct ArchiveRenderFile {
    std::string name;   // archive entry name
    std::string bytes;
};
// MG-4921: a branch whose newest version has no readable copy in the archive. The archive's database holds it all the same.
struct HeadWithoutCopy {
    std::string branch, revision;
    std::string reason;  // "room": more than kMaxRenderedHeads versions; "size": a file above the size limit
};
// One sentence for each reason, with at most 10 names; empty when nothing is missing. For every route that exports.
std::vector<std::string> headsWithoutCopyLines(const std::vector<HeadWithoutCopy>& heads);
Json headsWithoutCopyJson(const std::vector<HeadWithoutCopy>& heads);  // all of them: [{"branch", "revision", "reason"}]
std::string branchNamesText(const std::vector<std::string>& names);     // 'a', 'b' and 3 more

struct ArchiveRenderSet {
    std::vector<ArchiveRenderFile> files;  // index last; renders sorted by name
    std::size_t renderedHeads = 0;         // distinct head revisions rendered
    std::size_t headCount = 0;             // branches with a head
    bool truncated = false;                // some branch has no files
    std::vector<HeadWithoutCopy> withoutCopy;  // MG-4921, sorted by branch name
    Json takes = Json::array();            // MG-2645: per rendered version, what its files carry, change or leave out
    std::uint64_t bytes() const;
};

// The SMF bytes and the mg.archive.notes/1 JSON of one score (the JSON is built from the SMF that is written).
struct ScoreRender {
    std::string midi;
    std::string notesJson;
    std::size_t notes = 0;
    std::size_t overlapRewrites = 0;
};
ScoreRender renderScore(const Composition& score, const std::string& revisionId, const std::string& scoreHash);

// Renders the head of every branch that has one (archived branches included). When not every branch can have files, main
// comes first and then the newest branches (creation time, then id) (MG-4921). A version with a file above maxFileBytes
// gets none and takes no place. The others are in withoutCopy, and the index says truncated.
// Errors: ws.store.*, ws.archive.render (a head score cannot be read).
Result<ArchiveRenderSet> renderHeads(StoreReader& reader, std::size_t maxHeads = kMaxRenderedHeads,
                                     std::uint64_t maxFileBytes = kMaxRenderEntryBytes);

}  // namespace mg::ws
