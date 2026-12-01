# Research: MG-363 Candidate storage

## Decision 1: Content-addressed record and patch

- **Decision**: The record and the patch are content-addressed blobs; the record names the candidate envelope hash, the patch hash and the base revision; an append-only event indexes records by task.
- **Rationale**: Git stores every object under the hash of its content and links snapshots and parents by hash, so following hashes reproduces history and any change produces a new object (S372). The workspace already stores versions this way (MG-320).
- **Alternatives**: a mutable candidates table row (rejected here: needs a store-port change and migration owned by another feature; can mirror later).

## Decision 2: Reuse MG-329 storage for the score

- **Decision**: `saveCandidate` (agent version on its own draft branch) and `acceptStoredCandidate` (person approval with base token and hash equality).
- **Rationale**: one candidate mechanism for workbench, composer session, MCP and orchestration.

## Decision 3: Independence from transcripts

- **Decision**: The record never references a transcript or raw response; transcript settings are not read.
- **Rationale**: autocreator section 5: the musical result is mandatory, the raw response optional; MG-491 transcripts are off by default and deletable.

## Decision 4: Evaluation

- **Decision**: counts, footprint and the 39 baseline symbolic metrics of base and candidate; unknown values stored as null.
- **Rationale**: Round 2 metric catalogue; symbolic measures only, no quality claim (constitution VI).
