# Research: MG-3680 gated re-proof

## R1. Sharing the post computation
- Decision: split `postReply` into `computeAttempt` (pure: from reply bytes, resolved inputs and attempt numbers to the post
  record plus the attempt's files as bytes) and the existing writer (attempt folder, files, MG-3659 events).
- Rationale: FR-012 requires the same record from a post and a re-proof; one function guarantees it.
- Alternatives: re-running `postReply` into a scratch copy of the song folder (writes files, needs a record copy, slower and
  easy to confuse with a real attempt); copying the code (drifts).

## R2. Number tolerance
- Decision: |a - b| <= 1e-12 x max(1, |a|, |b|); integers compare the same way (exact for integers below 2^53).
- Rationale: 1e-12 from the ledger; scaling keeps large values (lengths in ticks, seconds) from failing on the last bit.
- Alternatives: pure absolute 1e-12 (fails on large magnitudes after harmless reordering), ULP counts (harder to explain).

## R3. Catalogue inputs
- Decision: compare `inputs` entries prefixed `catalogue:` as the sorted list of hashes; every other input key exactly.
- Rationale: keys embed the path as typed, which is not part of the proof.

## R4. Build identity
- Decision: `{id: version@commit, program_sha256}` from `mg::envelope::thisBuild` (MG-3679) for the re-proving build, built
  in the CLI and passed to the core as data (the orchestration module does not depend on src/ai).
- Rationale: one identity format across envelopes and re-proofs (R9-28).

## R5. Steps and accept.py
- Decision: the product re-builds the step MIDI and checks the binding; accept.py's fresh verdict is an input
  (`reverdict`), compared by the same rule; missing reads `not_rescored` (quarantined).
- Rationale: accept.py stays the independent acceptance tool (MG-3657 FR-013); no child process (FR-004).

## R6. Report atomicity
- Decision: create the new folder, write `reprove.json.tmp`, flush, rename to `reprove.json`.
- Rationale: a stopped run leaves no partial report; a second run into the folder is refused because it exists.
