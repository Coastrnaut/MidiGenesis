// MG-1629 (CAP-0227 AC-4): the size a whole-song archive export would have, worked out before anything is written, with a
// breakdown that people can read: each kind of stored song content the archive holds (as storageConsumers names it), the
// listening copies of each branch's newest version, each attached file, and the archive's own records. Nothing is stored;
// the export itself is unchanged.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

// The archive's own records (its manifest, the backup's manifest, the backup database's tables and indexes): a fixed
// allowance plus a sixteenth of the counted content. The allowance is calibrated once from the archive of a new, empty
// song (MG-1629 T008: 450,509 bytes measured on 2026-12-24 against an estimate of 165,547 with a 160 KiB allowance).
inline constexpr std::uint64_t kArchiveRecordsBaseBytes = 432 * 1024;

struct ArchivePart {
    std::string kind;  // a stored kind name, "renders", "asset:<name>" or "records"
    std::string text;  // for people: "Notes and tracks", "Listening copies of each branch", the file name, "Archive records"
    std::uint64_t bytes = 0;
    bool operator==(const ArchivePart&) const = default;
};

struct ArchiveEstimate {
    std::uint64_t bytes = 0;            // the sum of parts
    std::vector<ArchivePart> parts;     // largest first, equal sizes by kind
    std::vector<ArchivePart> dominant;  // parts with at least a fifth of bytes (at most 3, largest first); else the largest
    bool compact = false;               // the compact form may be smaller than the estimate (the stored form)
};

// Counts only what the archive holds under `request`: every stored draft except the local-only ones (refused AI texts and
// edits of them, unless localDrafts is Included; they are not read either), listening copies only when renders is on, every
// attached file. Reads only. A failed estimate is no reason to refuse the export: it has its own checks. Errors:
// ws.archive.asset (an attached file that cannot be read, as the export would refuse it), ws.store.*, ws.archive.render.
Result<ArchiveEstimate> estimateArchive(StoreReader& reader, const ArchiveRequest& request);
// {"bytes", "parts": [{"kind", "text", "bytes"}], "dominant": [kind, ...], "text", "compact_may_be_smaller"}
Json archiveEstimateJson(const ArchiveEstimate& estimate);
// The same, or {"error": code, "text": archiveEstimateFailedText(error)} when there is no estimate.
Json archiveEstimateJson(const Result<ArchiveEstimate>& estimate);
std::string archiveEstimateFailedText(const Error& error);  // "The size could not be worked out: ..."
// "About 3.1 MB; most of it: cover-art.png (2.0 MB), Notes and tracks (0.7 MB)"
std::string archiveEstimateText(const ArchiveEstimate& estimate);

}  // namespace mg::ws
