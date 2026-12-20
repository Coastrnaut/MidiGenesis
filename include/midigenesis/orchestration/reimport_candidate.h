#pragma once
// MIDI re-import as a candidate (MG-1452, CAP-0133 part 2). Contract:
// specs/1452-mg-1452-candidate-chooser-musician-create-cap-0133-part-2/contracts/reimport-candidate.md.
// A MIDI file exported from a version and edited in another program comes back as a candidate: a new version on its own
// draft branch `reimport/<file stem>` that starts at the version the file was exported from (named by the caller, or the
// member `revision` of the MG-510 export manifest `<file stem>.manifest.json` beside the file). No existing branch head
// moves, so the current version is never overwritten; the person compares and promotes the draft with the existing
// candidate flow. The result counts, against the origin, notes added, removed and changed, controller events added and
// removed, and tempo changes. Only the file name and its SHA-256 are recorded (MG-1392 importScope). The MG-1392
// re-import that commits on a branch is unchanged. Part of mg_core: no Qt, no network; the file is only read.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kReimportBranchStem = "reimport/";
// `base` when no branch has that name (case-insensitive), else base-2, base-3, ... (also used by MG-1456).
std::string freeDraftBranchName(const std::vector<ws::BranchRecord>& branches, const std::string& base);

struct ReimportCounts {
    std::size_t notesAdded = 0, notesRemoved = 0, notesChanged = 0;
    std::size_t controlsAdded = 0, controlsRemoved = 0;
    std::size_t tempoChanges = 0;
    bool operator==(const ReimportCounts&) const = default;
    std::string text() const;  // "notes +2 -1 ~1, controller events +1 -0, tempo changes 1"
};

// Pure. Tracks are matched by position. Notes of a track pair one to one in (start, pitch) order; a pair with another
// length or velocity is changed, unpaired notes are added or removed. Control events compare by (tick, type, a, b) as
// multisets. Tempo: each tick whose tempo is new, changed or gone counts once.
ReimportCounts countReimportDiff(const Composition& origin, const Composition& file);

// Member `revision` of `<directory>/<stem>.manifest.json` beside `midiPath`, when the manifest is readable and its member
// `workspace` is `workspace`; otherwise nullopt.
std::optional<std::string> originFromManifest(const std::string& midiPath, const std::string& workspace);

struct ReimportCandidate {
    ws::RevisionId origin;
    std::uint64_t originSequence = 0;
    bool originFromManifest = false;
    ws::BranchRecord branch;   // the new draft branch
    ws::CommitResult commit;   // the candidate version on it
    ws::LegacyRead source;     // file name, SHA-256, dropped content
    ReimportCounts counts;
};

// `origin`: version id, named version or branch; nullopt = from the manifest. Errors (nothing stored):
// cand.reimport.origin (none, unknown, or another song's manifest), ws.import.read (no readable MIDI file),
// cand.reimport.locked (the origin holds a lock), cand.reimport.unchanged (the file holds the origin's music),
// ws.service.*, ws.envelope.*, ws.store.*.
Result<ReimportCandidate> reimportAsCandidate(ws::WorkspaceService& song, const std::string& path, std::optional<std::string> origin,
                                              const ws::Actor& person);

}  // namespace mg::orch
