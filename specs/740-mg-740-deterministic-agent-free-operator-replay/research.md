# Research: MG-740 agent-free operator replay

## R1 Base format
- Decision: transcript `mg.r6.operator.transcript/1` of MG-737 (records header, child, rejected, verdict; hash chain;
  chain-head.txt; `op verify --chain`), read from branch feat/mg-701-amend1206 (specs/737-.../contracts/transcript-v1.md,
  data-model.md).
- Rationale: the chain proves the command list was not edited; replay must not change record shapes (the schema has
  `additionalProperties: false` and a code pattern `op.<area>.<name>`).

## R2 Where content for volatile checks comes from
- Decision: keep stdout bytes content-addressed in `<session>/blobs/`; output files are the original scratch files,
  trusted only when their sha256 equals the record.
- Rationale: the record holds only hashes; a volatile key can only be ignored by comparing content.
- Alternatives: record normalized hashes in the record (shape change, rejected); raw comparison only (would make any
  timing-bearing output a permanent mismatch).

## R3 Rejected requests
- Decision: anchored argv in a `rejected.jsonl` sidecar for non-secret rejections; in-process re-validation.
- Rationale: the record has only verb, code and position (redaction design); re-validation must never start a child.

## R4 Planted nondeterminism
- Decision: a real studio step without `--clock` (wall-clock revision ids), plus a planted edited root fixture.
- Rationale: exercises the true failure mode (host reads time) without a test-only binary.

## R5 Outcome names and codes
- Decision: keep `replayed` / `replay_mismatch` (schema enum, MG-729 tests) and add report flags `cross_build`,
  `identity_evidence`; codes `op.replay.*`.

## Basis
Chen et al. 2015 (doi:10.1145/2790077); O'Callahan et al. 2017 (arXiv:1705.05937); Collberg and Proebsting 2016
(doi:10.1145/2812803): repeatability is shown by re-running the recorded commands and comparing results.
