#pragma once
// MG-3572: MG Chart parity over a manifest of songs. Each effective source is rebuilt with compileChart (MG-3571);
// the delivered file is only decoded for the comparison (midi/smf_canon.h). Qt-free, offline.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

struct ManifestRow {
    int line = 0;  // 1-based line in the manifest
    std::string id, dialect, rawReply, effectiveSource, deliveredMidi, buildDate;  // paths resolved
};

struct ParityRow {
    std::string id, dialect;
    std::string rawReplySha256, effectiveSourceSha256, deliveredMidiSha256;
    std::string rebuiltCanonicalSha256, deliveredCanonicalSha256;
    std::string rawBytesEqual;  // yes | no | empty when a side is missing
    bool match = false;
    std::string firstDifference;
    std::string cause;  // empty | canonical_differs | build_stopped:<code> | missing_file:<column> | delivered_unreadable | rebuilt_empty
};

struct ParityRun {
    std::vector<ParityRow> rows;  // manifest order
    int matched = 0, mismatched = 0, failed = 0;
};

// Errors: chart.parity.manifest_io (unreadable), chart.parity.manifest (header, column count or dialect; message
// names the line).
Result<std::vector<ManifestRow>> readManifest(const std::string& path);

ParityRow paritySong(const ManifestRow& row);
ParityRun runParity(const std::vector<ManifestRow>& rows);
// At least one row and every row matched: an empty manifest proves nothing.
bool parityAllMatched(const ParityRun& run);

inline constexpr const char* kParityHeader =
    "id\tdialect\traw_reply_sha256\teffective_source_sha256\tdelivered_midi_sha256\trebuilt_canonical_sha256\t"
    "delivered_canonical_sha256\traw_bytes_equal\tmatch\tfirst_difference\tcause";
std::string tableText(const ParityRun& run);  // header + one row per song, LF ended

}  // namespace mg::chart
