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

inline constexpr const char* kReproduceTrackSchema = "midigenesis.r7.reproduce_track.v2";  // v2 (MG-1115): rules.commit
// MG-1115 (Round 8 F43-D1): the rules are read as the committed bytes `<commit>:<path>`, never from the working tree, so
// the file may move or merge without changing a verdict's recorded rules. A changed rule text is a new pin.
inline constexpr const char* kReproductionRules = "docs/lab/paper/v2/reproduction-rules.md";
inline constexpr const char* kReproductionRulesCommit = "01c45bfe0c1d2ee1a04839363761638f4f4ab3c5";
inline constexpr const char* kReproductionRulesSha256 = "5291a33caf105082dac02b1cc24dc08fd134a3f3464ad32731d7a0bddb6e9a6a";

// Checks the pinned rules before a run: the bytes of rulesFile when given (a root without the history), else the git
// object kReproductionRulesCommit:kReproductionRules of root's repository. Throws EvidenceError 5
// evidence.validation.rules_pin when they are missing or do not hash to kReproductionRulesSha256.
void checkReproductionRules(const fs::path& root, const fs::path& rulesFile);

// The track document (kReproduceTrackSchema) of `report` (whose exact bytes are `reportText`), comparing the
// committed results under root with the re-run under out/pipeline. Throws EvidenceError 5 for a malformed cause file, a
// toolchain_version cause outside Track A or a library_unspecified cause whose note names no call.
mg::Json reproduceTrack(const fs::path& root, const fs::path& out, const mg::Json& report, const std::string& reportText,
                        const std::string& track, const fs::path& causesFile);

// true when the report is not wrong_build and every entry is reproduced or reproduced_within_tolerance.
bool reproduceTrackPasses(const mg::Json& trackDoc);

}  // namespace mgevidence
