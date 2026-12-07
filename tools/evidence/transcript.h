// `mg_evidence transcript verify` (MG-908, port of scripts/experiments/studio.py op_verify, verify_v0 and the
// transcript schema subset schema_problem / value_problem, MG-737 rows O6).
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

namespace mgevidence {

inline constexpr const char* kTranscriptSchemaFile =
    "docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json";

// The verdict of the session folder <sessionsDir>/<name> (transcript.jsonl, chain-head.txt).
mg::Json verifyTranscript(const fs::path& sessionDir, const fs::path& schemaFile, bool requireChain);

}  // namespace mgevidence
