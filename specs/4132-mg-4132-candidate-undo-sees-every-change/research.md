# Research: MG-4132

## R1. What is compared

- **Decision**: the whole song except `nextId`, through its canonical JSON (`toJson(Composition)` with `nextId` set to
  0). Kinds are then named by field comparisons; a difference no kind explains is named `other`, so nothing is missed.
- **Rationale**: the JSON writer covers every stored field, including fields added later (fail closed); `nextId` moves
  when ids are handed out and is not content (spec Clarifications).
- **Alternatives**: a field list only (misses future fields); `Composition::operator==` (Composition has none, and it
  would include `nextId`).

## R2. Stored hashes and record ids (AC-4)

- **Decision**: `baseHash` and `resultHash` stay the note hashes (`canonicalEventHash`). `CandidateRecord` gains
  `resultContent` (SHA-256 of the result's canonical JSON without `nextId`), set only when the result differs from its
  base in a kind other than notes; `recordText` writes `result-content <hash>` after `removed` only when it is set.
  Saved records write `resultContent` only when set and read it as optional (empty when absent).
- **Rationale**: every record kept before this change has no such field, so its text, id and hashes are unchanged byte
  for byte; a notes-only candidate kept after the change also gets today's id. Candidates whose only difference is in
  controllers (MG-4133) or in notes plus controllers get distinct ids.
- **Alternatives**: a second hash for every record (changes the id of every new notes-only record, which the lead's
  hint G2 rules out); replacing `resultHash` (breaks every stored record).

## R3. Undo, check and their reasons

- **Decision**: `CandidateStore::undo` refuses with `candidate.stale` "the song changed after Apply (<kinds>)" when
  `songChanges(result, current)` is not empty; the not-applied case keeps today's words. `CandidateStore::check`
  compares `songChanges(base, current)`; a non-empty list gives `candidate.stale` "the song changed after this candidate
  was made (<kinds>)"; a token-only change keeps today's words. The store adds "; nothing was changed" as today.
  Integrity (`candidate.altered`) also checks `resultContent` when set, in check and restore.
- **Rationale**: one rule for Apply and Undo (AC-3); the token check stays, so nothing that is refused today is
  accepted.

## R4. The command line (AC-5)

- **Decision**: no command applies or undoes a kept candidate (MG-3590). The command line meets the shared rule where it
  keeps candidates: `studio chart patch` (stagePatch, tests/mgl/chart_patch_check.cpp). Reported to the lead as an open
  point (spec Clarifications).

## R5. Planted faults (filled in at implement)

- P1: Undo compares note hashes only (today's check) -> the five AC-1 cases must fail.
- P2: check compares note hashes only and gives today's words -> the AC-3 reason case must fail.
- P4: `recordText` always writes `result-content` -> the AC-4 record text golden must fail.
