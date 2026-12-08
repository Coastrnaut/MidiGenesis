// `mg_evidence reproduce --track A|B|C [--causes FILE]` (MG-954 Part 2): the docs/lab/paper/v2/reproduction-rules.md
// layer over a finished reproduce report. Each exact difference of the report, plus the track-only comparisons (raw.json,
// the stored SMF files through songs/index.csv sha256, note hashes wherever a compared file carries them), is mapped to
// its artifact row (section 1), its value class and tolerance (section 2, through MG-907's equiv_classes.h), exactly
// one cause of the closed list (section 3) and a per-entry label (section 4). The report itself is never changed.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence {

inline constexpr const char* kReproduceTrackSchema = "midigenesis.r7.reproduce_track.v1";
inline constexpr const char* kReproductionRules = "docs/lab/paper/v2/reproduction-rules.md";

// The track document (midigenesis.r7.reproduce_track.v1) of `report` (whose exact bytes are `reportText`), comparing the
// committed results under root with the re-run under out/pipeline. Throws EvidenceError 5 for a malformed cause file, a
// toolchain_version cause outside Track A or a library_unspecified cause whose note names no call.
mg::Json reproduceTrack(const fs::path& root, const fs::path& out, const mg::Json& report, const std::string& reportText,
                        const std::string& track, const fs::path& causesFile);

// true when the report is not wrong_build and every entry is reproduced or reproduced_within_tolerance.
bool reproduceTrackPasses(const mg::Json& trackDoc);

}  // namespace mgevidence
