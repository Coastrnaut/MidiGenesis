# Research: MG-2775

- **R1 Which id is stable**. Decision: the checkpoint key. Rationale: it is already the identity MG-1218 uses to serve
  or refuse a request on resume, so it is the same in every process by construction. Alternatives: a new random request
  id saved in the checkpoint; rejected because old checkpoints would lack it and it adds state.
- **R2 Keep the send id**. Decision: keep `id` (send number and time). Rationale: readers such as the wire totals use it
  per process (FR-005). Alternatives: replace it; rejected as a breaking change.
- **R3 Passing the key to the wire layer**. Decision: a thread-local set by the replay layer around the inner send.
  Rationale: sends are synchronous on the calling thread (`t_fromCheckpoint` already uses this pattern). Alternatives: a
  field on the request; rejected because the request is hashed for replay.
- **R4 Test placement**. Decision: a new slot in `test_real_validation_cli` with its own CTest name. Rationale: the fakes
  and helpers are there. Alternatives: a new program; rejected as duplication.
