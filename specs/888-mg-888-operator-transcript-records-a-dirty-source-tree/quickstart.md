# Quickstart: MG-888

From the slot root after a Release build:

    ctest --preset agent-ninja-release -R "^governance\.r6_operator_transcript_(schema|chain|redaction|dirty)$"

Expected: 4 tests pass, whether the build was configured on a clean or a dirty tree. `transcript_dirty` reports the
planted dirty header verified, the clean variant verified, the malformed commit refused (`schema_invalid`,
`source_commit`) and the fresh header's `source_dirty` consistent with its commit.
