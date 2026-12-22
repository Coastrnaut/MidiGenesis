# Research: MG-4133

## R1. The unchanged rule

- **Decision**: `CandidateStore::store` refuses `candidate.unchanged` only when `songChanges(base, result)` is empty,
  with "this candidate changes nothing in the song"; otherwise it keeps the candidate, and sets `resultContent` when a
  kind other than notes differs (MG-4132 research R2).
- **Rationale**: the reply check already accepts controller and bend edits (src/ai/verbs.cpp chartEventsText includes
  controller lines); only the store refused them.
- **Alternatives**: comparing notes and controllers only (lead hint G2): narrower than the whole-song rule that
  MG-4132 needs anyway; one rule is simpler to read.

## R2. The panel on a store refusal (AC-3)

- **Decision**: the panel no longer clears the reply when keep fails: it shows the preview with "Not kept (<code>):
  <reason>", Apply off (AiVerbPreview::show gains `keptOk`), Cancel on; the status says nothing was written and nothing
  is resent. The call record and its outcome "refused" are written as today; no request is built or sent.
- **Rationale**: the paid answer stays readable; Apply cannot run without a kept candidate.
- **MG-3939 / MG-4048**: the paid reply is already recorded by the verb call record (callRecordId) on the transport; the
  panel keeps it on screen. Keeping replies that cannot be read at all stays with MG-3939.

## R3. The kept line

- **Decision**: "Kept as candidate <id12> (changes: <kinds>)" with `songChangeText(songChanges(base, result))`.

## R4. Planted faults (filled in at implement)

- P3: the store's unchanged rule compares note hashes only (today's) -> the controller-only and bend-only cases fail.
- P5: the panel clears the reply on a refusal (today's) -> the AC-3 case fails.
